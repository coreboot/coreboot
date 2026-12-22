coreboot 26.12
========================================================================

The coreboot project is pleased to announce the release of coreboot
26.12, our fourth and final release of 2026. More than a thousand
commits from over 100 authors, including more than 25 first-time
contributors, landed in the three months since 26.09. That brings the
total for the year to more than four thousand commits from over 200
people.

This cycle added two new SoCs, the Ampere Altra server processor and an
unannounced Qualcomm SoC (codenamed "Dougie" in ChromeOS/coreboot), and
extended AMD Turin to multi-socket systems. The native Haswell memory
init gained Late Command Training and initial Broadwell support, and
older Dell and Lenovo laptops continued to gain features. Hardening of
the code that parses external data carried on throughout.

Thank you to everyone who contributed over the past year, whether by
writing code, reviewing, testing, or reporting bugs. We are looking
forward to what 2027 brings.

The next coreboot release, 27.03, is scheduled for the middle of March
2027.


Significant or interesting changes
----------------------------------

### Documentation: Rules for AI-generated contributions

The project refined its policy for Artificial Intelligence (AI)-assisted
contributions. Trailers and other lines that credit or name an AI tool,
agent, model or vendor are not allowed in commit messages, and a new
lint check flags such lines. An earlier requirement to mark AI-written
commits with an `AI-generated` tag was dropped after further discussion,
leaving the Signed-off-by author responsible for the commit. Developers
may now also direct an AI agent to close individual Gerrit review
comments with plain "Done" or "Ack" after confirming each one, while all
other replies to human reviewers remain human-only. We plan on
continuing the discussion about AI usage in coreboot.

Commits: ab9d9c5cdf, 4547e5addf, 515c6d3638, 95c1a351bd.

### soc/ampere/altra: Ampere Altra server support

coreboot gained support for the Ampere Altra (AC01) and Altra Max (AC02)
arm64 server processors. On these platforms, Ampere's Trusted Firmware-A
(TF-A) trains the DRAM and enters the coreboot bootblock at Exception
Level 2 (EL2), so there is no romstage and the bootblock loads ramstage
directly. Since the SPI flash is not memory-mapped for the non-secure
world, the boot device reads it through the Standalone Management Mode
(MM) SPI-NOR service in TF-A. Follow-up patches set up the MMU in the
bootblock, report DRAM from the TF-A HOB, disable the watchdog armed by
TF-A, and add the SMpro/PMpro mailbox and NVPARAM interfaces. A bootable
image requires Ampere's TF-A, board settings and a trusted signing key
for Boot Loader Stage 3-3 (BL33). The build can finish without these
inputs, but warns that the image will not boot. A new util/ampere tool
generates the board settings binary.

The Ampere firmware TPM, which runs in TF-A and is reached through a
Command Response Buffer (CRB) plus a Secure Monitor Call (SMC), is
supported by a new driver that also writes the matching TPM2 ACPI start
method. Generic code picked up features that server-class arm64
platforms need, including Platform Communication Channel Table (PCCT)
support, platform-provided Memory Mapped Configuration (MCFG) entries,
Serial Port Console Redirection (SPCR) serial addresses above 4 GiB, and
arm64 SMBIOS processor and cache overrides. The first board using the
SoC is the ADLINK Alva.

Commits: bd256f3cce, 7b2288ef42, 7dc5610e1f, a7c28c92b7, d5e66e01f0,
66fe0ef1d9, 8434a55840, 873bc09a70, d7a78ac6d3, 79b9f3141f, 9e5b582f3b,
1b28500ce4, 53177b9ca7, 60d5372701, bcc534b063.

### soc/qualcomm/dougie: A new Qualcomm SoC and Google Dougie baseboard

