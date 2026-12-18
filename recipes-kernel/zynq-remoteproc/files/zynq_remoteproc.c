// SPDX-License-Identifier: GPL-2.0
/*
 * Zynq-7000 remote processor driver for CPU1.
 *
 * Port of drivers/remoteproc/zynq_remoteproc.c from Xilinx linux-xlnx
 * (commit 79905dcde453, branch xlnx_rebase_v6.1_LTS) to Linux 6.12 as an
 * out-of-tree module. README.md next to the recipe lists the changes.
 *
 * Copyright (C) 2012 Michal Simek <monstr@monstr.eu>
 * Copyright (C) 2012 PetaLogix
 *
 * Based on origin OMAP Remote Processor driver
 *
 * Copyright (C) 2011 Texas Instruments, Inc.
 * Copyright (C) 2011 Google, Inc.
 */

#include <linux/cpu.h>
#include <linux/io.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/of_reserved_mem.h>
#include <linux/platform_device.h>
#include <linux/remoteproc.h>

/* rproc_elf_* prototypes. The Makefile adds drivers/remoteproc to the path. */
#include "remoteproc_internal.h"

/* arch/arm/mach-zynq/platsmp.c. The ADI kernel exports it. */
extern int zynq_cpun_start(u32 address, int cpu);

#define ZYNQ_RPROC_CPU	1

static bool autoboot;
module_param(autoboot, bool, 0444);
MODULE_PARM_DESC(autoboot, "Start the default firmware at probe (default: false)");

/* Map a carve-out when the remoteproc core prepares the memory. */
static int zynq_rproc_mem_alloc(struct rproc *rproc, struct rproc_mem_entry *mem)
{
	struct device *dev = rproc->dev.parent;
	void __iomem *va;

	va = ioremap_wc(mem->dma, mem->len);
	if (!va) {
		dev_err(dev, "cannot map memory %pad (size 0x%zx)\n",
			&mem->dma, mem->len);
		return -ENOMEM;
	}

	mem->va = (__force void *)va;
	mem->is_iomem = true;
	return 0;
}

static int zynq_rproc_mem_release(struct rproc *rproc, struct rproc_mem_entry *mem)
{
	iounmap((__force void __iomem *)mem->va);
	return 0;
}

/*
 * Register one carve-out for each memory-region entry. The core removes the
 * carve-outs when the remote processor stops, so this runs at each start.
 */
static int zynq_rproc_prepare(struct rproc *rproc)
{
	struct device *dev = rproc->dev.parent;
	struct device_node *np = dev->of_node;
	struct rproc_mem_entry *mem;
	struct reserved_mem *rmem;
	struct device_node *node;
	int num, i;

	num = of_count_phandle_with_args(np, "memory-region", NULL);
	if (num <= 0) {
		dev_err(dev, "no memory-region property\n");
		return -EINVAL;
	}

	for (i = 0; i < num; i++) {
		node = of_parse_phandle(np, "memory-region", i);
		if (!node)
			return -EINVAL;

		rmem = of_reserved_mem_lookup(node);
		if (!rmem) {
			dev_err(dev, "cannot find reserved memory %pOFn\n", node);
			of_node_put(node);
			return -EINVAL;
		}

		if (!strcmp(node->name, "vdev0buffer")) {
			/* The virtio core allocates the buffers from this area. */
			mem = rproc_of_resm_mem_entry_init(dev, i, rmem->size,
							   rmem->base, node->name);
		} else {
			mem = rproc_mem_entry_init(dev, NULL, (dma_addr_t)rmem->base,
						   rmem->size, rmem->base,
						   zynq_rproc_mem_alloc,
						   zynq_rproc_mem_release,
						   node->name);
		}
		of_node_put(node);
		if (!mem)
			return -ENOMEM;

		rproc_add_carveout(rproc, mem);
	}

	return 0;
}

