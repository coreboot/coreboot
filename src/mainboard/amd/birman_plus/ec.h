/* SPDX-License-Identifier: GPL-2.0-only */

#ifndef BIRMAN_EC_H
#define BIRMAN_EC_H

#define BIRMAN_EC_CMD	0x666
#define BIRMAN_EC_DATA	0x662

#define EC_BOARD_ID0		0x93
#define EC_BOARD_ID1		0x94

#define EC_GPIO_0_ADDR		0xA0
#define EC0_EVAL_PRSNTn		BIT(2)

#define EC_GPIO_1_ADDR		0xA1
#define   EC1_EVAL_PWREN	BIT(1)

#define EC_GPIO_2_ADDR		0xA2
#define   EC2_EVAL_SLOT_PWREN	BIT(5)
#define   EC2_EVAL_19V_EN	BIT(2)

#define EC_GPIO_3_ADDR		0xA3
#define   EC3_WLAN_RST_AUX	BIT(5)
#define   EC3_WWAN_RST_AUX	BIT(4)
#define   EC3_SD_RST_AUX	BIT(3)
#define   EC3_DT_RST_AUX	BIT(2)
#define   EC3_LOM_RST_AUX	BIT(1)
#define   EC3_EVAL_RST_AUX	BIT(0)

#define EC_GPIO_6_ADDR		0xA6
#define   EC6_TPNL_BUF_EN	BIT(1)
#define   EC6_TPAD_BUF_EN	BIT(0)

#define EC_GPIO_7_ADDR		0xA7
#define   EC7_WWAN_PWR_OFF_N	BIT(7)
#define   EC7_BT_RADIO_DIS	BIT(2)
#define   EC7_WL_RADIO_EN	BIT(0)

#define EC_GPIO_8_ADDR		0xA8
#define   EC8_ADAPTER_OFF	BIT(5)
#define   EC8_EVAL_SMBUS1_N_SW	BIT(3)
#define   EC8_MP2_SEL		BIT(2)

#define EC_GPIO_9_ADDR		0xA9
#define   EC9_CAM0_PWR_EN	BIT(7)
#define   EC9_CAM1_PWR_EN	BIT(6)
#define   EC9_WWAN_RST_N	BIT(5)
#define   EC9_SSD1_PWREN	BIT(2)
#define   EC9_TPM_PWR_EN	BIT(1)
#define   EC9_TPM_S0I3_N	BIT(0)

#define EC_GPIO_A_ADDR		0xAA
#define   ECA_MUX2_S0		BIT(7)
#define   ECA_MUX2_S1		BIT(6)
#define   ECA_MUX1_S0		BIT(5)
#define   ECA_MUX1_S1		BIT(4)
#define   ECA_MUX0_S0		BIT(3)
#define   ECA_MUX0_S1		BIT(2)
#define   ECA_SMBUS1_EN		BIT(1)
#define   ECA_SMBUS0_EN		BIT(0)

#define EC_GPIO_D_ADDR		0xAD
#define   ECD_TPNL_PWR_EN	BIT(7)
#define   ECD_TPNL_EN		BIT(6)
#define   ECD_FPR_PWR_EN	BIT(3)
#define   ECD_FPR_OFF_N		BIT(2)
#define   ECD_FPR_LOCK_N	BIT(1)
#define   ECD_TPAD_DISABLE_N	BIT(0)

#define EC_GPIO_E_ADDR		0xAE
#define   ECE_LOM_PWR_EN	BIT(7)
#define   ECE_SSD0_PWR_EN	BIT(6)
#define   ECE_SD_PWR_EN		BIT(5)
#define   ECE_WLAN_PWR_EN	BIT(4)
#define   ECE_WWAN_PWR_EN	BIT(3)
#define   ECE_CAM_PWR_EN	BIT(2)
#define   ECE_FPR_N_GBE_SEL	BIT(1) //USB5_MUX_FPR#_GBE_SEL
#define   ECE_BT_N_TPNL_SEL	BIT(0) //USB6_MUX_BT#_TPNL_SEL

#define EC_GPIO_F_ADDR		0xAF
#define   ECF_SD_MAIN_PWR_EN	BIT(6)
#define   ECF_SDE_N_WLAN1_SW	BIT(1)
#define   ECF_GBE_N_WWAN1_SW	BIT(0)

#define EC_GPIO_G_ADDR	0xB0
#define   ECG_IR_LED_PWR_EN	BIT(7)
#define   ECG_U0_WLAN_HDR_SEL	BIT(6)
#define   ECG_NFC_BUF_EN	BIT(5)
#define   ECG_WLAN_WWAN_MUX_OFF	BIT(4)

#define EC_MODERN_STANDBY		0xB7
#define  EC_MODERN_STANDBY_SSD0_D3_EN	BIT(4)
#define  EC_MODERN_STANDBY_SSD1_D3_EN	BIT(5)
#define  EC_MODERN_STANDBY_S0ix		BIT(7)

#define EC_VERSION_0				0xB8
#define EC_VERSION_1				0xBA
#define EC_VERSION_2				0xBC

#define EC_STATUS_CONTROL			0xCF
#define EC_UPEP_NOTIFY				0xF1

#ifndef __ACPI__
void birman_ec_init(void);
#endif

#endif /* BIRMAN_EC_H */
