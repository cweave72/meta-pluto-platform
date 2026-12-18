SUMMARY = "Bare-metal test program for Zynq CPU1"
DESCRIPTION = "Small ELF program for the zynq-remoteproc module. It writes a \
heartbeat counter and a command echo into a status block that Linux reads \
through /dev/mem. It does not use the UART, the GIC, or the caches."
LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/MIT;md5=0835ade698e0bcf8506ecda2f7b4f302"

SRC_URI = " \
    file://Makefile \
    file://link.ld \
    file://start.S \
    file://main.c \
    "
S = "${UNPACKDIR}"

# The link address agrees with the reserved memory in the AMP device tree.
PACKAGE_ARCH = "${MACHINE_ARCH}"
COMPATIBLE_MACHINE = "^pluto$"

# ${CC} has the machine tune flags. The Makefile adds the bare-metal flags and
# ignores the Linux CFLAGS and LDFLAGS. DEBUG_PREFIX_MAP removes the build
# paths from the debug information (QA check "buildpaths").
do_compile() {
    oe_runmake CC="${CC}" ARCHFLAGS="" EXTRA_CFLAGS="${DEBUG_PREFIX_MAP}"
}

# remoteproc loads programs from /lib/firmware.
do_install() {
    install -D -m 0644 ${B}/cpu1-hello.elf ${D}${nonarch_base_libdir}/firmware/cpu1-hello.elf
}

FILES:${PN} = "${nonarch_base_libdir}/firmware/cpu1-hello.elf"

# Keep the symbols for debug with JTAG. The file is not a Linux program.
INHIBIT_PACKAGE_STRIP = "1"
INHIBIT_PACKAGE_DEBUG_SPLIT = "1"
INSANE_SKIP:${PN} += "arch ldflags"
