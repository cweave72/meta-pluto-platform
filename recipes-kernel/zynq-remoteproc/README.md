# zynq-remoteproc

Out-of-tree kernel module for the Zynq-7000 CPU1. Linux on CPU0 loads an ELF
program into a reserved memory area and starts and stops it on CPU1 through
the Linux remoteproc framework.

| Item         | Value                                                    |
| ------------ | -------------------------------------------------------- |
| Recipe       | `zynq-remoteproc.bb` (`inherit module`)                  |
| Source       | `files/zynq_remoteproc.c`, `files/Makefile`              |
| Module       | `zynq_remoteproc.ko`, loaded at boot                     |
| Package      | `kernel-module-zynq-remoteproc`                          |
| Kernel       | ADI `linux-pluto` 6.12 (`xlnx/release/v6.12.y-2026r1`)   |
| License      | GPL-2.0                                                  |
| Device tree  | `recipes-kernel/linux/files/zynq-pluto-sdr-revb-amp.dts` |
| Test program | `recipes-bsp/cpu1-hello`                                 |

The module does these operations:

- Load an ELF program into the CPU1 memory area.
- Start the program on CPU1.
- Stop the program and give CPU1 back to Linux.

The module does not do these operations yet:

- Inter-processor interrupts. The `kick` operation only writes a warning.
- RPMsg and virtio. These need an inter-processor interrupt.

## Origin

| Item         | Value                                                              |
| ------------ | ------------------------------------------------------------------ |
| Repository   | `https://github.com/Xilinx/linux-xlnx.git`                         |
| Branch       | `xlnx_rebase_v6.1_LTS`                                             |
| File         | `drivers/remoteproc/zynq_remoteproc.c`                             |
| Commit       | `79905dcde453a477dbcb967e75a647359fd70f49` (2023-01-05)            |
| File SHA-256 | `f0e853e64d59ed9af10e4afac34072bf1a47da1b915466a216f448c1f34deff4` |
| Authors      | Michal Simek, PetaLogix (based on the TI OMAP remoteproc driver)   |
| License      | GPL-2.0                                                            |

The file is the same on the branches `xlnx_rebase_v5.10`, `xlnx_rebase_v5.15_LTS`,
and `xlnx_rebase_v6.1_LTS`. Xilinx removed the driver from later branches.

## Port changes

| Xilinx code                                                       | Port (Linux 6.12)                                           | Reason                                                                         |
| ----------------------------------------------------------------- | ----------------------------------------------------------- | ------------------------------------------------------------------------------ |
| SGI mapping, `gic_send_sgi()`, `irq_to_desc()->action`, workqueue | Removed                                                     | Not available to modules in 6.12. The IPI comes later (overview §8.2)          |
| `kick` sends an SGI                                               | `kick` writes a warning one time                            | No IPI. A program without virtio does not cause a kick                         |
| `#include <../../arch/arm/mach-zynq/common.h>`                    | Local `extern int zynq_cpun_start(u32, int);`               | Out-of-tree build. The header is not in the include path                       |
| `#include "remoteproc_internal.h"`                                | Kept. The `Makefile` adds `-I$(srctree)/drivers/remoteproc` | The `rproc_elf_*` prototypes are only in this header                           |
| Global `static struct rproc *rproc`                               | Removed                                                     | The core passes the `rproc` pointer to each operation                          |
| `rproc_alloc()`, `rproc_add()`, `rproc_free()`, `remove()`        | `devm_rproc_alloc()`, `devm_rproc_add()`, no `remove()`     | The device-managed functions release the resources                             |
| Carve-outs in `parse_fw` with `devm_ioremap_wc()`                 | Carve-outs in `prepare` with `alloc`/`release` callbacks    | The old code made a new mapping at each start and did not release it           |
| `mem->va` set, `is_iomem` not set                                 | `mem->is_iomem = true`                                      | The ELF loader must use `memcpy_toio()` for an I/O mapping                     |
| NULL check of `mem` after `mem->va` write                         | NULL check before use                                       | Bug fix                                                                        |
| `start`: `remove_cpu(1)`, then `zynq_cpun_start()`                | `remove_cpu(1)`, `wmb()`, then `zynq_cpun_start()`          | Write the program to DDR before CPU1 starts                                    |
| `start` error ignored                                             | `add_cpu(1)` and `-EIO` if `zynq_cpun_start()` fails        | Give CPU1 back to Linux on error                                               |
| `stop` returns 0 if `add_cpu(1)` fails                            | `stop` returns the error                                    | The core must know that CPU1 did not stop                                      |
| `auto_boot` from module parameter                                 | Same (default false)                                        | The core default is true. With true, probe loads `rproc-<name>-fw`             |
| Firmware without resource table                                   | Accepted (`parse_fw` changes `-EINVAL` to 0)                | Same behavior as the Xilinx driver                                             |
| `int remove()`                                                    | No `remove()`                                               | `platform_driver.remove` returns `void` in 6.12. `devm_*` makes it unnecessary |

## Kernel requirements

