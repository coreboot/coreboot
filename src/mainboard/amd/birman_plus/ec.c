/* SPDX-License-Identifier: GPL-2.0-only */

#include <console/console.h>
#include <ec/acpi/ec.h>
#include <stdint.h>
#include "ec.h"

static void configure_ec_gpio(void)
{
	uint8_t tmp;

	tmp = ec_read(EC_GPIO_1_ADDR);
	if (CONFIG(ENABLE_EVAL_CARD)) {
		tmp |= EC1_EVAL_PWREN;
	} else {
		tmp &= ~EC1_EVAL_PWREN;
	}
	printk(BIOS_SPEW, "Write reg [0x%02x] = 0x%02x\n", EC_GPIO_1_ADDR, tmp);
	ec_write(EC_GPIO_1_ADDR, tmp);

	tmp = ec_read(EC_GPIO_2_ADDR);
	if (CONFIG(ENABLE_EVAL_CARD)) {
		tmp |= EC2_EVAL_SLOT_PWREN;
		if (CONFIG(ENABLE_EVAL_19V)) {
			uint8_t eval_present = !(ec_read(EC_GPIO_0_ADDR) & EC0_EVAL_PRSNTn);
			if (eval_present) {
				tmp |= EC2_EVAL_19V_EN;
			}
		} else {
			tmp &= ~EC2_EVAL_19V_EN;
		}
	} else {
		tmp &= ~EC2_EVAL_SLOT_PWREN;
		tmp &= ~EC2_EVAL_19V_EN;
	}
	printk(BIOS_SPEW, "Write reg [0x%02x] = 0x%02x\n", EC_GPIO_2_ADDR, tmp);
	ec_write(EC_GPIO_2_ADDR, tmp);

	tmp = ec_read(EC_GPIO_3_ADDR);
	tmp |= EC3_WLAN_RST_AUX | EC3_WWAN_RST_AUX | EC3_SD_RST_AUX;
	tmp |= EC3_DT_RST_AUX | EC3_LOM_RST_AUX | EC3_EVAL_RST_AUX;
	printk(BIOS_SPEW, "Write reg [0x%02x] = 0x%02x\n", EC_GPIO_3_ADDR, tmp);
	ec_write(EC_GPIO_3_ADDR, tmp);

	tmp = ec_read(EC_GPIO_6_ADDR);
	tmp |= EC6_TPNL_BUF_EN | EC6_TPAD_BUF_EN;
	printk(BIOS_SPEW, "Write reg [0x%02x] = 0x%02x\n", EC_GPIO_6_ADDR, tmp);
	ec_write(EC_GPIO_6_ADDR, tmp);

	tmp = ec_read(EC_GPIO_7_ADDR);
	tmp |= EC7_WWAN_PWR_OFF_N;
	tmp &= ~(EC7_BT_RADIO_DIS | EC7_BT_RADIO_DIS);
	printk(BIOS_SPEW, "Write reg [0x%02x] = 0x%02x\n", EC_GPIO_7_ADDR, tmp);
	ec_write(EC_GPIO_7_ADDR, tmp);

	tmp = ec_read(EC_GPIO_8_ADDR);
	tmp |= EC8_MP2_SEL;
	printk(BIOS_SPEW, "Write reg [0x%02x] = 0x%02x\n", EC_GPIO_8_ADDR, tmp);
	ec_write(EC_GPIO_8_ADDR, tmp);

	tmp = ec_read(EC_GPIO_9_ADDR);
	tmp |= EC9_CAM0_PWR_EN | EC9_CAM1_PWR_EN | EC9_TPM_PWR_EN;

	if (CONFIG(DISABLE_WWAN_GBE_BIRMANPLUS)) {
		tmp &= ~EC9_WWAN_RST_N;
	} else {
		tmp |= EC9_WWAN_RST_N;
	}

	if (CONFIG(ENABLE_SSD1_BIRMANPLUS)) {
		tmp |= EC9_SSD1_PWREN;
	} else {
		tmp &= ~EC9_SSD1_PWREN;
	}

	printk(BIOS_SPEW, "Write reg [0x%02x] = 0x%02x\n", EC_GPIO_9_ADDR, tmp);
	ec_write(EC_GPIO_9_ADDR, tmp);

	tmp = ec_read(EC_GPIO_A_ADDR);
	tmp = ECA_MUX1_S0 | ECA_SMBUS1_EN | ECA_SMBUS0_EN;
	// Touch Panel under I2C0 bus (default)
	tmp &= ~(ECA_MUX0_S1 | ECA_MUX0_S0);
	// Touch Pad Under I2C1 bus (default)
	tmp |= ECA_MUX1_S0;
	tmp &= ~ECA_MUX1_S1;
	// NFC under I2C0 bus (default)
	tmp &= ~(ECA_MUX2_S0 | ECA_MUX2_S1);
	printk(BIOS_SPEW, "Write reg [0x%02x] = 0x%02x\n", EC_GPIO_A_ADDR, tmp);
	ec_write(EC_GPIO_A_ADDR, tmp);

	tmp = ec_read(EC_GPIO_D_ADDR);
	tmp |= ECD_TPNL_PWR_EN | ECD_TPNL_EN | ECD_TPAD_DISABLE_N;
	printk(BIOS_SPEW, "Write reg [0x%02x] = 0x%02x\n", EC_GPIO_D_ADDR, tmp);
	ec_write(EC_GPIO_D_ADDR, tmp);

	tmp = ec_read(EC_GPIO_E_ADDR);
	tmp |= ECE_SSD0_PWR_EN | ECE_CAM_PWR_EN | ECE_FPR_N_GBE_SEL;
	tmp &= ~ECE_BT_N_TPNL_SEL;

	if (CONFIG(ENABLE_SDCARD_BIRMANPLUS)) {
		tmp |= ECE_SD_PWR_EN;
	} else {
		tmp &= ~ECE_SD_PWR_EN;
	}

	if (CONFIG(ENABLE_GBE_BIRMANPLUS)) {
		tmp |= ECE_LOM_PWR_EN;
	} else {
		tmp &= ~ECE_LOM_PWR_EN;
	}

	if (CONFIG(DISABLE_WWAN_GBE_BIRMANPLUS)) {	// no WWAN, turn off WWAN power
		tmp &= ~ECE_WWAN_PWR_EN;
	} else {
		tmp |= ECE_WWAN_PWR_EN;
	}

	if (CONFIG(DISABLE_WLAN_SD_BIRMANPLUS)) {	// no WLAN, turn off WLAN power
		tmp &= ~ECE_WLAN_PWR_EN;
	} else {
		tmp |= ECE_WLAN_PWR_EN;
	}

	printk(BIOS_SPEW, "Write reg [0x%02x] = 0x%02x\n", EC_GPIO_E_ADDR, tmp);
	ec_write(EC_GPIO_E_ADDR, tmp);

	tmp = ec_read(EC_GPIO_F_ADDR);

	if (CONFIG(ENABLE_SDCARD_BIRMANPLUS)) {
		tmp |= ECF_SD_MAIN_PWR_EN;
	} else {
		tmp &= ~ECF_SD_MAIN_PWR_EN;
	}

	/* Configure dual port PCIe mux for PCIe port 13 and 14 */
	if (CONFIG(ENABLE_WLAN02_BIRMANPLUS)) {
		tmp &= ~ECF_SDE_N_WLAN1_SW; // Enable x2 WLAN, SD disable
	} else {
		tmp |= ECF_SDE_N_WLAN1_SW; // Default WLAN x1, SD x1
	}

	if (CONFIG(ENABLE_WWAN02_BIRMANPLUS)) {
		tmp &= ~ECF_GBE_N_WWAN1_SW; // Enable x2 WWAN, GBE disable
	} else {
		tmp |= ECF_GBE_N_WWAN1_SW; // Default WWAN x1, GBE x1
	}

	printk(BIOS_SPEW, "Write reg [0x%02x] = 0x%02x\n", EC_GPIO_F_ADDR, tmp);
	ec_write(EC_GPIO_F_ADDR, tmp);

	tmp = ec_read(EC_GPIO_G_ADDR);
	tmp &= ~ECG_WLAN_WWAN_MUX_OFF; // Keep low to avoid GPP13, GPP14 not work.
	tmp |= ECG_IR_LED_PWR_EN | ECG_U0_WLAN_HDR_SEL | ECG_NFC_BUF_EN;
	printk(BIOS_SPEW, "Write reg [0x%02x] = 0x%02x\n", EC_GPIO_G_ADDR, tmp);
	ec_write(EC_GPIO_G_ADDR, tmp);
}

void birman_ec_init(void)
{
	ec_set_ports(BIRMAN_EC_CMD, BIRMAN_EC_DATA);
	configure_ec_gpio();
}
