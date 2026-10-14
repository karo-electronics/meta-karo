DEPENDS:append = " \
    bc-native \
    bison-native \
    xxd-native \
    python3-setuptools-native \
"

require recipes-bsp/u-boot/u-boot.inc
require u-boot-karo-configure.inc
inherit karo-u-boot-localversion

FILESEXTRAPATHS:prepend := "${THISDIR}/${PN}/env:${THISDIR}/${PN}/defconfigs:${THISDIR}/${PN}/cfg:"

PROVIDES += "u-boot"

SIGN_KEY ?= ""
SIGN_KEY_PASS ?= ""
SIGN_PUB_KEY ?= ""
SIGN_PUB_KEY_HASH ?= ""
SIGN_ENABLE ?= "0"
SIGN_TOOL ?= ""

KARO_FW_ENV_DEV ?= "/dev/mmcblk0boot0"

KARO_UBOOT_SRC ?= "${UBOOT_SRC_DEFAULT}"
KARO_UBOOT_BRANCH ?= "${UBOOT_BRANCH_DEFAULT}"
KARO_UBOOT_REV ?= "${UBOOT_REV_DEFAULT}"

UBOOT_SRC = "${KARO_UBOOT_SRC}"
UBOOT_BRANCH = "${KARO_UBOOT_BRANCH}"
UBOOT_REV = "${KARO_UBOOT_REV}"

SRC_URI = "${UBOOT_SRC};branch=${SRCBRANCH}"
SRCBRANCH = "${UBOOT_BRANCH}"
SRCREV = "${UBOOT_REV}"

S = "${WORKDIR}/git"
B = "${WORKDIR}/build"

UBOOT_FEATURES:append = "${@ " " + d.getVar('KARO_BASEBOARD') if d.getVar('KARO_BASEBOARD') in "qsbase1 qsbase4".split() else ""}"
UBOOT_FEATURES:append = "${@ bb.utils.contains('MACHINE_FEATURES', 'emmc', ' emmc', '', d)}"
UBOOT_FEATURES:append = "${@ bb.utils.contains('DISTRO_FEATURES', 'rauc', ' rauc', '', d)}"
UBOOT_FEATURES:append = "${@ bb.utils.contains('DISTRO_FEATURES', 'copro', ' copro', '', d)}"
UBOOT_FEATURES:append = " fastboot"

UBOOT_ENV_FILE ?= "${@ "%s%s" % (d.getVar('MACHINE'), \
                       "-" + d.getVar('KARO_BASEBOARD') \
                       if d.getVar('KARO_BASEBOARD') != "" else "")}"

SRC_URI:append = "${@ " file://%s.env;subdir=git/%s" % \
                      (d.getVar('UBOOT_ENV_FILE'), d.getVar('UBOOT_BOARD_DIR')) \
                      if d.getVar('UBOOT_ENV_FILE') != "" else ""} \
"

SRC_URI:append = " \
    file://dts/${UBOOT_DTB_NAME}.dts;subdir=git/arch/arm \
    file://dts/${UBOOT_DTB_NAME}-u-boot.dtsi;subdir=git/arch/arm \
    file://dts/${DTB_BASENAME}.dts;subdir=git/arch/arm \
    file://dts/${DTB_BASENAME}-u-boot.dtsi;subdir=git/arch/arm \
"

SRC_URI:append = " file://u-boot-cfg.${SOC_PREFIX}"
SRC_URI:append = " file://u-boot-cfg.${SOC_FAMILY}"
SRC_URI:append = " file://u-boot-cfg.${MACHINE}"
SRC_URI:append = "${@ "".join(map(lambda f: " file://u-boot-cfg.%s" % f, d.getVar('UBOOT_CONFIG').split()))}"
SRC_URI:append = "${@ "".join(map(lambda f: " file://%s.cfg" % f, d.getVar('UBOOT_FEATURES').split()))}"

def get_tfa_configs(d):
    cfg = ()
    for type in d.getVar('UBOOT_CONFIG').split():
        tfa_cfg = d.getVarFlag('TF_A_CONFIG', type, True)
        if tfa_cfg == None:
            bb.debug(2, "TF_A_CONFIG[%s] is not defined" % type)
            tfa_cfg = type
        bb.debug(2, "TF_A_CONFIG[%s]='%s'" % (type, tfa_cfg))
        cfg += (tfa_cfg,)
    return " ".join(cfg)
TF_A_CONFIGS = "${@ get_tfa_configs(d)}"

EXTRA_OEMAKE:append = " V=0"

do_deploy[depends] += "virtual/trusted-firmware-a:do_deploy"
do_deploy[depends] += "${@bb.utils.contains('MACHINE_FEATURES', 'optee', 'optee-os:do_deploy', '', d)}"

