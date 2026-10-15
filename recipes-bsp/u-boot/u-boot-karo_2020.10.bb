DESCRIPTION = "U-Boot for Ka-Ro electronics Computer-On-Modules (Renesas)."
LICENSE = "GPL-2.0-only"
LIC_FILES_CHKSUM = "file://Licenses/README;md5=5a7450c57ffe5ae63fd732446b988025"

PN = "u-boot-karo"

UBOOT_SRC_DEFAULT = "git://github.com/karo-electronics/karo-tx-uboot.git;protocol=https"
UBOOT_BRANCH_DEFAULT = "karo-txrz"
UBOOT_REV_DEFAULT = "4df22e6d47d6c78d1274145e2a530e4fa53d6f10"

CVE_PRODUCT = "denx:u-boot"
CVE_VERSION = "2020.10"

DEPENDS:append = " fiptool-native"

UBOOT_BOARD_DIR = "board/karo/txrz"

require u-boot-karo.inc

do_deploy:prepend() {
    install -d "${DEPLOYDIR}/${FIPTOOL_DIR}"
}

uboot_deploy_config() {
    config=$1
    type=$2

    fiptool create --align 16 \
        --soc-fw "${DEPLOY_DIR_IMAGE}/${FIPTOOL_DIR}/bl31-${MACHINE}.bin" \
        --nt-fw "${B}/${config}/u-boot-${type}.bin" "${DEPLOYDIR}/${FIPTOOL_DIR}/fip-${MACHINE}-${type}.bin"
    if [ "$type" = "generic" ];then
        ln -s ${FIPTOOL_DIR}/fip-${MACHINE}-${type}.bin "${DEPLOYDIR}/fip-${MACHINE}.bin"
    fi
}

uboot_deploy () {
    fiptool create --align 16 --soc-fw "${DEPLOY_DIR_IMAGE}/${FIPTOOL_DIR}/bl31-${MACHINE}.bin" \
        --nt-fw "${B}/u-boot.bin" "${DEPLOYDIR}/${FIPTOOL_DIR}/fip-${MACHINE}.bin"
}

COMPATIBLE_MACHINE = "(txrz-.*|qsrz-.*)"