Initial support for the Qualcomm Dougie SoC ("Dougie" is a
ChromeOS/coreboot codename for an unannounced Qualcomm SoC, not an
official Qualcomm product name) landed this cycle. The SoC bring-up
covers the clock driver, GPIO, UART console, QSPI, Qualcomm Universal
Peripheral v3 (QUPv3) serial engines, SPMI, QcLib DDR init, USB, PCIe,
eMMC, and eDP display. TF-A Boot Loader Stage 3-1 (BL31) is enabled, and
coreboot loads the AOP, CPU Control Processor (CPUCP), Shared Resource
Manager (SHRM), and Generic Software Interface (GSI) firmware.

The Google Dougie mainboard was added alongside it, with ChromeOS
support, GSC TPM support, and the Bandit and Compute Reference Device
(CRD) variants. The board gained audio GPIO configuration, turns PMIC
warm resets into cold resets to avoid a hang in DDR init, and sets the
UFS supply voltage on UFS SKUs. To reduce boot time, BL31 is now
preloaded and the QSPI bus frequency is configurable, with Bandit
running its boot flash at 100 MHz.

Commits: 8128ddc96a, bbe7aa3784, 1ef45792ce, 478f14b68b, bad4fc1e73,
c6bfdbd9e1, 2140020080, 264e465bc5, adf10bf2ce, 5b3359b175, 9b6b8ed9ac,
1c147d9501, 20b9c0430b, eb8f0a2088, c5db246134, e8c3f73e1d, fec65e6595,
578a30d7dd, 8beb3632f2, 1a4981a1fc, cd5e817e5a, c412332fba, 118467150f,
f0d62f2db6, c29f327322, 3db162f7ba, d71fb42b0d, 634c559fdf.

### Haswell NRI: Broadwell support and new memory-init steps

The native Haswell memory init (NRI) can now boot Broadwell CPUs, with
matching DDR Input/Output (DDRIO) save/restore handling and Broadwell
northbridge IDs. Late Command Training margins and centers the command,
control and clock timings on the Command/Address (CA) bus. Alias Check
and ECC Scrub run after training. Other fixes cover logical-to-physical
rank mapping, On-Die Termination (ODT) static leg handling, and the
rx_clk_stg_num calculation.

This went along with new Haswell boards, including the ASRock Z97
Extreme4, ASUS H81M-C, MSI Z87-G43, Dell Precision M4800, Intel's
4th-generation Next Unit of Computing (NUC, Wilson Canyon), and the HP
EliteDesk 800 G1 SFF and Z230 Tower Workstation. The HP Haswell desktops
and ASRock Z97E-ITX/ac also gained CFR setup menus. The ASUS Maximus VII
boards were converted into a variant scheme and gained a CFR menu.

Commits: c744dc2f9b, 690774dc42, 5569acc80e, 37a2611d55, e412bacb51,
2c2a0c74a6, 320fb0e43f, f3fe44929a, f83e858865, bd51d1ee69, b2035e17ff,
6cdd672874, 74aa09b1c2, dc405fcf7f, b383434789, fd1630d5d4, 4c73cb7a25,
5d4a3dc16e, 27e1cb0dd1.

### soc/amd/turin_poc: Multi-socket support and new Turin boards

AMD Turin moved beyond single-socket assumptions this cycle. PCI root
resources are now discovered per socket from openSIL instead of a fixed
single-socket table, resource capacity is configured for all sockets,
and Multi-Protocol Input/Output (MPIO) port lists are built per socket.
The IVRS table can now associate multiple PCI domains with one IOMMU,
and IOMMU peer roots are described from the discovered fabric. These
changes required an update of the Turin openSIL submodule. Turin images
also gained a PSP firmware configuration that uses the amd_blobs
firmware layout, with Turin binaries now present in amd_blobs.

Three new Turin boards joined the tree: the ASRock Rack TURIND8UD and
AMD's Purico (single-socket) and Titanite (two-socket) reference boards.

