# NPCD378

This page describes the [Nuvoton] SuperIO chip that can be found on various [HP]
mainboards.

As no datasheet is available most of the functions have been reverse engineered and
might be inaccurate or wrong.

## LDNs

```{eval-rst}
+-------+---------------------------+
| LDN # | Function                  |
+=======+===========================+
| 0     | FDC                       |
+-------+---------------------------+
| 1     | Parallel Port             |
+-------+---------------------------+
| 2     | Com1                      |
+-------+---------------------------+
| 3     | Com2 / IR                 |
+-------+---------------------------+
| 4     | LED and PWR button CTRL   |
+-------+---------------------------+
| 5     | PS/2 AUX                  |
+-------+---------------------------+
| 6     | PS/2 KB                   |
+-------+---------------------------+
| 7     | WDT1                      |
+-------+---------------------------+
| 8     | HWM                       |
+-------+---------------------------+
| 0xf   | GPIO                      |
+-------+---------------------------+
| 0x15  | I2C ?                     |
+-------+---------------------------+
| 0x1e  | SUSPEND CTL ?             |
+-------+---------------------------+
| 0x1c  | GPIO ?                    |
+-------+---------------------------+
```

### LDN0

Follows [Nuvoton]'s default FDC register set. See [NCT6102D] for more details.

### LDN1

Follows [Nuvoton]'s default LPT register set. See [NCT6102D] for more details.

### LDN2

Follows [Nuvoton]'s default COM1 register set. See [NCT6102D] for more details.

### LDN3

Follows [Nuvoton]'s default COM2 register set. See [NCT6102D] for more details.

### LDN4

On most SuperIOs the use of LDN4 is forbidden. That's not the case on NPCD378.

It exposes 16 byte of IO config space to control the front LEDs PWM duty cycle
and power button behaviour on normal / during S3 resume.

### LDN5

A custom PS/2 AUX port.

### LDN6

Follows [Nuvoton]'s default KBC register set. See [NCT6102D] for more details.

### LDN7

Looks like a WDT.

### LDN8

Custom HWM space. It exposes 256 byte of IO config space.
See [HWM](#hwm) for more details.

## HWM

### Register

The registers are accessible via IO space and are located at LDN8's IOBASE.

```{eval-rst}
+---------------+-----------------------+
| IOBASE offset | Register              |
+---------------+-----------------------+
| 0x4           | Host Write CTRL       |
+---------------+-----------------------+
| 0x10 - 0xfe   | HWM Page #            |
+---------------+-----------------------+
| 0xff          | Page index select     |
+---------------+-----------------------+
```

### Host Write CTRL
Bit 0 must be cleared prior to writing any of the HWM register and it must be
set after writing to HWM register to signal the SuperIO that data has changed.
Reading register is possible at any time and doesn't need special locking.

### HWM Page
The SuperIO exposes 16 different pages. Most registers are unknown.

**Page 0**

```{eval-rst}
+---------------+-----------------------+
| IOBASE offset | Register              |
+---------------+-----------------------+
| 0x50          | CPU temperature in °C |
+---------------+-----------------------+
```

**Page 1**

```{eval-rst}
+---------------+-----------------------+
| IOBASE offset | Register              |
+---------------+-----------------------+
| 0x40 - 0x45   | Fan minimum duty cycle|
+---------------+-----------------------+
| 0x98          | PSU fan PWM           |
+---------------+-----------------------+
```

**Page 6**

```{eval-rst}
+---------------+-----------------------+
| IOBASE offset | Register              |
+---------------+-----------------------+
| 0xd4          | Bit 3: HWM init start |
+---------------+-----------------------+
```

### Page index
The LSBs of the page index register select which HWM page is active.
Only 3 bits appear to be decoded: pages 8 - 15 mirror pages 0 - 7.
A write takes effect immediately.

### Initialization
The HWM keeps its settings while the board has standby power, but after power
loss it doesn't monitor any temperatures and its fan control is inactive. The
vendor firmware configures it on every boot:

1. Set bit 3 of register 0x6d4 and wait for the SuperIO to clear it.
2. Write a board specific table of several hundred registers, containing among
   other things the temperature sources and fan curves.
3. Clear the write lock bit, write 0xff to 0x10 and 0x01 to 0x138, write a few
   more board specific registers and set the write lock bit again.

The driver does the same when the mainboard provides the tables through
`mainboard_npcd378_hwm_config()`, so the fans behave like with the vendor
firmware and its default settings. The `psu_fan_lvl` option is not used then.

Without tables only the PSU fan PWM is set from the `psu_fan_lvl` option.

### Obtaining the configuration
The tables are stored in the vendor firmware image, in the DXE module that
writes register 0x6d4. Each table is a list of records consisting of a 16-bit
HWM register (page in bits 10:8, offset in bits 7:0) followed by one value byte
per board model. The vendor firmware selects the column at runtime, for
example from the subsystem ID. Some boards write additional tables depending on
the configuration (e.g. the CPU TDP), which requires reading the vendor code.

To find the right column and to verify the result, dump the HWM registers on
the board itself while it runs the vendor firmware, and again under coreboot.
Read the HWM base address from registers 0x60/0x61 of LDN 8 first (e.g. with
`superiotool -d`). With a base address of 0x800, as root:

```bash
for p in 0 1 2 3 4 5 6 7; do
	isaset -y -f 0x8ff $p >/dev/null 2>&1; isadump -y -f 0x800
done > hwm_dump.txt
isaset -y -f 0x8ff 0 >/dev/null 2>&1
```

For another base address, adjust both the page index register (base + 0xff)
and the dump address. Status registers and live readings (temperatures, fan
speeds) differ between dumps; all other registers should match.

[NCT6102D]: https://www.nuvoton.com/resource-files/NCT6102D_NCT6106D_Datasheet_V1_0.pdf
[Nuvoton]: http://www.nuvoton.com/hq/
[HP]: https://www.hp.com/
