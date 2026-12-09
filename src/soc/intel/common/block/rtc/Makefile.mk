## SPDX-License-Identifier: GPL-2.0-only
bootblock-$(CONFIG_SOC_INTEL_COMMON_BLOCK_RTC) += rtc.c
romstage-$(CONFIG_SOC_INTEL_COMMON_BLOCK_RTC) += rtc.c
ramstage-$(CONFIG_SOC_INTEL_COMMON_BLOCK_RTC) += rtc.c

bootblock-$(CONFIG_INTEL_HAS_TOP_SWAP) += topswap.c
verstage-$(CONFIG_INTEL_HAS_TOP_SWAP) += topswap.c
romstage-$(CONFIG_INTEL_HAS_TOP_SWAP) += topswap.c
postcar-$(CONFIG_INTEL_HAS_TOP_SWAP) += topswap.c
ramstage-$(CONFIG_INTEL_HAS_TOP_SWAP) += topswap.c
smm-$(CONFIG_INTEL_HAS_TOP_SWAP) += topswap.c