Further Turin work adds second-socket chipset devices and socket-aware
GPIO configuration, publishes discovered PCI roots independently of
Non-Uniform Memory Access (NUMA), exposes the reconciled CPU topology
for CPUs that completed startup, and publishes System Resource Affinity
Table (SRAT) and System Locality Distance Information Table (SLIT) NUMA
tables from the discovered fabric topology. Universal Backplane
Management and Open Compute Project (OCP) connector topology can now be
passed to openSIL for discovery, which Titanite uses to describe its
backplanes. The shared openSIL memory map code keeps usable memory
between separate reserved holes, and invalid Turin reserved-hole maps
are rejected.

A new allocation-free PSP firmware parser was added to the AMD
vendorcode. It validates and walks EFS, PSP, BIOS, COMBO and ISH
directories at runtime, and util/amdfwread now uses it as well.

Commits: adc6f675f2, f426d32310, d48a747b17, a014ec8086, 3a07315eea,
f13a6c7a61, e5296a3c2c, c435a0db14, 7e64745633, 42b73220ad, ae165c8415,
a53f799810, 76a0419255, 558950509d, 21574c1a78, c723b0425c, 636b0c8a20,
0dc5101238, fc9f3b2b60, 0cfe169ab5, 6903444cbe, aea59b662d, 9327cdcd04,
06c359161d, 9891407e31.

### treewide: Continued input validation and hardening

The audit of code that parses externally supplied data continued.
ifdtool received about fifteen fixes, including a hang and buffer
overflow in --newlayout, region bounds checks in --extract and --inject,
bounds-checked CSE Flash Partition Table (FPT) parsing, and failing on a
missing descriptor or an oversized image. Option storage got the same
treatment. CMOS lookups now match the full option name and check widths
and bounds, CBFS-backed options reject values that would be truncated,
and a new get_uint_option_checked() accessor lets consumers enforce
valid ranges. Star Labs boards now validate stored option values before
programming hardware.

A new PCI Option ROM size helper validates the PCI Data Structure (PCIR)
offset and uses PCIR image lengths to account for large or chained
images. The loader uses the helper starting at the selected x86 image.
ACPI `_ROM` and the VBIOS Fetch Table (VFCT) use it to size the ROM they
publish. Intel integrated graphics now exposes its option ROM through
_ROM when VGA_BIOS is enabled.

On the SMM side, OPAL checks the full NVMe doorbell range for SMRAM
overlap and snapshots the S3 secret request. Wildcat Point checks the
xHCI BAR against SMRAM, Google System Management Interrupt (GSMI)
validates its input parameter pointers against SMRAM, AMD PSP SMI
handlers check buffer bounds before checksumming or copying flash
payloads, and the ChromeEC SMM handler bounds its pending-event loops.
AMD ROM Armor checks that each command's full parameter structure lies
outside SMRAM. Thirteen Intel SoCs now halt boot if mp_init_with_smm()
fails.

ChromeEC's LPC v3 command path now rejects nonzero result codes from the
response header and reports the actual response length. ChromeEC command
callers also treat positive return values as errors. EFI capsule support
now revokes full-flash access on S3 resume. Updating an EFI variable
option now preserves its access attributes and rejects authenticated
variables. Apollo Lake measured boot no longer overwrites part of the
Integrated Firmware Image (IFWI) hashes while printing them and now
passes a vboot hash type to tpm_extend_pcr(). On the TPM and event-log
side, pre-RAM TPM log capacity is capped to what fits the TPM_LOG
region, TPM_CAP_PCRS is parsed field by field, failed or truncated TPM
responses no longer return stale buffers as success, and
elog_add_event_raw() rejects ELOG_TYPE_EOL.

