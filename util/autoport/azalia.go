package main

import (
	"fmt"
	"sort"
	"strings"
)

type azalia struct {
}

func (i azalia) Scan(ctx Context, addr PCIDevData) {
	/* FIXME: extend with hda-decoder verbs */

	az := Create(ctx, "hda_verb.c")
	defer az.Close()

	Add_SPDX(az, C, GPL2_only)
	az.WriteString(
		`#include <device/azalia_device.h>

`)

	for _, codec := range ctx.InfoSource.GetAzaliaCodecs() {
		fmt.Fprintf(az, "static const u32 %s_verbs[] = {\t\n",
			codec.Verbs)
		fmt.Fprintf(az, "\tAZALIA_SUBVENDOR(%d, 0x%08x),\n",
			codec.CodecNo, codec.SubsystemID)

		keys := []int{}
		for nid, _ := range codec.PinConfig {
			keys = append(keys, nid)
		}

		sort.Ints(keys)

		for _, nid := range keys {
			fmt.Fprintf(az, "\tAZALIA_PIN_CFG(%d, 0x%02x, 0x%08x),\n",
				codec.CodecNo, nid, codec.PinConfig[nid])
		}
		az.WriteString("};\n\n");
	}

	az.WriteString(`const u32 pc_beep_verbs[] = {};

static struct azalia_codec mainboard_azalia_codecs[] = {
`)

	for _, codec := range ctx.InfoSource.GetAzaliaCodecs() {
		az.WriteString("\t{\n")
		fmt.Fprintf(az, "\t\t.name         = \"%s\",\n",
			    strings.Replace(codec.Name, "_", " ", -1))
		fmt.Fprintf(az, "\t\t.vendor_id    = 0x%08x,\n",
			    codec.VendorID)
		fmt.Fprintf(az, "\t\t.subsystem_id = 0x%08x,\n",
			    codec.SubsystemID)
		fmt.Fprintf(az, "\t\t.address      = %d,\n",
			    codec.CodecNo)
		fmt.Fprintf(az, "\t\t.verbs        = %s_verbs,\n",
			    codec.Verbs)
		fmt.Fprintf(az, "\t\t.verb_count   = ARRAY_SIZE(%s_verbs),\n",
			    codec.Verbs)
		az.WriteString("\t},\n");
	}

	az.WriteString(`};

AZALIA_ARRAY_SIZES;
`)

	PutPCIDev(addr, "")
}

func init() {
	/* I82801GX/I945 */
	RegisterPCI(0x8086, 0x27d8, azalia{})
	/* BD82X6X/sandybridge */
	RegisterPCI(0x8086, 0x1c20, azalia{})
	/* C216/ivybridge */
	RegisterPCI(0x8086, 0x1e20, azalia{})
	/* Lynx Point (8 Series PCH) */
	RegisterPCI(0x8086, 0x8c20, azalia{})
	RegisterPCI(0x8086, 0x9c20, azalia{})
	/* Lynx Point Refresh (9 Series PCH) */
	RegisterPCI(0x8086, 0x8ca0, azalia{})
	/* Panther Lake */
	RegisterPCI(0x8086, 0xe428, azalia{})
	RegisterPCI(0x8086, 0xe328, azalia{})
	/* Wildcat Lake */
	RegisterPCI(0x8086, 0x4d28, azalia{})
	/* Nova Lake */
	RegisterPCI(0x8086, 0xd328, azalia{})
	RegisterPCI(0x8086, 0x6e50, azalia{})
}
