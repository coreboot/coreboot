/* SPDX-License-Identifier: GPL-2.0-only */

#include <bl31.h>
#include <bootstate.h>
#include <cbfs.h>
#include <device/device.h>
#include <soc/clock.h>
#include <soc/cpucp.h>
#include <soc/mmu.h>
#include <soc/mmu_common.h>
#include <soc/pcie.h>
#include <soc/qspi_common.h>
#include <soc/symbols_common.h>

#define SPI_BUS_CLOCK_FREQ (50 * MHz)

/*
 * FIXME: Reduce SPI Frequency to 50-MHz to improve
 * the platform stability during payload stage.
 */
void soc_prepare_bl31_handoff(void)
{
	printk(BIOS_WARNING, "%s: Reduce SPI frequency to 50MHz to better stability\n",
		__func__);
	qspi_set_bus_clock(SPI_BUS_CLOCK_FREQ);
}

static void preload_bl31(void)
{
	if (!CONFIG(ARM64_USE_ARM_TRUSTED_FIRMWARE) || !CONFIG(CBFS_PRELOAD))
		return;

	cbfs_preload(CONFIG_CBFS_PREFIX"/bl31");
}

static struct device_operations pci_domain_ops = {
	.read_resources = &qcom_pci_domain_read_resources,
	.set_resources = &pci_domain_set_resources,
	.scan_bus = &pci_host_bridge_scan_bus,
	.enable = &qcom_setup_pcie_host,
};

static void soc_read_resources(struct device *dev)
{
	ram_range(dev, 0, (uintptr_t)region_offset(ddr_region), region_sz(ddr_region));
	reserved_ram_range(dev, 1, (uintptr_t)_dram_soc, REGION_SIZE(dram_soc));
	reserved_ram_range(dev, 2, (uintptr_t)_dram_wlan, REGION_SIZE(dram_wlan));
	reserved_ram_range(dev, 3, (uintptr_t)_dram_wpss, REGION_SIZE(dram_wpss));
	reserved_ram_range(dev, 4, (uintptr_t)_dram_aop, REGION_SIZE(dram_aop));
	reserved_ram_range(dev, 5, (uintptr_t)_dram_cpucp, REGION_SIZE(dram_cpucp));
}

static void soc_init(struct device *dev)
{
	cpucp_fw_load_reset();
	preload_bl31();
}

static struct device_operations soc_ops = {
	.read_resources = soc_read_resources,
	.set_resources = noop_set_resources,
	.init = soc_init,
};

static void enable_soc_dev(struct device *dev)
{
	/* Set the operations if it is a special bus type */
	if (dev->path.type == DEVICE_PATH_DOMAIN) {
		if (mainboard_needs_pcie_init())
			dev->ops = &pci_domain_ops;
		else
			printk(BIOS_DEBUG, "Skip setting PCIe ops\n");
	} else if (dev->path.type == DEVICE_PATH_CPU_CLUSTER)
		dev->ops = &soc_ops;
}

struct chip_operations soc_qualcomm_dougie_ops = {
	.name = "SOC Qualcomm Dougie",
	.enable_dev = enable_soc_dev,
};