Intel GPIO pad locking was reworked so that the SMM path honours the
lock method the SoC selects and pads can still be locked outside of SMM,
and Elkhart Lake's GPIO pad groups were fixed to match hardware. Meteor
Lake, Panther Lake and Nova Lake now lock the GPIO Security Attributes
of Initiator (SAI) policy registers after configuration. Alder Lake,
Meteor Lake, Panther Lake, Nova Lake, Tiger Lake, Jasper Lake and
Elkhart Lake no longer ask FSP-S to unlock the GPIO pads. Alder Lake
already skipped that request when coreboot, rather than FSP, locks the
chipset. Ten Intel client SoCs now validate IGD DMA Remapping (DMAR)
Reserved Memory Region Reporting (RMRR) bounds before emitting the RMRR,
and Intel TCSS gates EC-supplied USB-C UFP and Debug-Accessory flags
on vboot_can_enable_udc(). A new opt-in policy lets platforms make
failed security checks such as GPIO locking fatal. In libpayload, x86
and arm64 now place a guard page between the stack and the heap. On the
build side, -Wformat-nonliteral is now enabled, with fixes for the
format string issues that this and a new printf format attribute
uncovered.

Commits: 3e42475aa0, eb4d5eaa53, 776f7988e1, b0ee50b1dd, 91358b53dd,
7ef75d117e, 1d46db3644, 2c954e1f27, d0da99f85b, 776bd5a588, 62183511ae,
ebe7d19c74, ed10e58a25, 8d81a24b78, 79f18a1605, ed02ad3d26, 2340e1af3c,
5e27cd9031, 68c85994dd, 9787b2978d, a0a65a88f0, 6c1043c107, 623e66582f,
a7293c353d, 1edeb7948c, a5867c8afa, d9c4965fd5, f16dab55a2, 8f4b9b7430,
8b2b39335a, 350d11d484, c5a8d29770, d59183dafd, 2519e39cfb, 763d7d1af6,
07fd179f90, f7f284cf33, 8368dc3dce, 66bbf03e92, 8b80257694, 5a68ed62d0,
2691b1a950, c89a951ed7, 1d75ee2cab, d96c16dfab, e1100f3711, f29839ac70,
f00ce1b883, 8188b90de7.

### ec/google/chromeec: ACPI cleanup and better Windows support

Windows routes interrupts of devices below the LPC bridge through an ISA
translator, which broke the EC sync interrupt on some boards. The CREC
device has therefore moved to `\_SB`, and the ChromeOS-only restriction
on the sync interrupt was reverted. The battery devices now share a
template, BAT1 has a unique _UID, and _BIF data is derived from _BIX.
The EC also reports the lid state to the Intel graphics driver, using
new GMA ACPI methods that keep the OpRegion lid state current. coreboot
also waits for the EC to publish its switch state before checking the
lid, so that a sysjump to EC RW is not mistaken for a closed lid. The
Google Brya baseboard now routes the EC interrupt for ACPI wake so
opening the lid can resume the system from S3.

New CFR options cover the battery charge limit and USB-C DisplayPort
detection. The Wilco EC gained a CFR battery charge mode control.

Commits: 1709b2f385, 17c42ddb1c, bcfbda5f63, 3eaf0033fd, 3b9ea7bcc9,
a5e813a397, 2715729322, ea3900a865, cdffd01ff8, 89b16599de, 7f9ea5dd6c,
66e704b166, a39353bdf8.

### ec/dell/mec5035: ACPI support for Dell Latitudes

The Dell MEC5035 EC now has ACPI support, derived from LPC bus traces
and tested on GM45, Sandy Bridge, Ivy Bridge and Haswell machines. The
EC exposes battery, AC adapter, lid and sleep button devices, and has an
S3 handler. The support is integrated into the GM45 and Sandy Bridge/Ivy
Bridge Latitude boards.

Commits: 3de67da521, f0a20871d9, 5a9de816ff, 49f5bb2b4c, 3547ea7036,
bfbb3de3af, f40f0aee25, d59f2f8e5f.

### Graphics: Early firmware update screens and VBT updates

coreboot can now render indexed BMP images into VGA Mode 12h buffers.
Panther Lake and Nova Lake use this to show a bitmap firmware-update
screen from romstage during memory training, with ChromeOS Kconfig
options to package the image and per-board alignment settings.