# Verify that a config fragment is accepted by kconfig
karo_check_config() {
    local src="$1"
    local cfg="$2"
    fgrep -f "$src" "${cfg}/.config" || true
    local applied=$(fgrep -f "$src" "${cfg}/.config" | wc -l)
    local configured=$(cat "$src" | wc -l)
    if [ $applied != $configured ];then
        bbwarn "The following items of '$(basename "$src")' have not been accepted by Kconfig"
        bbwarn ">>>$(fgrep -f "$src" "${cfg}/.config" | fgrep -vf - "$src")<<<"
        local p="$(fgrep -f "$src" "${cfg}/.config" | fgrep -vf - "$src" | \
                sed 's/^# //;s/[= ].*$//')"

        local pat
        for pat in $p;do
            if grep -q "$pat" "${cfg}/.config";then
                bbwarn "Actual Kconfig value of '$pat' is: '$(grep "$pat" "${cfg}/.config")'"
            else
                bbwarn "'$pat' is not present in '$(basename "$cfg")/.config"
            fi
        done
        applied="$(fgrep -f "$src" "${cfg}/defconfig" | wc -l)"
        if [ $applied != $configured ];then
            p="$(fgrep -f "$src" "${cfg}/defconfig" | fgrep -vf - "$src" | \
                    sed 's/^# //;s/[= ].*$//')"
            for pat in $p;do
                bbwarn "'$(fgrep "$pat" "$src")' is obsolete in '$(basename "$src")'"
            done
        fi
    fi
}

do_check_config() {
    bbnote "Checking defconfig consistency"
    if [ -n "${UBOOT_CONFIG}" ];then
        i=0
        for config in ${UBOOT_MACHINE};do
            i=$(expr $i + 1)
            c="${B}/${config}"
            cp -v "${WORKDIR}/u-boot-cfg.${SOC_PREFIX}" "${c}/.config"
            if [ "${SOC_FAMILY}" != "${SOC_PREFIX}" ];then
                merge_config.sh -m -r -O "${c}" "${c}/.config" "${WORKDIR}/u-boot-cfg.${SOC_FAMILY}"
            fi
            merge_config.sh -m -r -O "${c}" "${c}/.config" "${WORKDIR}/u-boot-cfg.${MACHINE}"
            j=0
            for type in ${UBOOT_CONFIG};do
                j=$(expr $j + 1)
                [ $j = $i ] || continue
                if [ -s "${WORKDIR}/u-boot-cfg.${type}" ];then
                    bbnote "Appending '$type' specific config to '$(basename "${c}")/.config'"
                    merge_config.sh -m -r -O "${c}" "${c}/.config" "${WORKDIR}/u-boot-cfg.${type}"
                fi
                break
            done
            oe_runmake -C ${c} olddefconfig
            karo_check_config "${WORKDIR}/u-boot-cfg.${SOC_PREFIX}" "${c}"
            if [ "${SOC_FAMILY}" != "${SOC_PREFIX}" ];then
                karo_check_config "${WORKDIR}/u-boot-cfg.${SOC_FAMILY}" "${c}"
            fi
            karo_check_config "${WORKDIR}/u-boot-cfg.${MACHINE}" "${c}"
            karo_check_config "${WORKDIR}/u-boot-cfg.${type}" "${c}"
            for feature in ${UBOOT_FEATURES} ${MACHINE_FEATURES};do
                [ -s "${WORKDIR}/${feature}.cfg" ] || continue
                bbnote "Appending '$feature' specific config to '$(basename "${c}")/.config'"
                merge_config.sh -m -r -O "${c}" "${c}/.config" "${WORKDIR}/${feature}.cfg"
                oe_runmake -C ${c} olddefconfig
                karo_check_config "${WORKDIR}/${feature}.cfg" "${c}"
            done
            karo_check_config "${WORKDIR}/u-boot-cfg.${SOC_PREFIX}" "${c}"
            if [ "${SOC_FAMILY}" != "${SOC_PREFIX}" ];then
                karo_check_config "${WORKDIR}/u-boot-cfg.${SOC_FAMILY}" "${c}"
            fi
            karo_check_config "${WORKDIR}/u-boot-cfg.${MACHINE}" "${c}"

            # restore the original config
            cp -v "${c}/defconfig" "${c}/.config"
            oe_runmake -C "${c}" olddefconfig
        done
    else
        cp -v "${WORKDIR}/u-boot-cfg.${SOC_PREFIX}" "${B}/.config"
        if [ "${SOC_FAMILY}" != "${SOC_PREFIX}" ];then
            merge_config.sh -m -r -O "${B}" "${B}/.config" "${WORKDIR}/u-boot-cfg.${SOC_FAMILY}"
            oe_runmake -C ${B} olddefconfig
        fi
        merge_config.sh -m -r -O "${B}" "${B}/.config" "${WORKDIR}/u-boot-cfg.${MACHINE}"
        oe_runmake -C ${B} olddefconfig
        karo_check_config "${WORKDIR}/u-boot-cfg.${SOC_PREFIX}" "${B}"
        if [ "${SOC_FAMILY}" != "${SOC_PREFIX}" ];then
            karo_check_config "${WORKDIR}/u-boot-cfg.${SOC_FAMILY}" "${B}"
        fi
        karo_check_config "${WORKDIR}/u-boot-cfg.${MACHINE}" "${B}"
        for feature in ${UBOOT_FEATURES} ${MACHINE_FEATURES};do
            [ -s "${WORKDIR}/${feature}.cfg" ] || continue
            bbnote "Appending '$feature' specific config to '$(basename "${c}")/.config'"
            merge_config.sh -m -r -O "${c}" "${c}/.config" "${WORKDIR}/${feature}.cfg"
            oe_runmake -C ${c} olddefconfig
            karo_check_config "${WORKDIR}/${feature}.cfg" "${c}"
        done

        # restore the original config
        cp -v "${B}/defconfig" "${B}/.config"
        oe_runmake -C "${B}" olddefconfig
    fi
}
addtask do_check_config after do_savedefconfig
do_check_config[nostamp] = "1"

