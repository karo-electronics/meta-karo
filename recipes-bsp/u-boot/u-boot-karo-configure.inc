# Override of the u-boot-configure.inc hook: assemble the U-Boot build
# configuration in ${B}/${config} from the Ka-Ro config fragments instead
# of applying a defconfig from ${S}/configs.
uboot_configure_config() {
    config=$1
    type=$2

    bbnote "Copying 'u-boot-cfg.${SOC_PREFIX}' to '${B}/${config}/.config'"
    mkdir -p "${B}/${config}"
    cat "${WORKDIR}/u-boot-cfg.${SOC_PREFIX}" > "${B}/${config}/.config"
    if [ "${SOC_FAMILY}" != "${SOC_PREFIX}" ];then
        bbnote "Appending 'u-boot-cfg.${SOC_FAMILY}' to '${B}/${config}/.config'"
        cat "${WORKDIR}/u-boot-cfg.${SOC_FAMILY}" >> "${B}/${config}/.config"
    fi
    bbnote "Appending 'u-boot-cfg.${MACHINE}' to '${B}/${config}/.config'"
    cat "${WORKDIR}/u-boot-cfg.${MACHINE}" >> "${B}/${config}/.config"
    if [ -s "${WORKDIR}/u-boot-cfg.${type}" ];then
        bbnote "Appending 'u-boot-cfg.${type}' to '${B}/${config}/.config'"
        cat "${WORKDIR}/u-boot-cfg.${type}" >> "${B}/${config}/.config"
    fi
    for feature in ${UBOOT_FEATURES};do
        bbnote "Appending '$feature' specific config to '${B}/${config}/.config'"
        cat "${WORKDIR}/${feature}.cfg" >> "${B}/${config}/.config"
    done
    oe_runmake -C ${S} O=${B}/${config} olddefconfig
}

# Override of the u-boot-configure.inc hook for single-config builds
uboot_configure() {
    bbnote "Copying 'u-boot-cfg.${SOC_PREFIX}' to '${B}/.config'"
    mkdir -p "${B}"
    cat "${WORKDIR}/u-boot-cfg.${SOC_PREFIX}" > "${B}/.config"
    if [ "${SOC_FAMILY}" != "${SOC_PREFIX}" ];then
        bbnote "Appending 'u-boot-cfg.${SOC_FAMILY}' to '${B}/.config'"
        cat "${WORKDIR}/u-boot-cfg.${SOC_FAMILY}" >> "${B}/.config"
    fi
    bbnote "Appending 'u-boot-cfg.${MACHINE}' to '${B}/.config'"
    cat "${WORKDIR}/u-boot-cfg.${MACHINE}" >> "${B}/.config"
    oe_runmake -C ${S} O=${B} olddefconfig
}

# Apply Ka-Ro specific settings (default DTB and default env file).
do_configure:append() {
    tmpfile="`mktemp cfg-XXXXXX.tmp`"
    if [ -z "$tmpfile" ];then
        bbfatal "Failed to create tmpfile"
    fi
    add_conf() {
        [ $# = 2 ] || return 0
        echo "$1=$2" >> "$tmpfile"
    }

    bbnote "UBOOT_DTB_NAME='${UBOOT_DTB_NAME}'"
    add_conf CONFIG_DEFAULT_DEVICE_TREE "\"${UBOOT_DTB_NAME}\""

    if ! grep -qF "${UBOOT_DTB_NAME}.dtb" ${S}/arch/arm/dts/Makefile; then
        sed -i "/^targets /i dtb-y += ${UBOOT_DTB_NAME}.dtb" ${S}/arch/arm/dts/Makefile
    fi

    bbnote "UBOOT_ENV_FILE='${UBOOT_ENV_FILE}'"
    if [ -n "${UBOOT_ENV_FILE}" ];then
        add_conf CONFIG_USE_DEFAULT_ENV_FILE y
        add_conf CONFIG_DEFAULT_ENV_FILE "\"board/\$(VENDOR)/\$(BOARD)/${UBOOT_ENV_FILE}.env\""
    else
        echo "# CONFIG_USE_DEFAULT_ENV_FILE is not set" >> "$tmpfile"
    fi

    if [ -n "${UBOOT_CONFIG}" ];then
        for config in ${UBOOT_MACHINE};do
            c="${B}/${config}"
            oe_runmake -C "${c}" oldconfig
            merge_config.sh -m -r -O "${c}" "${c}/.config" "$tmpfile"
            oe_runmake -C "${c}" oldconfig
        done
    else
        c=${B}
        oe_runmake -C "${B}" oldconfig
        merge_config.sh -m -r -O "${B}" "${B}/.config" "$tmpfile"
        oe_runmake -C "${B}" oldconfig
    fi

    rm -f "$tmpfile"

    if ${@ bb.utils.contains('DISTRO_FEATURES', 'u-boot-fw-utils', "true", "false", d)};then
        env_offset=$(sed -n '/^CONFIG_ENV_OFFSET=/{s/^.*=//;p}' ${c}/.config)
        env_size=$(sed -n '/^CONFIG_ENV_SIZE=/{s/^.*=//;p}' ${c}/.config)
        printf "%s\t0x%08x\t0x%08x\n" \
            "${KARO_FW_ENV_DEV}" "$env_offset" "$env_size" > ${WORKDIR}/fw_env.config
    fi
}