Intel GMA now drops outputs that pass probing but fail to come up, for
example when a USB-C dock has no monitor attached, and resizes the
framebuffer if needed. It also handles non-contiguous enabled pipes.
Several older Chromebooks gained in-tree VBTs, including Link, Parrot,
Stout, Butterfly and Samsung Lumpy. The Rambi and Glados variant VBTs
were migrated to newer BIOS Data Block (BDB) versions so that the Intel
GOP drivers handle them correctly.

Commits: ae569e02bd, c6b5642b1e, dafee8fb82, bff36d0dca, bd5c21398e,
cc22b8fc21, e2006263bd, 406cf20c5e, 88c2f04811, 88fec9c50a, bdc89560dc,
b2963beceb, 7b69d05d68, 5d846a1d08.

### util/cbfstool: Extended CBFS reworked

The extended CBFS support introduced in 26.09 changed direction. The
Flashmap Descriptor (FMD) EXT flag and the fmaptool enumeration of
extended regions were reverted. cbfstool now redirects operations on
regions with an `ECBFS_` prefix to external flat files next to the
image, creating them on demand and truncating them to the space actually
used. It also stores a metadata cache for each extended region in the
parent CBFS, which libpayload uses to find files on secondary boot media
when LP_ECBFS is enabled.

Commits: 5754ff7a0b, 62fd61c1ca, be55dc54be, 79d3e9bde0, 1db9484cda.


Additional coreboot changes
---------------------------

* cpu/x86, soc/intel: Add X86_SMM_DISABLE_BEFORE_OS to disable and lock
  SMM before OS handoff (and on S3 resume) while omitting ACPI SMI
  commands from the FADT. Supported on Alder Lake, Meteor Lake, Panther
  Lake and Nova Lake, and enabled on Google Fatcat and Ocelot
  (8971a35cb5, 6eab49414a, d711c191fb, 55938d7108, 6de2784745,
  cc5de75663, 4bc4adf44c).
* soc/intel/alderlake: Add support for Bartlett Lake and allow
  configuring the SoC for real-time workloads (f888a79d50, 0a8299a496,
  8edeb3d529).
* soc/intel/pantherlake: Add a SoC CFR options header, disable S0ix when
  the ME is disabled, and add four graphics device IDs (a3b997618d,
  3324d57222, bf8259ec25).
* soc/intel/common: Add Rocket Lake CPU, GPU and System Agent (SA) IDs
  (7e9256bf24).
* resource: Add preset and subtractive-decode resource constructors, and
  convert the Intel and AMD southbridges to the i/o-range constructors
  (be39516c56, 6c2e6b2a28, 92f1dcf165, 3a29b678bf, 0934b1617c).
* console: Add CONSOLE_SERIAL_ONLY_PAYLOAD to initialize the UART for
  the payload without using it as a boot console. With verified boot
  enabled, this handoff only occurs in recovery or developer mode. The
  coreboot table now supports 64-bit serial base addresses (a61fc88db6,
  71782610b1).
* lib/hexdump: Add hexdump_loglevel(), and use it to optionally dump
  unknown FSP HOBs (8b09ac369f, 80ab2437ed).
* arch/riscv: Implement spinlocks so that console output from multiple
  harts is no longer interleaved (f0474e589a).
* mb/emulation/qemu-aarch64: Support multiple cores with Symmetric
  Multiprocessing (SMP) handover, and move coreboot into Secure RAM
  (SECRAM) (4a6f5d3d14, 5b1ae7fe8b, fe60c009ac).
* soc/amd: Use the P0 rate for the TSC, fixing timestamps and udelay()
  on parts that boot with a lower P-state limit (350664cad3).
* cpu/x86: Keep the sub-microsecond remainder in the LAPIC and TSC
  monotonic timers (267c161ae3, 578a64a195).
* sb/intel/common: Validate the IFD against the FMAP by default when a
  descriptor binary is provided (a7d38d17c1).
* nb/intel/gm965: Select the IGD or a discrete GPU at boot and program
  the PEG port like the vendor BIOS, together with new Lenovo ThinkPad
  T61 and R61 variants (ca8ec86653, 7b0ed768c7, c5fa266b1b, 54d8aa82a1).
