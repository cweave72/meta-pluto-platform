# Out-of-tree build of zynq_remoteproc.ko.
# KERNEL_SRC: kernel source and build directory (module.bbclass sets it).

obj-m := zynq_remoteproc.o

# remoteproc_internal.h has the rproc_elf_* prototypes.
ccflags-y += -I$(srctree)/drivers/remoteproc

SRC := $(shell pwd)

all:
	$(MAKE) -C $(KERNEL_SRC) M=$(SRC)

modules_install:
	$(MAKE) -C $(KERNEL_SRC) M=$(SRC) modules_install

clean:
	rm -f *.o *~ core .depend .*.cmd *.ko *.mod *.mod.c
	rm -f Module.markers Module.symvers modules.order
	rm -rf .tmp_versions
