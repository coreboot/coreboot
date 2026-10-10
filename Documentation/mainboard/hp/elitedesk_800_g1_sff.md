# HP EliteDesk 800 G1 SFF

This page describes how to run coreboot on the [HP EliteDesk 800 G1 SFF]
desktop from [HP]. It is a variant of `hp/haswell_desktops`, which also
supports the ProDesk 600 G1 SFF.

## Status

Tested with Debian 13 (Linux 6.12):

- Booting with SeaBIOS
- USB 2.0 and 3.0, SATA (AHCI), Gigabit Ethernet, PCIe add-in cards
- Native graphics initialization (libgfxinit), DisplayPort
- HD audio (Realtek ALC221, HDMI/DP audio)
- TPM 1.2
- Fan control: the SuperIO controls the CPU, system and PSU fans based on
  the CPU temperature, like with the vendor firmware

Untested:

- VGA
- S3 suspend/resume

## Fan control

coreboot loads the same hardware monitor configuration into the SuperIO as
the vendor firmware, see [NPCD378](../../superio/nuvoton/npcd378.md). The
fans behave like with the vendor firmware and its default settings.

## Required proprietary blobs

- Intel Flash Descriptor, Intel ME and GbE regions: extract them from a dump
  of the vendor firmware with `ifdtool -x`.
- `mrc.bin`, unless native RAM initialization is used.

## Flashing coreboot

```{eval-rst}
+---------------------+--------------------------------+
| Type                | Value                          |
+=====================+================================+
| Socketed flash      | no                             |
+---------------------+--------------------------------+
| Model               | W25Q128.V or MX25L12873F       |
+---------------------+--------------------------------+
| Size                | 16 MiB                         |
+---------------------+--------------------------------+
| Package             | SOIC-8                         |
+---------------------+--------------------------------+
| In circuit flashing | yes                            |
+---------------------+--------------------------------+
| Internal flashing   | yes, see below                 |
+---------------------+--------------------------------+
```

### Internal flashing from the vendor firmware

The vendor firmware write protects the BIOS region, but with the FDO jumper
closed the flash descriptor and the ME region are writable. This allows to
move the BIOS region into the space of the ME region and to flash a
temporary coreboot image there, like on the
[Compaq 8200 Elite SFF](compaq_8200_sff.md):

1. Close the FDO jumper and boot the vendor firmware.
2. Shrink the ME region with `me_cleaner.py -t -r` so it fits into
   0x20000 bytes.
3. Change the region layout of the descriptor with `ifdtool -n`:

   ```
   00000000:00000fff fd
   00023000:001fffff bios
   00003000:00022fff me
   00001000:00002fff gbe
   00200000:00ffffff pd
   ```

4. Build a temporary coreboot image with a ROM chip size of 2 MiB using
   this descriptor and ME, and pad it with zeros to 16 MiB.
5. Flash the descriptor, ME and BIOS regions of the new layout:

   ```bash
   flashrom -p internal -l layout.txt -i fd -i me -i bios -w temp.rom
   ```

6. Power cycle the board, so the new descriptor is used, and boot the
   temporary image.
7. Flash the final 16 MiB coreboot image with the original layout and ME:

   ```bash
   flashrom -p internal -w coreboot.rom
   ```

8. Power off, open the FDO jumper and boot coreboot.

The numbers have to be exact, otherwise the board has to be recovered with
an external programmer. Once coreboot runs, the BIOS region can be updated
internally:

```bash
flashrom -p internal --ifd -i bios -w coreboot.rom
```

While the FDO jumper is closed, the ME doesn't start and Linux can't use
its interface.

## Technology

```{eval-rst}
+------------------+--------------------------------------------------+
| Northbridge      | :doc:`../../northbridge/intel/haswell/index`     |
+------------------+--------------------------------------------------+
| Southbridge      | Intel Lynx Point (Q87)                           |
+------------------+--------------------------------------------------+
| CPU              | Intel Haswell (LGA1150)                          |
+------------------+--------------------------------------------------+
| SuperIO          | :doc:`../../superio/nuvoton/npcd378` (NPCD379)   |
+------------------+--------------------------------------------------+
| EC               | None                                             |
+------------------+--------------------------------------------------+
| Coprocessor      | Intel ME                                         |
+------------------+--------------------------------------------------+
```

[HP EliteDesk 800 G1 SFF]: https://support.hp.com/us-en/product/product-specs/hp-elitedesk-800-g1-small-form-factor-pc/model/5387477
[HP]: https://www.hp.com/
