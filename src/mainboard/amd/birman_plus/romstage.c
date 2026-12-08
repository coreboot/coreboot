/* SPDX-License-Identifier: GPL-2.0-only */
#include <gpio.h>
#include <soc/platform_descriptors.h>

static const struct soc_amd_gpio gpio_pcie_reset[] = {
	/* PCIE_RST0_L */
	PAD_NFO(GPIO_26, PCIE_RST0_L, HIGH),
	/* PCIE_RST1_L */
	PAD_NFO(GPIO_27, PCIE_RST1_L, HIGH),
	/* M2_SSD0_RST_L */
	PAD_GPO(GPIO_78, HIGH),
	/* M2_SSD1_RST_L */
	PAD_GPO(GPIO_79, HIGH),
};

void mb_pre_fspm(FSP_M_CONFIG *mcfg)
{
	/*
	 * Release PCIe devices from reset. There's no global PCIe reset line
	 * driven by hardware when CPU resets. Assume assertion was long enough
	 * as loading romstage and FSP-M takes some time.
	 */
	gpio_configure_pads(gpio_pcie_reset, ARRAY_SIZE(gpio_pcie_reset));
}
