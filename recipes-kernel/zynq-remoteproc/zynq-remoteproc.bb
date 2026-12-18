SUMMARY = "Zynq-7000 remoteproc driver for CPU1"
DESCRIPTION = "Out-of-tree kernel module. Linux on CPU0 loads an ELF program \
into a reserved memory area and starts and stops it on CPU1. README.md gives \
the origin, the port changes, and the device tree binding."
LICENSE = "GPL-2.0-only"
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/GPL-2.0-only;md5=801f80980d171dd6425610833a22dbe6"

inherit module

SRC_URI = " \
    file://Makefile \
    file://zynq_remoteproc.c \
    "
S = "${UNPACKDIR}"

# module.bbclass names the package kernel-module-zynq-remoteproc.
RPROVIDES:${PN} += "kernel-module-zynq-remoteproc"

# Load the module at boot (/etc/modules-load.d/zynq_remoteproc.conf).
KERNEL_MODULE_AUTOLOAD += "zynq_remoteproc"

COMPATIBLE_MACHINE = "^pluto$"
