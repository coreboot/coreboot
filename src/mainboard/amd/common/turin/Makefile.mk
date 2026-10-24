# SPDX-License-Identifier: GPL-2.0-only

bootblock-y += early_i2c.c
ramstage-y += board_id.c irq.c

ifneq ($(CONFIG_USE_AMD_BLOBS),y)
show_notices:: warn_no_turin_firmware
.PHONY: warn_no_turin_firmware
warn_no_turin_firmware:
	@printf '\n** NON-BOOTABLE IMAGE: AMD Turin firmware was not selected. **\n'
	@printf 'Select USE_AMD_BLOBS and a payload to build a bootable image.\n'
endif
