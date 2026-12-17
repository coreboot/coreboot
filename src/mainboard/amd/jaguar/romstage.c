/* SPDX-License-Identifier: GPL-2.0-only */
#include <console/console.h>
#include <ec/acpi/ec.h>
#include <gpio.h>
#include <static.h>
#include <soc/aoac_defs.h>
#include <soc/soc_util.h>
#include <soc/platform_descriptors.h>
#include <stdint.h>
#include <types.h>
#include "ec.h"
#include "board_config.h"

#define XGBE_PORT_0 0
#define XGBE_PORT_1 1
#define ETHERNET_PORT_COUNT 2

static void jaguar_ec_read_mac0_1(uint64_t *mac0, uint64_t *mac1)
{
	union {
		uint64_t mac;
		uint8_t raw[6];
	} mac_buffer;

	ec_set_ports(JAGUAR_EC_CMD, JAGUAR_EC_DATA);

	for (int i = 0; i < sizeof(mac_buffer.raw); i++)
		mac_buffer.raw[5 - i] = ec_read(EC_MACID_OFFSET + i);
	*mac0 = mac_buffer.mac;

	for (int i = 0; i < sizeof(mac_buffer.raw); i++)
		mac_buffer.raw[5 - i] = ec_read(EC_MACID_OFFSET + i + 6);
	*mac1 = mac_buffer.mac;
}

static void xgbe_init(FSP_M_CONFIG *mcfg)
{
	if (CONFIG(SOC_AMD_COMMON_BLOCK_SIMNOW_BUILD)) {
		mcfg->xgbe_port0_mac = 0x0000563412000002;
		mcfg->xgbe_port1_mac = 0x0000554433221106;
	} else {
		jaguar_ec_read_mac0_1(&mcfg->xgbe_port0_mac, &mcfg->xgbe_port1_mac);
	}

	if (CONFIG(XGBE_EN)) {
		mcfg->xgbe_port0_config_en = is_dev_enabled(DEV_PTR(xgbe_0));
		mcfg->xgbe_port1_config_en = is_dev_enabled(DEV_PTR(xgbe_1));
		mcfg->XgbeDisable = 0;
	} else {
		mcfg->xgbe_port0_config_en = 0;
		mcfg->xgbe_port1_config_en = 0;
		mcfg->XgbeDisable = 1;
	}

	if (mb_cfg_xgbe_leds()) {
		mcfg->xgbe_led_en = 1;
		mcfg->xgbe_led_link_status0 = mb_cfg_xgbe_p0_link_status_leds();
		mcfg->xgbe_led_link_status1 = mb_cfg_xgbe_p1_link_status_leds();
		mcfg->xgbe_led_link_speed0 = mb_cfg_xgbe_p0_link_speed_leds();
		mcfg->xgbe_led_link_speed1 = mb_cfg_xgbe_p1_link_speed_leds();
		mcfg->xgbe_led_tx_rx_blink_rate0 = mb_cfg_xgbe_p0_led_blink_rate();
		mcfg->xgbe_led_tx_rx_blink_rate1 = mb_cfg_xgbe_p1_led_blink_rate();
	}

	static struct xgbe_port_table xgbe_port[2];
	for (int port_idx = 0; port_idx < ETHERNET_PORT_COUNT; port_idx++) {
		if ((mcfg->xgbe_port0_config_en == true) || (mcfg->xgbe_port1_config_en == true)) {
			xgbe_port[port_idx].XgbePortConfig = XGBE_PORT_ENABLE;
			if (CONFIG(XGBE_BACKPLANE_CONNECTION)) {
				xgbe_port[port_idx].XgbePortConnectedType = XGBE_BACKPLANE_CONNECTION;
				if (CONFIG(XGBE_PORT_SGMII_BACKPLANE)) {
					xgbe_port[port_idx].XgbePortPlatformConfig = XGBE_PORT_SGMII_BACKPLANE;
				} else if (CONFIG(XGBE_10G_1G_BACKPLANE)) {
					xgbe_port[port_idx].XgbePortPlatformConfig = XGBE_10G_1G_BACKPLANE;
				} else if (CONFIG(XGBE_2_5G_BACKPLANE)) {
					xgbe_port[port_idx].XgbePortPlatformConfig = XGBE_2_5G_BACKPLANE;
				}
			} else if (CONFIG(XGBE_SFP_PLUS_CONNECTION)) {
				xgbe_port[port_idx].XgbePortConnectedType = XGBE_SFP_PLUS_CONNECTION;
				xgbe_port[port_idx].XgbePortPlatformConfig = XGBE_SFP_PLUS_CONNECTOR;
			}
			xgbe_port[port_idx].XgbePortMdioResetType	= 0x00;
			xgbe_port[port_idx].XgbePortResetGpioNum	= 0x00;
			xgbe_port[port_idx].XgbePortMdioResetI2cAddress = 0x00;
			xgbe_port[port_idx].XgbePortSfpI2cAddress	= 0x01;
			xgbe_port[port_idx].XgbePortSfpGpioMask		= 0x02;
			xgbe_port[port_idx].XgbePortSfpRsGpio		= 0x00;
			xgbe_port[port_idx].XgbaPortRedriverModel	= 0x00;
			xgbe_port[port_idx].XgbaPortRedriverInterface	= 0x01;
			xgbe_port[port_idx].XgbaPortRedriverAddress	= 0x00;
			xgbe_port[port_idx].XgbaPortRedriverLane	= 0x00;
			xgbe_port[port_idx].XgbePortSfpTwiAddress	= 0x1C;
			xgbe_port[port_idx].XgbaPortPadGpio		= 0x00;
			xgbe_port[port_idx].XgbaPortPadI2C		= 0x00;
			xgbe_port[port_idx].Reserve1			= 0x00;
			xgbe_port[port_idx].XgbePortSfpTwiBus		= 0x0E;
			xgbe_port[port_idx].XgbePortSfpModAbsGpio	= 0x0C;
			xgbe_port[port_idx].XgbePortSfpRxLosGpio	= 0x0D;
			xgbe_port[port_idx].XgbePortSfpTwiBus		= 0x01;
			if (CONFIG(XGBE_PORT_SPEED_10_100_1000M)) {
				xgbe_port[port_idx].XgbePortSupportedSpeed = XGBE_PORT_SPEED_10_100_1000M;
			} else if (CONFIG(XGBE_PORT_SPEED_10G)) {
				xgbe_port[port_idx].XgbePortSupportedSpeed = XGBE_PORT_SPEED_10G;
			} else if (CONFIG(XGBE_PORT_SPEED_2500M)) {
				xgbe_port[port_idx].XgbePortSupportedSpeed = XGBE_PORT_SPEED_2500M;
			} else if (CONFIG(XGBE_PORT_SPEED_1G)) {
				xgbe_port[port_idx].XgbePortSupportedSpeed = XGBE_PORT_SPEED_1G;
			} else if (CONFIG(XGBE_PORT_SPEED_100M)) {
				xgbe_port[port_idx].XgbePortSupportedSpeed = XGBE_PORT_SPEED_100M;
			} else if (CONFIG(XGBE_PORT_SPEED_10M)) {
				xgbe_port[port_idx].XgbePortSupportedSpeed = XGBE_PORT_SPEED_10M;
			}
			if (port_idx == 1) {
				xgbe_port[port_idx].XgbePortSfpTwiBus	  = 0xA;
				xgbe_port[port_idx].XgbePortSfpModAbsGpio = 0x8;
				xgbe_port[port_idx].XgbePortSfpRxLosGpio  = 0x9;
				xgbe_port[port_idx].XgbePortSfpTwiBus	  = 0x2;
			}
		} else {
			/* Disable the Xgbe port */
			xgbe_port[port_idx].XgbePortConfig = XGBE_PORT_DISABLE;
		}
		/* Assign pointer of xgbe_port_table, Will be consumed by FSP */
		if (port_idx == 0) {
			mcfg->xgbe_port0_table_ptr = (uint32_t)(uintptr_t)&xgbe_port[0];
		} else {
			mcfg->xgbe_port1_table_ptr = (uint32_t)(uintptr_t)&xgbe_port[1];
		}
	}
}