* superio/nuvoton/nct5525d: Add a new Super I/O driver, now used by the
  Sapphire Rave2 (2ddc801d22, b0ab9ff678).
* superio/nuvoton: Add an ACPI device for the consumer infrared (IR)
  receiver (04b9be98f5).
* superio/nuvoton/npcd378: Let boards supply vendor hardware-monitor
  tables to restore automatic fan control (a4d7957f17).
* lib/spd_cache: Check the RW_SPD_CACHE region at build time and check
  the region size before erasing it (80b63dce82, ef8bad3426).
* soc/intel/common/block/cse: Don't reset while the CSE updates the ME
  state (296bb664a0).
* security/tpm, drivers/amd/ftpm: Start the pre-RAM TPM log on first use
  so bootblock vboot PCR extends are recorded, and restore
  CRB_REG_RESP_SIZE after each AMD fTPM command so ACPI _CRS reports the
  full buffer size (ef7652a55c, 4d5b8963aa).
* soc/mediatek/common/dp: Fix v2 link training fallback, apply
  sink-requested swing on v1 training retries, set the Middle of
  Transaction (MOT) flag for EDID reads, and add Auxiliary (AUX) channel
  reset retries on eDP panel power-on failures (12019258ec, 252ed1cb11,
  ffc63addaa, a51c60f9b1).
* soc/mediatek: Rescan all Embedded 32 kHz Oscillator (EOSC32) trim
  codes when RTC calibration fails (7bc5ccea72).
* soc/mediatek/mt8196: Add a DISP_PWM driver and align USB2 eXtended
  SuperSpeed PHY (XS-PHY) tuning with Linux (0e057fdc17, 42bf1935ff).
* soc/qualcomm/common, soc/qualcomm/calypso: Reserve subsystem memory
  regions, map AOP, Trust Management Engine (TME) and System Memory
  Management Unit (SMMU) regions as device memory, size the Hypervisor
  (HYP) and TrustZone (TZ) SMMU carveout from DDR size, and implement
  Dynamic Frequency Scaling Root (DFSR) clock configuration via a new
  weak clock_get_qup_dfsr() hook (d1467a4a04, 9c2b96d93d, 05e575f638,
  676b20558e, a5310edf95, 54f66cdaf5).
* soc/qualcomm, vc/google/chromeos: Power off early on RTC wakes at full
  battery, skip charging firmware bring-up when fully charged, and add a
  platform_get_charging_status() hook used by Google Bluey and Calypso
  (ba724fbcad, 8890edacdb, 4e9ca40015, 9a0964eadb, 3b1df339e5,
  68d20abdf1).
* soc/qualcomm/x1p42100, mb/google/bluey: Send dual Display Serial
  Interface (DSI) panel init commands in a single pass, tighten DSI
  reset, display-on and polling delays, remove a duplicate framebuffer
  memset, and tune MIPI C-PHY initialization (2f6366b523, a325f66c76,
  70fe115612, a7412e22d2, 4655c40c09, 3123d7cd8d, 97d8fd46f4).
* ec/lenovo/h8: Support extended HKEY events (c6726e353e).
* drivers/self_test: Add error code parsing, with util/cbmem able to
  parse the self test report (b94c544636, 7c3616f5c3).
* acpi: Support packages with more than 255 elements (b3caf80469).
* libpayload: Only auto-init the serial console on CB_TAG_CONSOLE,
  enforce the USB hub depth limit, and fix a page table overflow on x86
  (ea0c8129b3, a937524be7, 0584d14aff).
* soc/amd: Extend the Modern Standby notifications and make the Power
  Engine Plug-in (PEP) ACPI Hardware ID (HID) configurable. Glinda now
  uses AMDI000A; kernels without support for it might not enter S0i3
  (ee892cca5a, 62e68134c4, 10b77ed9cc).
