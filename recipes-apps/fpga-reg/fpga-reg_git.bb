SUMMARY = "FPGA register read and write tool"
DESCRIPTION = "fpga_reg command line tool from the common-linux repository. \
It reads and writes 32-bit registers through /dev/mem (similar to devmem)."
HOMEPAGE = "https://github.com/cweave72/common-linux"

LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://LICENSE;md5=c68ac057b89976a329b99acf3c4eb9d6"

# The recipe fetches the commit in SRCREV. Change SRCREV to use new code.
SRC_URI = "git://github.com/cweave72/common-linux.git;protocol=https;branch=main"
SRCREV = "3268e68e48561091609e784a705217aae38731b4"
PV = "0.1+git"

# The cmake class runs cmake with the cross toolchain file, then
# "cmake --build" and "cmake --install" into ${D}.
inherit cmake

# The library is static and links into the tool. The image needs no library package.
EXTRA_OECMAKE = "-DFPGA_REG_BUILD_TOOL=ON"
