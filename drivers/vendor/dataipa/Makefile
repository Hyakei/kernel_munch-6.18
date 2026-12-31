# SPDX-License-Identifier: GPL-2.0-only
# munch IPA3 stage 2B: built-in only, minimum viable core.
# datarmnet/datarmnet-ext are NOT descended into here (see
# CONFIG_MUNCH_VENDOR_DATARMNET, default n, depends on !RMNET).
ccflags-y += -I$(srctree)/drivers/vendor/ipa_compat/include
ccflags-y += -I$(srctree)/drivers/vendor/dataipa/drivers/platform/msm/ipa
ccflags-y += -I$(srctree)/drivers/vendor/dataipa/drivers/platform/msm/ipa/ipa_v3
ccflags-y += -I$(srctree)/drivers/vendor/dataipa/drivers/platform/msm/gsi
ccflags-y += -DCONFIG_IPA3 -DCONFIG_GSI -DCONFIG_RMNET_IPA3
obj-$(CONFIG_MUNCH_VENDOR_IPA3) += drivers/platform/msm/gsi/
obj-$(CONFIG_MUNCH_VENDOR_IPA3) += drivers/platform/msm/ipa/