* soc/amd/common/acpi, mb/amd/jaguar: Skip Bus Off, Chip Off (BOCO)
  handling when disabled or unsupported by the mainboard, emit the
  Jaguar BOCO state early in SSDT, and reset PCIe devices early on
  Jaguar (30fc57a0ea, 1d92b34beb, fda4e97301, afb4952b45).
* mb/amd/birman_plus: Enable Modern Standby in the EC, add D3cold
  support for the SD card reader, SSD0 and LAN on Motherboard (LOM),
  reset PCIe devices early and enable hotplug on PCIe bridges, and
  update the APCB, which had limited the number of active cores
  (d7dc33a144, d1442be842, 3eccd4974b, e0651f79aa, 47ae100ca0,
  7127e87c0c, 400ca712f9, 4f13ec11f0).
* soc/amd/common/acpi: Fix the Windows 11 RTC driver complaining about
  resources (516f426e33).
* vc/amd/opensil: Adapt the Phoenix proof of concept to the openSIL
  Firmware Architecture Specification v1.0; USB4 PCIe tunneling is not
  yet supported. Fix stale compiler flags on Meson incremental rebuilds
  (8a535d237e, be92b97ca0).
* security/intel/txt: Add an option to include the IBB entry in the FIT,
  needed for Boot Guard signing, and enable it on Elkhart Lake and Alder
  Lake (4efc2c54c3, dde5c8b43e, bf6a2c6056).
* drivers/intel/fsp2_0: Disarm debug breakpoints around
  FspMultiPhaseSiInit, fixing a triple fault seen on Alder Lake-N
  (41f0faa38a).
* sb/intel/lynxpoint: Fix the overcurrent mapping of USB2 ports 8 to 13
  and the MaxPorts bitfield (aa472c16f7, f70d3a9c55).
* mb/framework: Add a Chipset CFR setup-menu form with PL1 and PL2
  power-limit overrides (13c9241fb3).
* mb/asus/h610i-plus-d4: Fix S3 suspend by keeping RAM powered during
  sleep (dd8ba9384a).
* mb/msi/ms7d98: Enable PCIe Active State Power Management (ASPM) L1
  and add a Wake-on-LAN setting to the CFR menu (02d7dd9f8d,
  3e584f0255).
* ec/starlabs/merlin: Only offer battery, charge LED and lid options on
  boards that have them, and publish the detachable state on HID enable
  (3f6ff7afcb, 228ce59989, 66efe50350, 61221b7af0).
* Kconfig: Source site-local before the mainboard Kconfig, so that
  site-local defaults override mainboard defaults (f6679a2cbd).
* util/inteltool: Support GPIO dumping on the remaining 400 series PCHs
  (c9fbb40d3f).
* Documentation: Document Software Package Data Exchange (SPDX) headers
  in Markdown and recommend CC-BY-4.0 for documentation files outside
  Documentation/ (0a8125ca1a, fa27038a07).
* Add a Nix flake for a reproducible coreboot development environment
  (5dd5a188e7).


Changes to external resources
-----------------------------

### Toolchain updates

* util/crossgcc: Drop the unmaintained edk2 toolchain file (97eb3c4d52)

### Git submodule pointers

* amd_blobs: Update from commit id 588da8d6de to 949f8b2c51 (4 commits)
* blobs: Update from commit id 6f42f0f39b to c236894e3c (2 commits)
* fsp: Update from commit id 98426bfd95 to dbbe74b946 (14 commits)
* intel-microcode: Update from commit id 927e65c8d5 to d71fe4e2f0 (2
  commits)
* libgfxinit: Update from commit id 6e74c70313 to 7ac11bc074 (33
  commits)
* opensbi: Update from commit id 5019fd124b to 74434f2558 (v1.8.1, 956
  commits). The OpenSBI build now requires the clang toolchain
  (adc979f57d).
* vboot: Update from commit id 5c360ef458 to f691f7675d (70 commits)
* opensil (turin_poc): Update from commit id a65485ffa7 to 9de7d45669
  (21 commits)

### External payloads

