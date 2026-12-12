# Add files to the base-files recipe.

FILESEXTRAPATHS:prepend := "${THISDIR}/files:"

SRC_URI += " \
    file://aliases.sh \
    "

do_install:append() {
    install -D -m 0644 ${UNPACKDIR}/aliases.sh ${D}${sysconfdir}/profile.d/aliases.sh
}