do_savedefconfig() {
    if [ -n "${UBOOT_CONFIG}" ];then
        for config in ${UBOOT_MACHINE}; do
            bbplain "Saving ${config} defconfig to:\n${B}/${config}/defconfig"
            oe_runmake -C ${B}/${config} savedefconfig
        done
    else
        bbplain "Saving defconfig to:\n${B}/defconfig"
        oe_runmake -C ${B} savedefconfig
    fi
}

do_updatedefconfig() {
    if [ -n "${KARO_BASEBOARD}" ];then
        mach="${MACHINE}-${KARO_BASEBOARD}"
    else
        mach="${MACHINE}"
    fi
    if [ -n "${UBOOT_CONFIG}" ];then
        i=0
        for config in ${UBOOT_MACHINE};do
            i=$(expr $i + 1)
            j=0
            for type in ${UBOOT_CONFIG};do
                j=$(expr $j + 1)
                [ $j = $i ] || continue
                if [ "$type" = "default" ];then
                    bbplain "Saving defconfig to:\n${S}/configs/${mach}_${type}_defconfig"
                    install -v "${B}/${config}/defconfig" "${S}/configs/${mach}_${type}_defconfig"
                else
                    bbplain "Saving defconfig to:\n${S}/configs/${mach}_${type}_defconfig"
                    install -v "${B}/${config}/defconfig" "${S}/configs/${mach}_${type}_defconfig"
                fi
                break
            done
            unset j
        done
        unset i
    else
        bbplain "Saving defconfig to:\n${S}/configs/${mach}_defconfig"
        install -v "${B}/defconfig" "${S}/configs/${mach}_defconfig"
    fi
}
addtask do_updatedefconfig after do_savedefconfig

python do_env_overlays() {
    import os
    import shutil

    if d.getVar('KARO_BASEBOARDS') == None:
        bb.warn("KARO_BASEBOARDS is undefined")
        return 1
    if d.getVar('UBOOT_ENV_FILE') == None:
        bb.warn("UBOOT_ENV_FILE is undefined")
        return 1

    overlays = []
    for baseboard in d.getVar('KARO_BASEBOARDS').split():
        ovlist = d.getVarFlag('KARO_DTB_OVERLAYS', baseboard, True)
        if ovlist == None:
            bb.note("No overlays defined for '%s' on baseboard '%s'" % (d.getVar('MACHINE'), baseboard))
            continue

        ovl = "overlays_%s=" % baseboard
        dlm = ""
        for ov in ovlist.split():
            ovf = ov.split(",")
            # omit alternatively used overlays
            if len(ovf) == 1:
                ovl += dlm + ovf[0]
                dlm = " "
        overlays += [ovl]

    src_file = "%s/%s/%s.env" % (d.getVar('S'), d.getVar('UBOOT_BOARD_DIR'), d.getVar('UBOOT_ENV_FILE'))
    if d.getVar('UBOOT_CONFIG') != None:
        configs = d.getVar('UBOOT_MACHINE').split()
    else:
        configs = (d.getVar('MACHINE'))

    for config in configs:
        dst_dir = "%s/%s/%s" % (d.getVar('B'), config, d.getVar('UBOOT_BOARD_DIR'))
        bb.utils.mkdirhier(dst_dir)
        env_file = os.path.join(dst_dir, os.path.basename(src_file))
        bb.note("Copying %s to %s" % (src_file, env_file))
        shutil.copyfile(src_file, env_file)
        f = open(env_file, 'a')
        for ov in overlays:
            bb.note("Adding '%s' to '%s'" % (ov, env_file))
            f.write("%s\n" % ov)
        f.write("soc_prefix=%s\n" % (d.getVar('SOC_PREFIX') or ""))
        f.write("soc_family=%s\n" % (d.getVar('SOC_FAMILY') or ""))
        f.close()
}
addtask do_env_overlays before do_compile after do_configure
do_env_overlays[vardeps] += "KARO_BASEBOARDS KARO_DTB_OVERLAYS"
