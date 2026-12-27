#
# Copyright (C) 2014 The CyanogenMod Project
#           (C) 2017-2026 The LineageOS Project
#
# SPDX-License-Identifier: Apache-2.0
#
# Pantech VEGA Secret Note (EF59) on the mainline kernel: product configuration.
#

LOCAL_PATH := device/pantech/ef59

# Overlays
DEVICE_PACKAGE_OVERLAYS += \
    $(LOCAL_PATH)/overlay

# Vendor security patch level
PRODUCT_PROPERTY_OVERRIDES += \
    ro.lineage.build.vendor_security_patch=2016-09-01

# Keylayout: the touch keys of the touchscreen
PRODUCT_COPY_FILES += \
    $(LOCAL_PATH)/keylayout/Atmel_maXTouch_Touchscreen.kl:$(TARGET_COPY_OUT_VENDOR)/usr/keylayout/Atmel_maXTouch_Touchscreen.kl

# Camera: the sensor library of the rear IMX135 and the calibration library
# of its ROHM EEPROM
PRODUCT_PACKAGES += \
    libmmcamera_imx135 \
    libmmcamera_rohm_eeprom

# Camera: the IMX135 records no 4K
PRODUCT_COPY_FILES += \
    device/pantech/msm8974-common/configs/media_profiles_fhd_V1_0.xml:$(TARGET_COPY_OUT_ODM)/etc/media_profiles_V1_0.xml

# Lights: the backlight, the key backlight of the touch keys and the
# indicator of the LP5523
PRODUCT_PACKAGES += \
    android.hardware.lights-service.ef59

# Touchscreen: the configuration the mXT540S keeps in its NVRAM, and those
# of the glove and pen modes
PRODUCT_COPY_FILES += \
    $(LOCAL_PATH)/touch/maxtouch-mode1.cfg:$(TARGET_COPY_OUT_VENDOR)/firmware/maxtouch-mode1.cfg \
    $(LOCAL_PATH)/touch/maxtouch-mode2-text.cfg:$(TARGET_COPY_OUT_VENDOR)/firmware/maxtouch-mode2-text.cfg \
    $(LOCAL_PATH)/touch/maxtouch-mode2.cfg:$(TARGET_COPY_OUT_VENDOR)/firmware/maxtouch-mode2.cfg \
    $(LOCAL_PATH)/touch/maxtouch-mode3-text.cfg:$(TARGET_COPY_OUT_VENDOR)/firmware/maxtouch-mode3-text.cfg \
    $(LOCAL_PATH)/touch/maxtouch-mode3.cfg:$(TARGET_COPY_OUT_VENDOR)/firmware/maxtouch-mode3.cfg \
    $(LOCAL_PATH)/touch/maxtouch.cfg:$(TARGET_COPY_OUT_VENDOR)/firmware/maxtouch.cfg

# Touch: high sensitivity and the pen modes
PRODUCT_PACKAGES += \
    vendor.lineage.touch@1.0-service.pantech

# V-Pen Detection
PRODUCT_PACKAGES += \
     VPenDetect

# Privapp Whitelist
PRODUCT_COPY_FILES += \
    $(LOCAL_PATH)/configs/privapp-permissions-vpen.xml:$(TARGET_COPY_OUT_SYSTEM)/etc/permissions/privapp-permissions-vpen.xml

# NFC: the configuration of the PN547 of the vendor ROM
PRODUCT_COPY_FILES += \
    $(LOCAL_PATH)/configs/libnfc-nci.conf:$(TARGET_COPY_OUT_VENDOR)/etc/libnfc-nci.conf \
    $(LOCAL_PATH)/configs/libnfc-nxp.conf:$(TARGET_COPY_OUT_VENDOR)/etc/libnfc-nxp.conf

# Inherit from msm8974-common
$(call inherit-product, device/pantech/msm8974-common/msm8974.mk)