| Item                        | Source                                                        |
| --------------------------- | ------------------------------------------------------------- |
| `CONFIG_REMOTEPROC=y`       | `recipes-kernel/linux/files/amp.cfg`                          |
| `CONFIG_HOTPLUG_CPU=y`      | `zynq_pluto_defconfig`                                        |
| `CONFIG_MODULES=y`          | `zynq_pluto_defconfig`                                        |
| `zynq_cpun_start()`         | `arch/arm/mach-zynq/platsmp.c`, `EXPORT_SYMBOL`               |
| `remove_cpu()`, `add_cpu()` | `kernel/cpu.c`, `EXPORT_SYMBOL_GPL`                           |
| `rproc_elf_*()`             | `drivers/remoteproc/remoteproc_elf_loader.c`, `EXPORT_SYMBOL` |

## Device tree binding

```
/ {
	reserved-memory {
		#address-cells = <1>;
		#size-cells = <1>;
		ranges;

		cpu1_mem: cpu1@1f000000 {
			reg = <0x1f000000 0x01000000>;
			no-map;
		};
	};

	remoteproc-cpu1 {
		compatible = "xlnx,zynq_remoteproc";
		memory-region = <&cpu1_mem>;
	};
};
```

| Property        | Description                                                          |
| --------------- | -------------------------------------------------------------------- |
| `compatible`    | `"xlnx,zynq_remoteproc"` (same as the Xilinx driver)                 |
| `memory-region` | One or more `reserved-memory` nodes. Each node becomes one carve-out |

The module maps each memory area at start. The device address of the area is
its physical address. A node with the name `vdev0buffer` becomes the virtio
buffer area. All other nodes are program memory. Use `no-map` so that Linux
does not use the area.

## Start and stop sequence

Start (`echo start > /sys/class/remoteproc/remoteproc0/state`):

1. The core reads the ELF file from `/lib/firmware`.
2. `prepare` registers and maps the carve-outs.
3. The core loads each `PT_LOAD` segment at its physical address (`p_paddr`).
4. `start` calls `remove_cpu(1)`. Linux moves its tasks and interrupts to CPU0.
5. `start` calls `wmb()`.
6. `start` calls `zynq_cpun_start(entry, 1)`. The function writes a trampoline
   at physical address 0, resets CPU1 through the SLCR, and releases it.
   CPU1 jumps to the ELF entry point.

Stop (`echo stop > /sys/class/remoteproc/remoteproc0/state`):

1. `stop` calls `add_cpu(1)`. Linux resets CPU1 and starts it as a Linux CPU.
2. The core releases the carve-outs.

## Firmware requirements

- ELF32, ARM, `ET_EXEC`.
- All `PT_LOAD` segments in the carve-out. The physical address is the load address.
- The entry point in the carve-out.
- At entry, CPU1 is in the reset state: SVC mode, IRQ and FIQ masked, MMU and
  caches off. The program must set its stack.
- Optional: a `.resource_table` section (version 1).
- Do not write the GIC distributor, the SCU, the L2 cache controller, the SLCR,
  or the MIO configuration. Linux owns them (overview §8.5).

## Usage

```
echo cpu1-hello.elf > /sys/class/remoteproc/remoteproc0/firmware
echo start > /sys/class/remoteproc/remoteproc0/state
cat /sys/class/remoteproc/remoteproc0/state
echo stop > /sys/class/remoteproc/remoteproc0/state
```

Kernel messages (test on 2026-12-18, Rev.B, JTAG boot with the AMP device tree):

```
OF: reserved mem: 0x1f000000..0x1fffffff (16384 KiB) nomap non-reusable cpu1@1f000000
remoteproc remoteproc0: remoteproc-cpu1 is available
remoteproc remoteproc0: powering up remoteproc-cpu1
remoteproc remoteproc0: Booting fw image cpu1-hello.elf, size 7400
zynq_remoteproc remoteproc-cpu1: start CPU1 at 0x1f000000
remoteproc remoteproc0: remote processor remoteproc-cpu1 is now up
remoteproc remoteproc0: stopped remote processor remoteproc-cpu1
```

With the stock device tree (no `remoteproc-cpu1` node), the module loads and
does not register a remote processor.

| Module parameter | Default | Description                                                         |
| ---------------- | ------- | ------------------------------------------------------------------- |
| `autoboot`       | `0`     | `1`: start `rproc-remoteproc-cpu1-fw` from `/lib/firmware` at probe |

## Limitations and risks

- One remote processor (CPU1) only.
- Do not write `1` to `/sys/devices/system/cpu/cpu1/online` while a program
  runs. Linux then resets CPU1 and stops the program without the module.
- The Pluto Zynq (`XC7Z010-1CLG225C4334`) is a single-core part from the
  manufacturer. CPU1 operates on the test board, but the part data does not
  guarantee it.
- Without an IPI, Linux and the program can only use shared memory.

## Update procedure

To use a newer Xilinx source:

1. Get the file from the new branch.
2. Compare it with the commit in the "Origin" table.
3. Apply the differences to `files/zynq_remoteproc.c`.
4. Update the "Origin" table.

To use a newer kernel:

1. Change the kernel recipe.
2. Run `bitbake zynq-remoteproc`. Correct the compiler errors.
3. Examine the API changes in `include/linux/remoteproc.h` and `drivers/remoteproc/remoteproc_internal.h`.
4. Do the tests in the "Usage" section.