static const struct soc_amd_gpio gpio_pcie_reset[] = {
	/* PCIE_RST0_L */
	PAD_NFO(GPIO_26, PCIE_RST0_L, HIGH),
	/* PCIE_RST1_L */
	PAD_NFO(GPIO_27, PCIE_RST1_L, HIGH),
	/* M2_SSD0_RST_L */
	PAD_GPO(GPIO_78, HIGH),
};

void mb_pre_fspm(FSP_M_CONFIG *mcfg)
{
	/* fch_rt_device_enable_map is already set by SoC code. Update as needed. */
	if (mb_cfg_uart1_disabled())
		mcfg->fch_rt_device_enable_map &= ~BIT(FCH_AOAC_DEV_UART1);
	if (mb_cfg_uart2_disabled())
		mcfg->fch_rt_device_enable_map &= ~BIT(FCH_AOAC_DEV_UART2);
	if (mb_cfg_uart3_disabled())
		mcfg->fch_rt_device_enable_map &= ~BIT(FCH_AOAC_DEV_UART3);
	if (mb_cfg_uart4_disabled())
		mcfg->fch_rt_device_enable_map &= ~BIT(FCH_AOAC_DEV_UART4);

	if (mb_cfg_i2c_enabled()) {
		/* Disable I3C */
		mcfg->fch_rt_device_enable_map &= ~BIT(FCH_AOAC_DEV_I3C0);
		mcfg->fch_rt_device_enable_map &= ~BIT(FCH_AOAC_DEV_I3C1);
		mcfg->fch_rt_device_enable_map &= ~BIT(FCH_AOAC_DEV_I3C2);
		mcfg->fch_rt_device_enable_map &= ~BIT(FCH_AOAC_DEV_I3C3);
	} else {
		/* Disable I2C */
		mcfg->fch_rt_device_enable_map &= ~BIT(FCH_AOAC_DEV_I2C0);
		mcfg->fch_rt_device_enable_map &= ~BIT(FCH_AOAC_DEV_I2C1);
		mcfg->fch_rt_device_enable_map &= ~BIT(FCH_AOAC_DEV_I2C2);
		mcfg->fch_rt_device_enable_map &= ~BIT(FCH_AOAC_DEV_I2C3);
	}

	if (get_soc_type() == SOC_KRACKAN2E) {
		xgbe_init(mcfg);
	} else {
		mcfg->XgbeDisable = 1;
		mcfg->xgbe_port0_config_en = 0;
		mcfg->xgbe_port1_config_en = 0;
	}

	/*
	 * Release PCIe devices from reset. There's no global PCIe reset line
	 * driven by hardware when CPU resets. Assume assertion was long enough
	 * as loading romstage and FSP-M takes some time.
	 */
	gpio_configure_pads(gpio_pcie_reset, ARRAY_SIZE(gpio_pcie_reset));
}