/* A program without a resource table is valid. */
static int zynq_rproc_parse_fw(struct rproc *rproc, const struct firmware *fw)
{
	int ret;

	ret = rproc_elf_load_rsc_table(rproc, fw);
	if (ret == -EINVAL) {
		dev_info(&rproc->dev, "no resource table in the firmware\n");
		return 0;
	}
	return ret;
}

static int zynq_rproc_start(struct rproc *rproc)
{
	struct device *dev = rproc->dev.parent;
	int ret;

	/* Take CPU1 from Linux. A positive value: CPU1 is already offline. */
	ret = remove_cpu(ZYNQ_RPROC_CPU);
	if (ret < 0 && ret != -EBUSY) {
		dev_err(dev, "cannot take CPU%d from Linux: %d\n",
			ZYNQ_RPROC_CPU, ret);
		return ret;
	}

	/* Make sure that the program is in DDR before CPU1 starts. */
	wmb();

	dev_info(dev, "start CPU%d at 0x%llx\n", ZYNQ_RPROC_CPU, rproc->bootaddr);
	ret = zynq_cpun_start((u32)rproc->bootaddr, ZYNQ_RPROC_CPU);
	if (ret) {
		dev_err(dev, "cannot start CPU%d\n", ZYNQ_RPROC_CPU);
		add_cpu(ZYNQ_RPROC_CPU);
		return -EIO;
	}

	return 0;
}

/* add_cpu() resets CPU1 and gives it back to Linux. */
static int zynq_rproc_stop(struct rproc *rproc)
{
	struct device *dev = rproc->dev.parent;
	int ret;

	ret = add_cpu(ZYNQ_RPROC_CPU);
	if (ret) {
		dev_err(dev, "cannot give CPU%d back to Linux: %d\n",
			ZYNQ_RPROC_CPU, ret);
		return ret;
	}

	return 0;
}

/* No inter-processor interrupt yet. RPMsg (virtio) needs one. */
static void zynq_rproc_kick(struct rproc *rproc, int vqid)
{
	dev_warn_once(rproc->dev.parent,
		      "kick (vq %d) ignored: no inter-processor interrupt\n", vqid);
}

static const struct rproc_ops zynq_rproc_ops = {
	.prepare		= zynq_rproc_prepare,
	.start			= zynq_rproc_start,
	.stop			= zynq_rproc_stop,
	.kick			= zynq_rproc_kick,
	.load			= rproc_elf_load_segments,
	.parse_fw		= zynq_rproc_parse_fw,
	.find_loaded_rsc_table	= rproc_elf_find_loaded_rsc_table,
	.sanity_check		= rproc_elf_sanity_check,
	.get_boot_addr		= rproc_elf_get_boot_addr,
};

static int zynq_rproc_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	struct rproc *rproc;
	int ret;

	if (of_count_phandle_with_args(dev->of_node, "memory-region", NULL) <= 0)
		return dev_err_probe(dev, -EINVAL, "no memory-region property\n");

	rproc = devm_rproc_alloc(dev, dev_name(dev), &zynq_rproc_ops, NULL, 0);
	if (!rproc)
		return -ENOMEM;

	rproc->auto_boot = autoboot;
	platform_set_drvdata(pdev, rproc);

	ret = devm_rproc_add(dev, rproc);
	if (ret)
		return dev_err_probe(dev, ret, "cannot register the remote processor\n");

	return 0;
}

static const struct of_device_id zynq_rproc_match[] = {
	{ .compatible = "xlnx,zynq_remoteproc", },
	{ /* end of list */ },
};
MODULE_DEVICE_TABLE(of, zynq_rproc_match);

static struct platform_driver zynq_rproc_driver = {
	.probe = zynq_rproc_probe,
	.driver = {
		.name = "zynq_remoteproc",
		.of_match_table = zynq_rproc_match,
	},
};
module_platform_driver(zynq_rproc_driver);

MODULE_AUTHOR("Michal Simek <monstr@monstr.eu>");
MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Zynq-7000 CPU1 remote processor driver");
