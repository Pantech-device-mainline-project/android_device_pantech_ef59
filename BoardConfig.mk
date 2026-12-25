#
# Copyright (C) 2016 The CyanogenMod Project
#           (C) 2017-2026 The LineageOS Project
#
# SPDX-License-Identifier: Apache-2.0
#
# Pantech VEGA Secret Note (EF59) on the mainline kernel: board configuration.
#

DEVICE_PATH := device/pantech/ef59

include device/pantech/msm8974-common/BoardConfigCommon.mk

# Init
TARGET_INIT_VENDOR_LIB := libinit_ef59
TARGET_RECOVERY_DEVICE_MODULES := libinit_ef59

# Kernel: the aboot reads a QCDT dt.img of the EF59 DTBs alone
TARGET_CUSTOM_DTBTOOL := dtbtool_ef59
TARGET_KERNEL_CONFIG := \
    qcom_defconfig \
    pantech-msm8974.config \
    ef59.config

# OTA
TARGET_OTA_ASSERT_DEVICE := ef59l,ef59s,ef59k,ef59

# Partitions
BOARD_USERDATAIMAGE_PARTITION_SIZE := 26534215680

# Properties
TARGET_SYSTEM_PROP += $(DEVICE_PATH)/system.prop
TARGET_VENDOR_PROP += $(DEVICE_PATH)/vendor.prop
