SUMMARY = "Platform default FPGA bitstream"
DESCRIPTION = "Deploys the default bitstream as pluto-default.bit. \
The pluto-fit recipe puts it into the FIT image. u-boot loads it at boot. \
The package installs /lib/firmware/pluto-default.bit.bin for the Linux FPGA manager."
LICENSE = "CLOSED"

SRC_URI = "file://bit2bin.py"
S = "${UNPACKDIR}"

# Path of the .bit file. Set it in local.conf.
# Empty: use the ADI stock system_top.bit from pluto-jtag-bootstrap.
PLUTO_BITSTREAM ?= ""

python () {
    bit = d.getVar("PLUTO_BITSTREAM")
    if bit:
        # Run do_compile again when the bitstream file changes.
        d.appendVarFlag("do_compile", "file-checksums", " %s:True" % bit)
    else:
        d.appendVarFlag("do_compile", "depends", " pluto-jtag-bootstrap:do_deploy")
}

inherit deploy

COMPATIBLE_MACHINE = "^pluto$"
PACKAGE_ARCH = "${MACHINE_ARCH}"
INHIBIT_DEFAULT_DEPS = "1"

do_configure[noexec] = "1"

# pluto-default.bit: the .bit file for u-boot (FIT image).
# pluto-default.bit.bin: the same configuration data for the Linux FPGA
# manager, without the header and with each 32-bit word byte-swapped.
do_compile() {
    bit="${PLUTO_BITSTREAM}"
    [ -n "$bit" ] || bit="${DEPLOY_DIR_IMAGE}/adi-jtag-bootstrap/system_top.bit"
    if [ ! -f "$bit" ]; then
        bbfatal "Bitstream file not found: $bit"
    fi
    install -m 0644 "$bit" ${B}/pluto-default.bit
    python3 ${S}/bit2bin.py ${B}/pluto-default.bit ${B}/pluto-default.bit.bin
}

do_install() {
    install -D -m 0644 ${B}/pluto-default.bit.bin ${D}${nonarch_base_libdir}/firmware/pluto-default.bit.bin
}

FILES:${PN} = "${nonarch_base_libdir}/firmware/pluto-default.bit.bin"

do_deploy() {
    install -m 0644 ${B}/pluto-default.bit ${DEPLOYDIR}/pluto-default.bit
}
addtask deploy after do_compile before do_build
