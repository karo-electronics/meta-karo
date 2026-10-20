MACHINEOVERRIDES =. "stcommon:stm32mpcommon:stm32mp2common:stm32mp2:"

DEFAULTTUNE ?= "cortexa35"

require karo-base.inc
require conf/machine/include/soc-family.inc
require conf/machine/include/arm/armv8a/tune-cortexa35.inc

MACHINE_FEATURES:append = " emmc"
MACHINE_FEATURES:append = " optee"
MACHINE_FEATURES:append = " gpu"

# GCNano GPU kernel module (out-of-tree, so not covered by 'kernel-modules').
# The matching GPU userland libraries are selected by the distro
# (gpu_vivante.inc) and installed by karo-image.inc.
MACHINE_EXTRA_RRECOMMENDS:append = " \
    ${@bb.utils.contains('MACHINE_FEATURES', 'gpu', 'gcnano-driver-stm32mp', '', d)} \
"

UBOOT_CONFIG ??= "${@ "optee" if 'optee' in d.getVar('MACHINE_FEATURES').split() else "trusted"} mfg noenv"

UBOOT_ENTRYPOINT = "0xc4000000"

DTB_OVERLAY_EXT = "dtb"
DTB_VENDOR_DIR = "st"

KERNEL_IMAGETYPE ?= "Image"

PREFERRED_VERSION_u-boot-karo = "2022.10"
PREFERRED_VERSION_linux-karo = "6.6"

# Kernel
KERNEL_DEVICETREE ?= "st/${DTB_BASENAME}.dtb"

# Set Serial consoles
SERIAL_CONSOLES ?= "115200;ttySTM0 ${@ " 115200;ttySTM1" if d.getVar('KARO_BASEBOARD') != "qsbase5" else ""} 115200;ttySTM2"

KARO_BOARD_PMIC ??= "stpmic2"

# =========================================================================
# boot scheme
# =========================================================================
# List of supported boot schemes
BOOTSCHEME_LABELS ??= "optee"
BOOTSCHEME_DEFAULT ??= "optee"

INITIAL_BOOTSCHEME[tf-a] = "usb"
INITIAL_BOOTSCHEME[fip] = "mfg"

BOOTLOADER_BINARIES = "tf-a.stm32 fip-ddr.bin fip.bin"

# =========================================================================
# tf-a
# =========================================================================
# Finally we must compile tf-a in all cases as we need trusted binary to boot
EXTRA_IMAGEDEPENDS += "tf-a-karo"
EXTRA_IMAGEDEPENDS += "optee-os"

# Set default TF-A config
TF_A_CONFIG = "usb"
TF_A_CONFIG:prepend = "${@bb.utils.contains('BOOTSCHEME_LABELS', 'trusted', 'trusted ', '', d)}"
TF_A_CONFIG:prepend = "${@bb.utils.contains('BOOTSCHEME_LABELS', 'optee', 'optee ', '', d)}"

# link TF_A_CONFIG to UBOOT_CONFIG
TF_A_CONFIG[mfg] = "usb"
TF_A_CONFIG[noenv] = "${@bb.utils.contains('BOOTSCHEME_LABELS', 'optee', "optee", "trusted", d)}"

TF_A_TOOLS_PLATFORM ?= "stm32mp2"
TF_A_DEVICETREE ?= "${SOC_FAMILY}-${MACHINE}"
TF_A_DDR_TARGET ??= "lpddr4"

# op-tee
OPTEE_CONF ?= "${DTB_BASENAME}"
STM32MP_SOC_NAME ?= "${SOC_PREFIX}"

BOARD_DRAM_SIZE ??= "0x20000000"

FIP_CONFIG += "${@bb.utils.contains('BOOTSCHEME_LABELS', 'optee', 'optee', '', d)}"

# Define config for each FIP_CONFIG
FIP_CONFIG[optee]   ?= "optee,${FIP_DEVICETREE_OPTEE}"

# List of device tree to use for fip binary creation
FIP_DEVICETREE_OPTEE   ?= "${STM32MP_DEVICETREE}"

# Define fiptool wrapper name
FIPTOOL_WRAPPER ?= "fiptool-stm32mp"

# Manage specific config to sign FIP
FIP_SIGN_SUFFIX ?= "${@bb.utils.contains('SIGN_ENABLE', '1', '${SIGN_SUFFIX}', '', d)}"
FIP_ENCRYPT_SUFFIX ?= "${@bb.utils.contains('ENCRYPT_ENABLE', '1', '${ENCRYPT_SUFFIX}', '', d)}"

# Configure use of BL31
FIP_BL31_ENABLE = "0"
FIP_BL31_ENABLE:stm32mp2common = "1"