* payloads/edk2: Load the GOP driver and VBT from CBFS at runtime
  instead of embedding them in the payload (1fd5d0f318), and add an
  option to store the boot logo and iPXE in CBFS (9d6a843f1b). The
  default MrChromebox revision is updated from 26.09.1 and pinned to
  commit id 7b08bcafb3 (37 commits, eb8d81dcc1).
* payloads/external/LinuxBoot: Support Linux 7.x kernels (2df7d7935f),
  allow building u-root from another repository (79e202f1a5), and
  rebuild the payload when its configuration changes (206392311f).
* payloads/iPXE: Force a clean checkout before switching revisions
  (faeca74b81) and update the stable version from 2025.12 to 2026.11
  (605 commits, 83e9f533d4).
* payloads/external/Memtest86Plus: Fix the 64-bit build (8f755a3aa2).


Platform Updates
----------------

### Added mainboards

* ADLINK Alva (Ampere Altra)
* AMD Purico (AMD EPYC Turin)
* AMD Titanite (AMD EPYC Turin, development)
* ASRock Rack TURIND8UD-2T/X550 (AMD EPYC Turin)
* ASRock Z97 Extreme4 (Intel Haswell/Broadwell)
* ASUS H81M-C (Intel Haswell)
* Dell Precision M4800 (Intel Haswell)
* Framework Dahlia (Intel Wildcat Lake)
* Framework Laptop 13 (11th Gen Intel Core)
* Framework Laptop 13 (12th Gen Intel Core)
* Google Bandit (Qualcomm Dougie)
* Google Bianco (Intel Wildcat Lake)
* Google Blanc (Intel Wildcat Lake)
* Google C1nvs (Qualcomm Calypso)
* Google Coolum (Intel Wildcat Lake)
* Google Dougie (Qualcomm Dougie)
* Google Heklas (Intel Wildcat Lake)
* Google Libra (Intel Wildcat Lake)
* Google Pelion (Intel Wildcat Lake)
* Google Pics (Qualcomm X1P42100)
* Hardkernel ODROID-H5 (Intel Alder Lake-N)
* HP EliteDesk 800 G1 SFF (Intel Haswell)
* HP Z230 Tower Workstation (Intel Haswell)
* Intel NUC D34010WYK (Intel Haswell, Core i3-4010U)
* Intel NUC D34010WYKH (Intel Haswell, Core i3-4010U)
* Intel NUC D54250WYK (Intel Haswell, Core i5-4250U)
* Intel NUC D54250WYKH (Intel Haswell, Core i5-4250U)
* Lenovo ThinkPad R61 (Intel Core 2 / GM965)
* Lenovo ThinkPad T560 (Intel Skylake-U)
* Lenovo ThinkPad T61 / T61p (Intel Core 2 / GM965)
* MSI Z87-G43 (Intel Haswell)
* Qotom Q10821G5-S08 (Intel Elkhart Lake, J6412)
* Star Labs StarBook Mk VIII (Intel Raptor Lake, i5-1334U)

### Removed mainboards

* None

### Added SoCs

* Ampere Altra
* Qualcomm Dougie (ChromeOS/coreboot codename)


Statistics from the 26.09 to the 26.12 release
----------------------------------------------

* Total commits: 1137
* Average commits per day: 13.35
* Total lines added: 108352
* Average lines added per commit: 95.30
* Number of patches adding more than 100 lines net: 140
* Average lines added per small commit: 41.59
* Total lines removed: 14342
* Average lines removed per commit: 12.61
* Total difference between added and removed: 94010
* Total authors: 116
* New authors: 28


coreboot Links and Contact Information
--------------------------------------

* Main Web site: <https://www.coreboot.org>
* Downloads: <https://coreboot.org/downloads.html>
* Source control: <https://review.coreboot.org>
* Documentation: <https://doc.coreboot.org>
* Issue tracker: <https://ticket.coreboot.org/projects/coreboot>
* Donations: <https://coreboot.org/donate.html>
