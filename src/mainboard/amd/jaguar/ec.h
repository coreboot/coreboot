/* SPDX-License-Identifier: GPL-2.0-only */

#ifndef JAGUAR_EC_H
#define JAGUAR_EC_H

#ifndef __ACPI__
void jaguar_ec_init(void);
#endif

#define JAGUAR_EC_CMD	0x666
#define JAGUAR_EC_DATA	0x662

#define EC_PAGE_SELECT			0x31
#define EC_MACID_OFFSET			0x50
#define  EC_MACID_LEN			12

#define EC_MODERN_STANDBY		0xB7
#define  EC_MODERN_STANDBY_SSD0_D3_EN	BIT(4)
#define  EC_MODERN_STANDBY_SSD1_D3_EN	BIT(5)
#define  EC_MODERN_STANDBY_S0ix		BIT(7)

#define EC_GPIO_PAGE			0xc2

/* Registers [0h-30h] on page 0xc2 */
#define EC_HOTPLUG_MODE				0xf
#define  EC_HOTPLUG_MODE_SLOT0			BIT(0)
#define  EC_HOTPLUG_MODE_SLOT1			BIT(1)
#define  EC_HOTPLUG_MODE_SLOT2			BIT(2)

#define EC_HOTPLUG_BASIC_PWR_EN			0x10
#define  EC_HP_BASIC_PWR_EN_SLOT0		BIT(0)
#define  EC_HP_BASIC_PWR_EN_SLOT1		BIT(1)
#define  EC_HP_BASIC_PWR_EN_SLOT2		BIT(2)

#define EC_FORCE_PWR				0x11
#define  EC_FORCE_PWR_SLOT0			BIT(0)
#define  EC_FORCE_PWR_SLOT1			BIT(1)
#define  EC_FORCE_PWR_SLOT2			BIT(2)

#define EC_HOTPLUG_BASIC_RESET_N		0x12
#define  EC_HP_BASIC_RESET_N_SLOT0		BIT(0)
#define  EC_HP_BASIC_RESET_N_SLOT1		BIT(1)
#define  EC_HP_BASIC_RESET_N_SLOT2		BIT(2)

#define EC_PCIE_MUX				0x13
#define  EC_PCIE_MUX_NVMEX4			0
#define  EC_PCIE_MUX_SLOT1X4			1
#define  EC_PCIE_MUX_M2_SLOT_2X2X		2
#define  EC_PCIE_MUX_M2_WLAN_2X2X		3
#define  EC_PCIE_MUX_M2_WLAN_SLOT_2X1X1X	4

#define EC_M2_POWER				0x15
#define  EC_M2_POWER_PWR_EN			BIT(0)
#define  EC_M2_POWER_PERST_N			BIT(4)

#define EC_WLAN_POWER				0x20
#define EC_WLAN_POWER_PWR_EN			BIT(0)
#define EC_WLAN_POWER_PERST_N			BIT(1)
#define EC_WLAN_POWER_SDIO_RST_N		BIT(2)

#define EC_XGBE_CTRL				0x22
#define  EC_XGBE_MDIO0_1_XGBE			BIT(0)
#define  EC_XGBE_MDIO2_3_XGBE			BIT(1)
#define  EC_XGBE_LED_ENABLE			BIT(2)
#define  EC_XGBE_SFPP_MUX_ENABLE		BIT(3)

#define EC_EVAL_STS				0xA0
#define  EC_EVAL_STS_PWR_GOOD			BIT(1)
#define  EC_EVAL_STS_CARD_DETECTED		BIT(2)

#define EC_EVAL_CTRL				0xA1
#define  EC_EVAL_CTRL_CARD_ON			BIT(1)

#define EC_SLOT_PWR_CTRL			0xA2
#define  EC_SLOT0_PWR_ENABLE			BIT(5)

#define EC_VERSION_0				0xB8
#define EC_VERSION_1				0xBA
#define EC_VERSION_2				0xBC

#define EC_STATUS_CONTROL			0xCF
#define EC_UPEP_NOTIFY				0xF1

#endif /* JAGUAR_EC_H */
