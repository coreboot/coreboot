# AMD Titanite

Titanite is an AMD SP5 reference board for two AMD EPYC 9005 series
processors. The port uses openSIL for silicon initialization.

| Component   | Configuration                           |
| ----------- | --------------------------------------- |
| CPU sockets | 2 SP5                                   |
| Memory      | 12 DDR5 channels/socket; 28 RDIMM slots |
| Management  | ASPEED AST2600 BMC and IPMI KCS         |
| Console     | UART1, 0xfedca000, 115200 baud          |
| Host flash  | 32 MiB SPI; lower 16 MiB boot map       |
| PCIe        | M.2, network, BMC, risers and OCP       |

The M.2 connections are on the second CPU socket (socket 1), which must
be populated.

The devicetree describes PCIe lane assignments and slot numbering.
Enabled CPUs, memory and PCI root resources come from hardware
discovery.

## Building

Select AMD / Titanite. The default configuration has no payload and does
not enable optional firmware. It produces a **non-bootable image** with
an explicit build notice.

To build a bootable image, read the [AMD firmware licence][amd-license],
enable `USE_BLOBS` and `USE_AMD_BLOBS`, and configure a suitable
payload. The PSP inputs are in `src/soc/amd/turin_poc/fw.cfg`.
`PSP_UNLOCK_SECURE_DEBUG` is off by default; enable it only when debug
unlock is needed during development.

[amd-license]: ../../../soc/amd/amdblobs_license.md

## Binary configuration data

The five AMD PSP Customization Blocks (APCBs) use format version 3. They
were generated from the DDR5 memory settings and Titanite board
configuration, with support for selecting different board versions. The
input configuration and generator are not distributed here, so these
files cannot be regenerated from this repository.

Before generation, the platform override sets
`APCB_TOKEN_UID_DF_PCI_MMIO_BASE_VALUE` to `0xb0000000`,
`APCB_TOKEN_UID_DF_PCI_MMIO_HI_BASE_VALUE` to zero, and
`APCB_TOKEN_UID_FCH_ROM3_BASE_HIGH_VALUE` to zero. The first two make
the fabric ECAM decode match `ECAM_MMCONF_BASE_ADDRESS`; changing just
one side prevents PCI configuration-space access. Titanite also enables
SATA controllers 4 and 5 and disables controllers 0–3 and 6–7 in the
APCB. The remaining memory, lane and board-selection data comes from the
board records. Generated headers and additive checksums are retained
with each binary.

| File           | APCB output       | Directory instance (hex) |
| -------------- | ----------------- | ------------------------ |
| data.apcb      | Updatable         | 00                       |
| data1.apcb     | Event log         | 01                       |
| data_rec.apcb  | Default recovery  | 10                       |
| data_rec1.apcb | Copy of updatable | 18                       |
| data_rec2.apcb | Copy of event log | 19                       |

`turin/EarlyVga.bin` in `amd_blobs` is an unmodified copy of
`EarlyVgaProg.bin` from the public [AMD TurinBoard platform][early-vga].
Its generation source is not included here. The linked revision
identifies the exact binary.

[early-vga]: https://github.com/openSIL/amd-edk2-platforms/blob/22fd00b811a39116f46e7fd41c9922b3ebaf2f98/Platform/AMD/TurinBoard/Binaries/EarlyVgaProg.bin

## Console and limits

The Linux early console is `earlycon=uart8250,mmio32,0xfedca000`. The
installed kernel's tty number depends on its configuration and
enumeration. Configure the payload's console policy if it replaces the
installed kernel arguments.

The System Resource Affinity Table (SRAT) and System Locality
Information Table (SLIT) describe CPU and memory affinity using the
topology and NPS policy reported by openSIL. PCI-root proximity domains
are not described with `_PXM`. HMAT is not generated; no measured memory
bandwidth or latency attributes are supplied.

SDXI devices are not described. Detailed SMBIOS records for
individual DIMMs are not generated. USB3 links are limited to Gen1. Live
hotplug, CXL, other DIMM configurations and complete RAS coverage
require further validation.

Use the supported BMC update procedure or an external programmer with a
known-good backup of the host flash. `coreboot.rom` is a raw 32 MiB host
image; BMC archive formats depend on the BMC firmware.

## Validation

The firmware was tested with LinuxBoot and RHEL 9.6 on two EPYC 9275F
processors, 48 cores, 96 threads and twenty-four 64 GiB RDIMMs. All 96
logical CPUs were online. The image was installed through the BMC update
interface. Post-boot physical readback matched the firmware outside the
writable memory-training cache, RW_MRC_CACHE. Two complete 32 MiB
reads agreed; the cache entries passed framing and bounds checks.

With NPS1, RHEL reports two NUMA nodes, each containing the 24 cores and
48 threads of one socket. Usable memory is 755.901 GiB on node 0 and
755.880 GiB on node 1, totaling 1511.781 GiB. SLIT distances are 10
within a node and 28 between sockets. SRAT describes all 96 enabled
CPUs and covers every Linux System RAM range. NPS0, NPS2 and NPS4 have
host-test coverage but have not been boot-tested on this configuration.

PCI root resources and usable-memory ranges passed consistency checks.
CBMEM recorded successful DF_LOCK, SMM_LOCK and POST-completion
notifications with PSP debug unlock disabled and the upstream mailbox
writer. The redundant PCI-root `_SEG` declaration is removed; the
tested image booted without the earlier ACPICA duplicate-name errors.

These checks apply to the configuration above. Warm and cold reboot
tests have not been run with this version.

## Backplanes

The board EEPROM selects 4G or 2P2G PCIe lane assignments. On 4G boards,
the revision and GPIO6 strap select standard or full-NVMe connections.
Unknown identities leave the optional Host Facing Connectors (HFCs)
disabled. Universal Backplane Management (UBM) discovers drive
connectors before MPIO (Microprocessor for I/O) initialization. An empty
connector does not create a fixed PCIe endpoint. This does not implement
live hotplug.
