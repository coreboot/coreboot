/* SPDX-License-Identifier: GPL-2.0-only */

#include <cpu/x86/smm.h>
#include <device/device.h>

void smm_pci_get_stored_resources(const volatile struct smm_pci_resource_info **out_slots,
				  size_t *out_size)
{
	*out_slots = smm_get_pci_resource_store();
	*out_size = CONFIG_SMM_PCI_RESOURCE_STORE_NUM_SLOTS;
}
