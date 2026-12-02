KBUILD_BUILD_USER := "support"
KBUILD_BUILD_HOST := "karo-electronics.de"

require utilities.inc

# build u-boot with image
EXTRA_IMAGEDEPENDS += "u-boot-karo"
PREFERRED_PROVIDER_u-boot ??= "u-boot-karo"
PREFERRED_PROVIDER_virtual/bootloader ??= "u-boot-karo"

BUILD_REPRODUCIBLE_BINARIES ?= "0"
INHERIT:remove = "${@'reproducible_build' if d.getVar('BUILD_REPRODUCIBLE_BINARIES') == '0' else ''}"

PREFERRED_PROVIDER_virtual/kernel ??= "linux-karo"

MACHINEOVERRIDES =. "use-mainline-bsp:"

FIPTOOL_DIR = "fiptool"

# Ship kernel modules
MACHINE_EXTRA_RRECOMMENDS = " \
    kernel-modules \
"

MACHINE_FEATURES = " \
    alsa \
    rtc \
    serial \
    usbgadget \
    usbhost \
    vfat \
"

# Set DTB variables
KARO_BASEBOARD ??= ""
DTB_OVERLAY_EXT ?= "dtbo"
DTB_VENDOR_DIR ?= ""
DTB_BASENAME ?= "${SOC_FAMILY}-${MACHINE}"
UBOOT_DTB_NAME ?= "${@ "${DTB_BASENAME}%s" % ("-${KARO_BASEBOARD}" if "${KARO_BASEBOARD}" != "" else "")}"

# Secure boot private key directory
SB_KEYS_DIR ?= "${BSPDIR}/private/keys"

# Blacklist evbug kernel module
KERNEL_MODULE_PROBECONF += "evbug"
module_conf_evbug = "blacklist evbug"

IMAGE_BOOT_FILES ?= " \
    ${KERNEL_IMAGETYPE} \
    ${@bb.utils.contains('KERNEL_IMAGETYPE', 'fitImage', '', '${@make_dtb_boot_files(d)}', d)} \
"

IMAGE_FSTYPES ?= "tar.zst"
