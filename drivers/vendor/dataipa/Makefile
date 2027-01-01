# SPDX-License-Identifier: GPL-2.0-only
# munch IPA3 stage 2B: built-in only, minimum viable core.
# datarmnet/datarmnet-ext are NOT descended into here (see
# CONFIG_MUNCH_VENDOR_DATARMNET, default n, depends on !RMNET).
subdir-ccflags-y += -I$(srctree)/drivers/vendor/ipa_compat/include
subdir-ccflags-y += -I$(srctree)/drivers/vendor/dataipa/drivers/platform/msm/ipa
subdir-ccflags-y += -I$(srctree)/drivers/vendor/dataipa/drivers/platform/msm/ipa/ipa_v3
subdir-ccflags-y += -I$(srctree)/drivers/vendor/dataipa/drivers/platform/msm/gsi
subdir-ccflags-y += -DCONFIG_IPA3 -DCONFIG_GSI -DCONFIG_RMNET_IPA3
obj-y += drivers/
subdir-ccflags-$(CONFIG_MUNCH_VENDOR_IPA3_MPM) += -DCONFIG_IPA3_MHI_PRIME_MANAGER=1
subdir-ccflags-y += -I$(srctree)/drivers/vendor/dataipa/drivers/platform/msm/gsi/gsihal
subdir-ccflags-y += -I$(srctree)/drivers/vendor/dataipa/drivers/platform/msm/ipa/ipa_v3/ipahal
subdir-ccflags-y += -Wno-error=missing-prototypes -Wno-error=strict-prototypes
subdir-ccflags-y += -Wno-error=format -Wno-error=implicit-fallthrough -Wno-error=undef
subdir-ccflags-y += -I$(srctree)
subdir-ccflags-y += -DCONFIG_IPA3_REGDUMP -DCONFIG_IPA3_REGDUMP_IPA_4_5
