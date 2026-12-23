# Firmware and Computer Acronyms, Initialisms and Definitions


## _0-9

* _XXX - An underscore followed by 3 uppercase letters will typically be
  an ACPI specified method. Look in the [ACPI Spec](https://uefi.org/specifications)
  for details, or run the tool `acpihelp _XXX`
* 2FA - [**Two-factor Authentication**](https://en.wikipedia.org/wiki/Multi-factor_authentication)
* 4G - In coreboot, this typically refers to the 4 gibibyte boundary
  of 32-bit addressable memory space. Better abbreviated as 4GiB.
* 5G - Telecommunication: [**Fifth-Generation Cellular Network**](https://en.wikipedia.org/wiki/5G)

## A
* ABI - [**Application Binary Interface**](https://en.wikipedia.org/wiki/Application_binary_interface)
* ABL - AMD: AGESA BootLoader (or AMD BootLoader) - The portion of the
  AMD processor initialization that happens from the PSP.
  Significantly, Memory Initialization.
* AC - Electricity: [**Alternating Current**](https://en.wikipedia.org/wiki/Alternating_current)
* ACE - AXI Coherency Extensions
* Ack - Acknowledgment / Acknowledged
* ACM - [**Authenticated Code Module**](https://doc.coreboot.org/security/intel/acm.html)
* ACP - [**Average CPU power**](https://en.wikipedia.org/wiki/Thermal_design_power)
* ACPI - The [**Advanced Configuration and Power Interface**](https://en.wikipedia.org/wiki/Advanced_Configuration_and_Power_Interface)
  is an industry standard for letting the OS control power management.
  * [https://uefi.org/specifications](https://uefi.org/specifications)
  * [https://kernelslacker.livejournal.com/88243.html](https://web.archive.org/web/20080306082956/http://kernelslacker.livejournal.com/88243.html)
* ADC - [**Analog-to-Digital Converter**](https://en.wikipedia.org/wiki/Analog-to-digital_converter)
* ADL - Intel: [**Alder Lake**](https://en.wikichip.org/wiki/intel/microarchitectures/alder_lake)
* ADSP - Intel: [**Audio Digital Signal Processor**](https://en.wikipedia.org/wiki/Digital_signal_processor)
* AER - **Advanced Error Reporting** - A PCI Express feature that
  provides detailed error reporting and handling capabilities for PCIe
  devices and links.
* AES - [**Advanced Encryption Standard**](https://en.wikipedia.org/wiki/Advanced_Encryption_Standard)
  - A widely-used symmetric encryption algorithm that is implemented
  in hardware on modern x86 processors through the AES-NI instruction
  set extension.
* AESKL - Intel: [**AES Key Locker**](https://web.archive.org/web/20251108114633/https://cdrdv2-public.intel.com/671438/343965-intel-key-locker-specification.pdf)
* AGESA - [**AMD Generic Encapsulated Software Architecture**](https://en.wikipedia.org/wiki/AGESA_)
* AGP - The [**Accelerated Graphics Port**](https://en.wikipedia.org/wiki/Accelerated_Graphics_Port)
  is an older (1997-2004) point-to-point bus for video cards to
  communicate with the processor.
* AHCI - The [**Advanced Host Controller Interface**](https://en.wikipedia.org/wiki/Advanced_Host_Controller_Interface)
  is a standard register set for communicating with a SATA controller.
  * [http://www.intel.com/technology/serialata/ahci.htm](https://web.archive.org/web/20100612093217/http://www.intel.com/technology/serialata/ahci.htm)
  * [http://download.intel.com/technology/serialata/pdf/rev1_3.pdf](https://web.archive.org/web/20090823145914/http://download.intel.com/technology/serialata/pdf/rev1_3.pdf)
* AHB - [**Advanced High-performance Bus**](https://en.wikipedia.org/wiki/Advanced_High-performance_Bus)
  (part of the AMBA bus specification)
* AI - [**Artificial Intelligence**](https://en.wikipedia.org/wiki/Artificial_intelligence).
* AIC - [**Add-in Card**](https://en.wikipedia.org/wiki/Add-In_Card)
* AIO - Computer formfactor: [**All In One**](https://en.wikipedia.org/wiki/Desktop_computer#All-in-one)
* ALIB - AMD: ACPI-ASL Library
* ALS - [**Ambient Light Sensor**](https://en.wikipedia.org/wiki/Ambient_light_sensor)
* ALU - [**Arithmetic Logic Unit**](https://en.wikipedia.org/wiki/Arithmetic_logic_unit)
* AMBA - Arm: [**Advanced Microcontroller Bus Architecture**](https://en.wikipedia.org/wiki/Advanced_Microcontroller_Bus_Architecture)
  - An open standard to connect and manage functional blocks in an SoC
  (System on a Chip).
* AMD64 - Another name for [**x86-64**](https://en.wikipedia.org/wiki/X86-64)
* AMD-Vi - AMD: The AMD name for their IOMMU implementation.
* AML - [**ACPI Machine Language**](https://en.wikipedia.org/wiki/ACPI_Machine_Language) -
  The low-level programming language used to define ACPI tables and
  methods that control power management and hardware configuration.
* AMPL - AMD: [**Advanced Platform Management Link**](https://web.archive.org/web/20220509053546/https://developer.amd.com/wordpress/media/2012/10/419181.pdf)
  - Also referred to as SBI: Sideband Interface.
* AMT - Intel: [**Active Management Technology**](https://en.wikipedia.org/wiki/Intel_Active_Management_Technology)
* ANSI - [**American National Standards Institute**](https://en.wikipedia.org/wiki/American_National_Standards_Institute)
* AOAC - AMD, Qualcomm: [**Always On, Always Connected**](https://en.wikipedia.org/wiki/Always_On,_Always_Connected)
* AOP - Qualcomm: Always-On Processor
* AON - Always ON: Sometimes used for power domains that are always on
  (e.g. RTC, GPIOs, Wake on LAN ...).
* AP - Application processor - The main processor on the board (as
  opposed to the embedded controller or other processors that may be on
  the system), any cores in the processor chip that aren't the BSP
  (Boot Strap Processor).
* APB - [**Advanced Peripheral Bus**](https://en.wikipedia.org/wiki/Advanced_Peripheral_Bus)
  (part of the AMBA bus specification).
* APCB - AMD: AMD PSP Customization Block
* API - [**Application Programming Interface**](https://en.wikipedia.org/wiki/API)
* APIC - [**Advanced Programmable Interrupt Controller**](https://en.wikipedia.org/wiki/Advanced_Programmable_Interrupt_Controller)
  this is an advanced version of a PIC that can handle interrupts from
  and for multiple CPUs. Modern systems usually have several APICs:
  Local APICs (LAPIC) are CPU-bound, IO-APICs are bridge-bound.
  * [http://osdev.berlios.de/pic.html](https://web.archive.org/web/20090303125611/http://osdev.berlios.de/pic.html)
* APID - Qualcomm SPMI: Arbiter Peripheral ID - Channel index in the
  SPMI PMIC arbiter mapping a peripheral address to an arbiter channel.
* APL - Intel: [**Apollo Lake**](https://en.wikichip.org/wiki/intel/cores/apollo_lake)
* APM - [**Advanced Power Management**](https://en.wikipedia.org/wiki/Advanced_Power_Management)
  - The standard for power management before ACPI (Yes, they're both
  advanced). APM was managed entirely by the firmware and the operating
  system had no control or even awareness of the power management.
* APMC - x86: Advanced Power Management Control - Legacy I/O port
  (`0xB2`) used to trigger software SMIs.
* APOB - AMD: [**AGESA PSP Output Buffer**](https://doc.coreboot.org/soc/amd/family17h.html#additional-definitions)
* APU - AMD: [**Accelerated Processing Unit**](https://en.wikipedia.org/wiki/AMD_Accelerated_Processing_Unit)
* ARC - HDMI: [**Audio Return Channel**](https://en.wikipedia.org/wiki/HDMI#ARC)
* ARM - [**Advanced RISC Machines**](https://en.wikipedia.org/wiki/Arm_%28company%29)
  - Originally Acorn RISC Machine. This may refer to either the company
  or the instruction set.
* ARP - Networking: [**Address Resolution Protocol**](https://en.wikipedia.org/wiki/Address_Resolution_Protocol)
* ASCII - [**American Standard Code for Information Interchange**](https://en.wikipedia.org/wiki/ASCII)
* ASEG - The 0xA0000-0xBFFFF memory segment - this area was typically
  hidden by the Video BIOS.
* ASF - [**Alert Standard Format**](https://en.wikipedia.org/wiki/Alert_Standard_Format)
* ASL - [**ACPI Source Language**](https://uefi.org/htmlspecs/ACPI_Spec_6_4_html/19_ASL_Reference/ACPI_Source_Language_Reference.html)
* ASLR - [**Address Space Layout Randomization**](https://en.wikipedia.org/wiki/Address_space_layout_randomization)
* ASP - AMD: AMD Security Processor (Formerly the PSP - Platform
  Security Processor)
* ASPM - PCI: [**Active State Power Management**](https://en.wikipedia.org/wiki/Active_State_Power_Management)
* ATA - [**Advanced Technology Attachment**](https://en.wikipedia.org/wiki/Parallel_ATA)
* ATAPI - [**ATA Packet Interface**](https://en.wikipedia.org/wiki/Parallel_ATA#ATAPI)
* ATS - PCIe: Address Translation Services
* ATX - [**Advanced Technology eXtended**](https://en.wikipedia.org/wiki/ATX)
* AVX -  [**Advanced Vector Extensions**](https://en.wikipedia.org/wiki/Advanced_Vector_Extensions)
* AXI - [Advanced eXtensible Interface](https://en.wikipedia.org/wiki/Advanced_eXtensible_Interface)
  part of the AMBA bus specification.

## B

* BAR - [**Base Address Register**](https://en.wikipedia.org/wiki/Base_Address_Register)
  This generally refers to one of the base address registers in the PCI
  config space of a PCI device.
* Baud - [**Baud**](https://en.wikipedia.org/wiki/Baud) - Not an acronym
  - Symbol rate unit of symbols per second, named after Émile Baudot.
* BBS - [**BIOS boot specification**](https://en.wikipedia.org/wiki/Option_ROM#BIOS_Boot_Specification)
* BCD - [**Binary-Coded Decimal**](https://en.wikipedia.org/wiki/Binary-coded_decimal)
* BCT - Intel: [**Binary Configuration Tool**](https://github.com/intel/BCT)
* BDA - [**BIOS Data Area**](https://web.archive.org/web/20101224092832/https://www.bioscentral.com/misc/bda.htm)
  This refers to the memory area of 0x40:0000 which is where the
  original PC-BIOS stored its data tables.
* BDB - Intel VBT: BIOS Data Block - Versioned data block format inside
  a Video BIOS Table.
* BDF - [**BUS, Device, Function**](https://en.wikipedia.org/wiki/PCI_configuration_space#Technical_information)
  - A way of referencing a PCI Device function address.
* BDS - UEFI: [**Boot-Device Select**](https://en.wikipedia.org/wiki/Unified_Extensible_Firmware_Interface#BDS_%E2%80%93_Boot_Device_Select)
* BDW - Intel: [**Broadwell**](https://en.wikichip.org/wiki/intel/microarchitectures/broadwell_%28client%29)
* BERT - ACPI: [**Boot Error Record Table**](https://uefi.org/specs/ACPI/6.4/18_ACPI_Platform_Error_Interfaces/error-source-discovery.html)
* BGA - [**Ball Grid Array**](https://en.wikipedia.org/wiki/Ball_grid_array)
* BGP - Networking: [**Border Gateway Protocol**](https://en.wikipedia.org/wiki/Border_Gateway_Protocol)
* Big Real mode - Real mode running in a way that allows it to access
  the entire 4GiB of the 32-bit address space. Also known as flat mode
  or [**Unreal mode**](https://en.wikipedia.org/wiki/Unreal_mode).
* BIOS - [**Basic Input/Output System**](https://en.wikipedia.org/wiki/BIOS)
* BIST - The [**Built-in Self Test**](https://en.wikipedia.org/wiki/Built-in_self-test)
  is a test run by the processor on itself when it is first started.
  Usually, any nonzero value indicates that the selftest failed.
* Bit-banging - [**Bit-banging**](https://en.wikipedia.org/wiki/Bit_banging)
  - A term for the method of emulating a more complex protocol by using
  GPIOs.
* BKDG - AMD: [**Bios & Kernel Developers' guide**](https://en.wikichip.org/wiki/amd/List_of_AMD_publications)
  (Replaced by the PPR - Processor Programming Reference).
* BL31 - Arm TF-A: Boot Loader Stage 3-1 - EL3 runtime firmware.
* BL33 - Arm TF-A: Boot Loader Stage 3-3 - Non-trusted firmware (such as
  coreboot or a UEFI payload).
* BLOB - [**Binary Large OBject**](https://en.wikipedia.org/wiki/Binary_large_object)
  - Originally a collection of binary files stored as a single object,
  this was co-opted by the open source communities to mean any
  proprietary binary file that is not available as source code.
* BM - [**Bus Master**](https://en.wikipedia.org/wiki/Bus_mastering)
* BMC - [**Baseboard Management Controller**](https://en.wikipedia.org/wiki/Intelligent_Platform_Management_Interface#Baseboard_management_controller)
* BMP - [**Bitmap**](https://en.wikipedia.org/wiki/BMP_file_format)
* BOCO - AMD: Bus Off, Chip Off - Power state that powers down a
  discrete GPU and its PCIe link when idle.
* BOM - [**Bill of Materials**](https://en.wikipedia.org/wiki/Bill_of_materials)
* BPDT - Boot Partition Description Table
* bps - Bits Per Second
* BS - coreboot: Boot State - coreboot's ramstage sequence are made up
  of boot states. Each of these states can be hooked to run functions
  before the state, during the state, or after the state is complete.
* BSF - Intel: [**Boot Specification File**](https://www.intel.com/content/dam/develop/external/us/en/documents/boot-setting-1-0-820293.pdf)
* BSP - BootStrap Processor - The initialization core of the main
  system processor. This is the processor core that starts the boot
  process.
* BSS - [**Block Starting Symbol**](https://en.wikipedia.org/wiki/.bss)
* BT - [**Bluetooth**](https://en.wikipedia.org/wiki/Bluetooth)
* Bus - Initially a term for a number of connectors wired together in
  parallel, this is now used as a term for any hardware communication
  method.
* BWG - Intel: BIOS Writers Guide


## C
* C-PHY - MIPI: Three-wire trio physical layer specification used by
  MIPI DSI and CSI links.
* C-states - ACPI Processor Idle states.
  [**C-States**](https://en.wikichip.org/wiki/acpi/c-states) C0-Cx: Each
  higher number saves more power, but takes longer to return to a fully
  running processor.
* C0 - ACPI Defined Processor Idle state: Active - CPU is running.
* C1 - ACPI Defined Processor Idle state: Halt - Nothing currently
  running, but can start running again immediately.
* C2 - ACPI Defined Processor Idle state: Stop-clock - core clocks off.
* C3 - ACPI Defined Processor Idle state: Sleep - L1 & L2 caches may be
  saved to Last Level Cache (LLC), core powered down.
* C4+ - Processor Specific idle states.
* CA - Memory: Command/Address (bus) - Carries command and address
  signals to DRAM chips.
* CAR - [**Cache As RAM**](https://web.archive.org/web/20140818050214/https://www.coreboot.org/data/yhlu/cache_as_ram_lb_09142006.pdf)
* CBCR - Qualcomm: Clock Branch Control Register - Register controlling
  enable/disable and status of a clock branch.
* CBFS - coreboot filesystem.
* CBMEM - coreboot Memory.
* CBI - Google: [**CrOS Board Information**](https://chromium.googlesource.com/chromiumos/docs/+/HEAD/design_docs/cros_board_info.md)
* CCD - AMD: [**Core Complex Die**](https://en.wikipedia.org/wiki/Zen_%28microarchitecture%29) -
  CPU chiplet containing one or more CCXs.
* CCX - AMD: [**Core Complex**](https://en.wikipedia.org/wiki/Zen_%28microarchitecture%29) -
  Group of CPU cores sharing a common L3 cache.
* CDN - [**Content Delivery Network**](https://en.wikipedia.org/wiki/Content_delivery_network)
* CDT - Qualcomm: Configuration Data Table - Board-specific platform
  and hardware identification table.
* CEM - PCIe: [**Card ElectroMechanical**](https://members.pcisig.com/wg/PCI-SIG/document/folder/839)
  specification.
* CFL - Intel: [**Coffee Lake**](https://en.wikichip.org/wiki/intel/microarchitectures/coffee_lake)
* CFR - coreboot: [**coreboot form representation**](https://doc.coreboot.org/drivers/cfr.html)
* CHI - Coherent Hub Interface.
* ChromeEC - Google: ChromeOS Embedded Controller
* ChromeOS - Google: [**ChromeOS**](https://en.wikipedia.org/wiki/ChromeOS)
* CID - [**Coverity ID**](https://en.wikipedia.org/wiki/Coverity)
* CIM - [**Common Information Model**](https://www.dmtf.org/standards/cim)
* CISC - [**Complex Instruction Set Computer**](https://en.wikipedia.org/wiki/Complex_instruction_set_computer)
* CL - ChangeList - Another name for a patch or commit. This seems to be
  Perforce notation.
* CLK - Clock - Used when there isn't enough room for 2 additional
  characters - similar to RST, for people who hate vowels.
* CLKREQ - PCIe: Clock Request (`CLKREQ#`) - Sideband signal used by a
  PCIe device to request reference clock activation and exit L1
  substates.
* CML - Intel: [**Comet Lake**](https://en.wikichip.org/wiki/intel/microarchitectures/comet_lake)
* CMOS - [**Complementary Metal Oxide Semiconductor**](https://en.wikipedia.org/wiki/Nonvolatile_BIOS_memory)
  - This is a method of making ICs (Integrated Circuits). For BIOS, it's
  generally used to describe a section of NVRAM (Non-volatile RAM), in
  this case a section battery-backed memory in the RTC (Real Time Clock)
  that is typically used to store BIOS settings. See also:
  [https://en.wikipedia.org/wiki/Nonvolatile_BIOS_memory](https://en.wikipedia.org/wiki/Nonvolatile_BIOS_memory)
* CNL - Intel: [**Cannon Lake**](https://en.wikichip.org/wiki/intel/microarchitectures/cannon_lake)
  (formerly Skymont).
* CNVi - Intel: [**Connectivity Integration**](https://en.wikipedia.org/wiki/CNVi)
* CPL - x86: Current Privilege Level - Privilege levels range from 0-3;
  lower numbers are more privileged.
* CPLD - [**Complex Programmable Logic Device**](https://en.wikipedia.org/wiki/Complex_programmable_logic_device)
* CPPC - AMD: Collaborative Processor Performance Controls.
* CPS - Characters Per Second.
* CPU - [**Central Processing Unit**](https://en.wikipedia.org/wiki/Central_processing_unit)
* CPUCP - Qualcomm: CPU Control Processor.
* CPUID - x86: [**CPU Identification**](https://en.wikipedia.org/wiki/CPUID)
  opcode.
* Cr50 - Google: The first generation Google Security Chip (GSC) used on
  ChromeOS devices.
* CRB - Customer Reference Board.
* CRB - TPM: Command Response Buffer - Memory-mapped command and
  response interface defined by TCG for TPM 2.0.
* CRC - [**Cyclic Redundancy Check**](https://en.wikipedia.org/wiki/Cyclic_redundancy_check)
  - Error-detecting code used to verify data integrity.
* CRD - Qualcomm: Compute Reference Device.
* CRLF - Carriage Return, Line Feed - `\r\n` - The standard Windows EOL
  (End-of-Line) marker.
* crt0 - [**C Run Time 0**](https://en.wikipedia.org/wiki/Crt0)
* CRT - [**Cathode Ray Tube**](https://en.wikipedia.org/wiki/Cathode-ray_tube)
* CSE - Intel: Converged Security Engine
* CSI - MIPI: [**Camera Serial Interface**](https://en.wikipedia.org/wiki/Camera_Serial_Interface)
* CSME - Intel: Converged Security and Management Engine.
* CTLE - Intel: Continuous Time Linear Equalization.
* CVE - [**Common Vulnerabilities and Exposures**](https://en.wikipedia.org/wiki/Common_Vulnerabilities_and_Exposures)
* CXMT - ChangXin Memory Technologies.
* CZN - AMD: [**Cezanne**](https://en.wikichip.org/wiki/amd/cores/cezanne)
  - CPU Family 19h, Model 50h.


## D

* D$ - Data Cache.
* D-States - [**ACPI Device power states**](https://en.wikipedia.org/wiki/Advanced_Configuration_and_Power_Interface#Device_states)
  D0-D3 - These are device specific power states, with each higher
  number requiring less power, and typically taking a longer time to get
  back to D0, fully running.
* D0 - ACPI Device power state: Active - Device fully on and running.
* D0i3 - Intel: Device low-power sub-state within ACPI D0, allowing a
  device (such as HECI) to save power without leaving D0.
* D1 - ACPI Device power state: Lower power than D0.
* D2 - ACPI Device power state: Lower power than D1.
* D3 Hot - ACPI Device power state: Device is in a low power state, but
  still has power.
* D3 Cold - ACPI Device power state: Power is completely removed from
  the device.
* DASH - [**Desktop and mobile Architecture for System Hardware**](https://en.wikipedia.org/wiki/Desktop_and_mobile_Architecture_for_System_Hardware)
* DB - DaughterBoard.
* DbC - USB: Debug Capability on the USB host controller.
* DC - Electricity: [**Direct Current**](https://en.wikipedia.org/wiki/Direct_current).
* DCB - Qualcomm: DDR Configuration Block - Platform DRAM configuration
  blob consumed by QcLib during memory initialization.
* DCP - Digital Content Protection.
* DCR - **Decode Control Register**.
* DDC - [**Display Data Channel**](https://en.wikipedia.org/wiki/Display_Data_Channel)
* DDI - Intel: Digital Display Interface.
* DDR - [**Double Data Rate**](https://en.wikipedia.org/wiki/Double_data_rate)
* DDR5 - [**Double Data Rate 5**](https://en.wikipedia.org/wiki/DDR5_SDRAM)
* DDRIO - Memory: DDR Input/Output - Physical I/O circuitry connecting
  the memory controller to DRAM.
* DEVAPC - MediaTek: Device Access Permission Control.
* DF - Data Fabric.
* DFP - USB: Downstream Facing port.
* DFSR - Qualcomm: Dynamic Frequency Scaling Root (clock generator) -
  DFS-controlled root clock generator registers used by QUPv3 serial
  engines.
* DHCP - [**Dynamic Host Configuration Protocol**](https://en.wikipedia.org/wiki/Dynamic_Host_Configuration_Protocol)
* DID - Device Identifier - Identifies a hardware device (such as a PCI
  device), generally paired with a Vendor ID (VID).
* DIMM - [**Dual Inline Memory Module**](https://en.wikipedia.org/wiki/DIMM)
* DIP - [**Dual inline package**](https://en.wikipedia.org/wiki/Dual_in-line_package)
* DMA - [**Direct Memory Access**](https://en.wikipedia.org/wiki/Direct_memory_access)
  Allows certain hardware subsystems within a computer to access system
  memory for reading and/or writing independently of the main CPU.
  Examples of systems that use DMA: Hard Disk Controller, Disk Drive
  Controller, Graphics Card, Sound Card. DMA is an essential feature of
  all modern computers, as it allows devices of different speeds to
  communicate without subjecting the CPU to a massive interrupt load.
* DMAR - Intel VT-d / ACPI: DMA Remapping table.
* DMI - Direct Media Interface - A link/bus between CPU and PCH.
* DMI - [**Desktop Management Interface**](https://en.wikipedia.org/wiki/Desktop_Management_Interface)
* DMIC - Digital Microphone.
* DMTF - [**Distributed Management Task Force**](https://en.wikipedia.org/wiki/Distributed_Management_Task_Force)
* DMZ - Demilitarized Zone.
* DNS - [**Domain Name System**](https://en.wikipedia.org/wiki/Domain_Name_System)
* DNV - Intel: [**Denverton**](https://en.wikichip.org/wiki/intel/cores/denverton)
* DOS - Disk Operating System.
* DP - [**DisplayPort**](https://en.wikipedia.org/wiki/DisplayPort).
* DP-AUX - DisplayPort: Auxiliary channel - Half-duplex bidirectional
  sideband channel used for link training, EDID reads, and control.
* DPCD - DisplayPort: DisplayPort Configuration Data - Sink register
  space accessed over the DP-AUX channel for link configuration and status.
* DPM - MediaTek: DRAM Power Manager.
* DPTC - AMD: Dynamic Power and Thermal Control.
* DPTF - Intel: Dynamic Power and Thermal Framework.
* DRAM - Memory: [**Dynamic Random Access Memory**](https://en.wikipedia.org/wiki/Dynamic_random-access_memory)
* DRTM - Dynamic Root of Trust for Measurement.
* DQ - Memory: Data I/O signals. On a D-flipflop, used for SRAM, the
  data-in pin is generally referred to as D, and the data-out pin is Q,
  thus the IO Data signal lines are referred to as DQ lines.
* DQS - Memory: Data Q Strobe - Data valid signal for DDR memory.
* DRM - [**Digital Rights Management**](https://en.wikipedia.org/wiki/Digital_rights_management)
* DRP - USB: Port that can be switched between either a Downstream
  facing (DFP) or an Upstream Facing (UFP).
* DRQ - DMA Request.
* DRTU - Intel: Diagnostics and Regulatory Testing Utility.
* DSDT - The [**Differentiated System Description Table**](https://web.archive.org/web/20100830121642/http://acpi.sourceforge.net/dsdt/index.php),
  is generated by BIOS and necessary for ACPI. Implementation of ACPI in
  coreboot needs to be done in a "cleanroom" development process and
  **MAY NOT BE COPIED** from an existing firmware to avoid legal issues.
* DSC - [**Digital Signal Controller**](https://en.wikipedia.org/wiki/Digital_signal_controller)
* DSI - MIPI: [**Display Serial Interface**](https://en.wikipedia.org/wiki/Display_Serial_Interface).
* DSM - ACPI: [**Device Specific Method**](https://uefi.org/specs/ACPI/6.5/09_ACPI_Defined_Devices_and_Device_Specific_Objects.html#device-specific-method)
* DSL - [**Digital subscriber line**](https://en.wikipedia.org/wiki/Digital_subscriber_line)
* DSP - [**Digital Signal Processor**](https://en.wikipedia.org/wiki/Digital_signal_processor)
* DTB - U-Boot: Device Tree Binary.
* dTPM - Discrete TPM (Trusted Platform Module) - A separate TPM chip,
  vs Integrated TPMs or fTPMs (Firmware TPMs).
* DTS - U-Boot: Device Tree Source.
* DUT - Device Under Test.
* DvC - USB: Debug Capability on the USB Device (Device Capability).
* DVFS - Arm: [**Dynamic Voltage and Frequency Scaling**](https://en.wikipedia.org/wiki/Dynamic_voltage_and_frequency_scaling).
* DVI - [**Digital Video Interface**](https://en.wikipedia.org/wiki/Digital_Visual_Interface)
* DVT - Production Timeline: Design Validation Test.
* DW - DesignWare: A portfolio of silicon IP blocks for sale by the
  Synopsys company. Includes blocks like USB, MIPI, PCIe, HDMI, SATA,
  I2C, memory controllers and more.
* DXE - UEFI:  [**Driver Execution Environment**](https://en.wikipedia.org/wiki/Unified_Extensible_Firmware_Interface#DXE_%E2%80%93_Driver_Execution_Environment_)
* DXIO - AMD: Distributed CrossBar I/O.


## E

* EAPD - Intel: [**External Amplifier Power Down**](https://web.archive.org/web/20210203194800/https://www.eeweb.com/hd-audio-eapd/)
* EBDA - Extended BIOS Data Area.
* EBG - Intel: Emmitsburg PCH.
* EC - **Embedded Controller** - A microcontroller on the mainboard, often
  handling keyboard, power, battery, and thermal management.
* ECAM - PCIe: [**Enhanced Configuration Access Mechanism**](https://en.wikipedia.org/wiki/PCI_configuration_space)
  - Memory-mapped mechanism for accessing PCIe configuration space
  (described by ACPI MCFG).
* ECC - [**Error Correction Code**](https://en.wikipedia.org/wiki/Error_correction_code)
  - Typically used to refer to a type of memory that can detect and
  correct memory errors.
* EDID - [**Extended Display Identification Data**](https://en.wikipedia.org/wiki/Extended_Display_Identification_Data)
* EDK2 - EFI Development Kit 2.
* EDO - Memory: [**Extended Data Out**](https://en.wikipedia.org/wiki/Dynamic_random-access_memory#Extended_data_out_DRAM)
  - A DRAM standard introduced in 1994 that improved upon, but was
  backwards compatible with FPM (Fast Page Mode) memory.
* eDP - [**Embedded DisplayPort**](https://en.wikipedia.org/wiki/DisplayPort#eDP)
* EDS - Intel: External Design Specification.
* EEPROM - [**Electrically Erasable Programmable ROM**](https://en.wikipedia.org/wiki/EEPROM)
  (common mistake: electrical erasable programmable ROM).
* EFI - [**Extensible Firmware Interface**](https://en.wikipedia.org/wiki/Unified_Extensible_Firmware_Interface)
* EFS - AMD: Embedded Firmware Structure - The data structure that AMD
  processors look for first in the boot ROM to start the boot process.
* EHCI - [**Enhanced Host Controller Interface**](https://en.wikipedia.org/wiki/Host_controller_interface_%28USB%2C_Firewire%29#EHCI)
  - USB 2.0.
* EHL - Intel: [**Elkhart Lake**](https://en.wikichip.org/wiki/intel/cores/elkhart_lake)
* EIDE - Enhanced Integrated Drive Electronics.
* EIST - Intel: [**Enhanced Intel SpeedStep Technology**](https://en.wikipedia.org/wiki/SpeedStep)
  - Dynamic CPU frequency and voltage scaling feature.
* EL2 - Arm: Exception Level 2 - The AArch64 hypervisor privilege level.
* EL3 - Arm: Exception Level 3 - The highest AArch64 privilege level,
  running the Secure Monitor (such as TF-A BL31).
* EMI - [**ElectroMagnetic Interference**](https://en.wikipedia.org/wiki/Electromagnetic_interference)
* eMMC - [**embedded MultiMedia Card**](https://en.wikipedia.org/wiki/MultiMediaCard#eMMC)
* EOP - End of POST.
* EOL - End of Life.
* EOSC32 - MediaTek: Embedded 32 kHz Oscillator used by the RTC.
* EPP - Intel: Energy-Performance Preference.
* EPROM - Erasable Programmable Read-Only Memory.
* EROFS - Linux: [**Enhanced Read-Only File System**](https://en.wikipedia.org/wiki/EROFS)
* ESD - Electrostatic discharge.
* eSPI - Enhanced Serial Peripheral Interface.
* EVT - Production Timeline: Engineering Validation Test.


## F

* FADT - ACPI Table: Fixed ACPI Description Table.
* FAE - [**Field Application Engineer**](https://en.wikipedia.org/wiki/Field_application_engineer).
* FAT - [**File Allocation Table**](https://en.wikipedia.org/wiki/File_Allocation_Table).
* FBVDDQ - Nvidia Power: Framebuffer Voltage.
* FCH - AMD: Fusion Controller Hub.
* FCS - Production Timeline: First Customer Shipment.
* FDD - [**Floppy Disk Drive**](https://en.wikipedia.org/wiki/Floppy_disk_drive_interface).
* FDT - [**Flattened Device Tree**](https://en.wikipedia.org/wiki/Devicetree)
  - Binary representation of a Devicetree (DTB) describing hardware
  topology to firmware or an OS.
* FFS - UEFI: Firmware File System.
* FIFO - [**First In, First Out**](https://en.wikipedia.org/wiki/FIFO_(computing_and_electronics)).
* FIP - Arm TF-A: Firmware Image Package - Container format bundling
  boot images and certificates loaded by TF-A.
* FIT - Intel: Firmware Interface Table.
* FIT - Flattened-Image Tree.
* FIVR - Intel: Fully Integrated Voltage Regulators.
* Flashing - Flashing means the writing of flash memory. The BIOS on
  modern mainboards is stored in a NOR flash EEPROM chip.
* Flat mode - Real mode running in a way that allows it to access the
  entire 4GiB of the 32-bit address space. Also known as Unreal mode or
  Big Real mode.
* FMAP - coreboot: [**Flash map**](https://doc.coreboot.org/lib/flashmap.html)
* FMD - coreboot: Flashmap Descriptor - The language and file format
  used to describe a flash image layout.
* FPDT - ACPI: Firmware Performance Data Table.
* FPGA - [**Field-Programmable Gate Array**](https://en.wikipedia.org/wiki/Field-programmable_gate_array)
* FPT - Intel CSE: Flash Partition Table.
* Framebuffer - The
  [**framebuffer**](https://en.wikipedia.org/wiki/Framebuffer) is a part
  of RAM in a computer which is allocated to hold the graphics
  information for one frame or picture. This information typically
  consists of color values for every pixel on the screen. A framebuffer
  is either:
  * Off-screen, meaning that writes to the framebuffer don't appear on
    the visible screen.
  * On-screen, meaning that the framebuffer is directly coupled to the
    visible display.
* FPM - Memory: [**Fast Page Mode**](https://en.wikipedia.org/wiki/Dynamic_random-access_memory#Page_mode_DRAM)
  - A DRAM standard introduced in 1990.
* FPU - [**Floating-Point Unit**](https://en.wikipedia.org/wiki/Floating-point_unit)
* FRU - [**Field-Replaceable Unit**](https://en.wikipedia.org/wiki/Field-replaceable_unit)
  - A part or assembly, such as a board, module or power supply, that
  can be removed and replaced where the system is installed, without
  sending the whole system back for repair. The term is also often used
  for the FRU ID, the data that identifies such a unit (for example its
  manufacturer, part number and serial number), in the same way that SKU
  is used for the identifier of a product.
* FSB - [**Front-Side Bus**](https://en.wikipedia.org/wiki/Front-side_bus)
* FSM - Finite State Machine.
* FSP - Intel: Firmware Support Package.
* FSP-M - Intel FSP: Firmware Support Package - Memory initialization
* FSP-S - Intel FSP: Firmware Support Package - Silicon initialization
* FSPUPD - Intel FSP: **Firmware Support Package Update Data** -
  Configuration data structure passed to Intel's FSP binary at runtime.
* FSR - Intel: Firmware Status Register.
* FTP - Network Protocol: [**File Transfer Protocol**](https://en.wikipedia.org/wiki/File_Transfer_Protocol)
* fTPM - Firmware TPM (Trusted Platform Module). This is a TPM that is
  based in firmware instead of actual hardware. It typically runs in
  some sort of TEE (Trusted Execution Environment).
* FV - UEFI: Firmware Volume - Container holding UEFI Firmware File
  System (FFS) files.
* FW - Firmware - Low-level software embedded within hardware components.
* FWCM - Intel: firmware Connection Manager.
* FWID - Firmware Identifier.


## G

* G0 - ACPI Global Power State: System is running.
* G0-G3 - ACPI Global Power States.
* G1 - ACPI Global Power State: System is suspended.
* G2 - ACPI Global Power State: Soft power-off. The mainboard is off,
  but can be woken up electronically, by a button, wake-on-lan, a
  keypress, or some other method.
* G3 - ACPI Global Power State: Mechanical Off. There is no power going
  to the system except for a small battery to keep the CMOS contents,
  Real Time Clock, and maybe a few other registers running.
* GART - AMD: [**Graphics Address Remapping Table**](https://en.wikipedia.org/wiki/Graphics_address_remapping_table)
* GATT - Graphics Aperture Translation Table.
* GbE - [**Gigabit Ethernet**](https://en.wikipedia.org/wiki/Gigabit_Ethernet)
* GCC - [**GNU Compiler Collection**](https://en.wikipedia.org/wiki/GNU_Compiler_Collection)
* GDSC - Qualcomm: Global Distributed Switch Controller - On-chip power
  domain controller used to power-gate subsystems.
* GDT - [Global Descriptor Table](https://wiki.osdev.org/Global_Descriptor_Table)
* GLK - Intel: [**Gemini Lake**](https://en.wikichip.org/wiki/intel/cores/gemini_lake)
* GMA - Intel: [**Graphics Media Accelerator**](https://en.wikipedia.org/wiki/Intel_GMA)
* GNB - Graphics NorthBridge.
* GND - Power: Ground.
* GNVS - Global Non-Volatile Storage.
* GOP - UEFI: [**Graphics Output Protocol**](https://en.wikipedia.org/wiki/Unified_Extensible_Firmware_Interface#Graphics_features)
* GPD - PCH GPIO in Deep Sleep Well (S5 power).
* GPE - ACPI: General Purpose Event.
* GPI - GPIOs: GPIO Input.
* GPIO - [**General Purpose Input/Output**](https://en.wikipedia.org/wiki/General-purpose_input/output)
  (Pin).
* GPMR - Intel: General Purpose Memory Range.
* GPO - GPIOs: GPIO Output.
* GPP - AMD: General Purpose (PCI/PCIe) port.
* GPP - Intel: PCH GPIO in Primary Well (S0 power only).
* GPS - Nvidia: GPU Performance Scale.
* GPT - UEFI: [**GUID Partition Table**](https://en.wikipedia.org/wiki/GUID_Partition_Table)
* GPU - [**Graphics Processing Unit**](https://en.wikipedia.org/wiki/Graphics_processing_unit)
* GSoC - [**Google Summer of Code**](https://en.wikipedia.org/wiki/Google_Summer_of_Code)
* GSC - Google Security Chip - Typically Cr50/Ti50, though could also
  refer to the titan chips.
* GSI - ACPI: Global System Interrupt.
* GSI - Qualcomm: Generic Software Interface - Firmware-driven DMA
  engine used by QUPv3 serial engines.
* GSMI - Google: Google System Management Interrupt - An SMI interface
  used by the OS (such as Linux's `CONFIG_GOOGLE_GSMI`) to write to and
  manage the firmware event log.
* GSPI - Generic SPI - These are SPI controllers available for general
  use, not dedicated to flash, for example.
* GTDT - ACPI: Generic Timer Description Table.
* GTT - [**Graphics Translation Table**](https://en.wikipedia.org/wiki/Graphics_address_remapping_table)
* GUID - UEFI: [**Globally Unique IDentifier**](https://en.wikipedia.org/wiki/Universally_unique_identifier)


## H

* HAP - Intel ME/IFD: [**High Assurance Platform**](https://en.wikipedia.org/wiki/Intel_Management_Engine)
  - Descriptor strap bit that instructs the Management Engine to halt
  after early platform initialization.
* HBP - Graphics: [**Horizontal Back Porch**](https://en.wikipedia.org/wiki/Horizontal_blanking_interval)
  In the Horizontal blanking interval, this is the blank area past the
  end of the scanline.
* HDA - [**High Definition Audio**](https://en.wikipedia.org/wiki/Intel_High_Definition_Audio)
* HDCP - [**High-bandwidth Digital Content Protection**](https://en.wikipedia.org/wiki/High-bandwidth_Digital_Content_Protection)
* HDD - Hard Disk Drive.
* HDMI - [**High-Definition Multimedia Interface**](https://en.wikipedia.org/wiki/HDMI)
* HDR - [**High Dynamic Range**](https://en.wikipedia.org/wiki/High_dynamic_range)
* HECI - Intel: [**Host Embedded Controller Interface**](https://en.wikipedia.org/wiki/Host_Embedded_Controller_Interface)
  (Replaced by MEI).
* HFP - Graphics: [**Horizontal Front Porch**](https://en.wikipedia.org/wiki/Horizontal_blanking_interval)
  In the Horizontal blanking interval, this is the blank before the
  start of the next scanline.
* HID - [**Human Interface Device**](https://en.wikipedia.org/wiki/Human_interface_device)
* HID - ACPI: Hardware ID - Identifier returned by the `_HID` object to
  match a device to an OS driver.
* HLOS - Qualcomm: High-Level Operating System - The main operating
  system (such as Linux, ChromeOS, or Windows) running after firmware
  handoff.
* HOB - UEFI: Hand-Off Block.
* HPD - Hot-Plug Detect.
* HPET - [**High Precision Event Timer**](https://en.wikipedia.org/wiki/High_Precision_Event_Timer)
* HSP - AMD: Hardware Security Processor.
* HSPHY - USB: USB3 High-Speed PHY.
* HSTI - Hardware Security Test Interface.
* HSW - Intel: Haswell.
* HWID - ChromeOS: Hardware ID - Encoded string identifying a device's
  exact hardware configuration.
* HWM - [**Hardware Monitor**](https://en.wikipedia.org/wiki/Hardware_monitor)
* Hybrid S3 - System Power State: This is where the operating system
  saves the contents of RAM out to the Hard drive, as if preparing to go
  to S4, but then goes into suspend to RAM. This allows the system to
  resume quickly from S3 if the system stays powered, and resume from
  the disk if power is lost.
* HYP - [**Hypervisor**](https://en.wikipedia.org/wiki/Hypervisor).
* Hypertransport - AMD: The
  [**Hypertransport**](https://en.wikipedia.org/wiki/Hypertransport) bus
  is an older (2001-2017) high-speed electrical interconnection protocol
  specification between CPU, Memory, and (occasionally) peripheral
  devices. This was originally called the Lightning Data Transport
  (LDT), which could be seen reflected in various register names.
  Hypertransport was replaced by AMD's Infinity Fabric (IF) on AMD's Zen
  processors.


## I

* I$ - [**Instruction Cache**](https://en.wikipedia.org/wiki/Instruction_cache).
* I2C - [**Inter-Integrated Circuit**](https://en.wikipedia.org/wiki/I%C2%B2C)
  is a bidirectional 2-wire bus for communication generally between
  different ICs on a circuit board.
  * [https://www.esacademy.com/en/library/technical-articles-and-documents/miscellaneous/i2c-bus.html](https://www.esacademy.com/en/library/technical-articles-and-documents/miscellaneous/i2c-bus.html)
* I2S - [**Inter-IC Sound**](https://en.wikipedia.org/wiki/I%C2%B2S)
* I3C - [**I3C**](https://en.wikipedia.org/wiki/I3C_%28bus%29) is not an
  acronym - The follower to I2C (Inter-Integrated Circuit).
  Also known as SenseWire.
* IA - Intel Architecture - a synonym for x86 architecture.
* IA-64 - Intel Itanium 64-bit architecture.
* IAFC - RISC-V: [**RISC-V Base Integer instruction set**](https://en.wikipedia.org/wiki/RISC-V),
  plus atomic instructions, single precision floating point instructions,
  and compressed instructions.
* IBB - Initial Boot Block.
* IBECC - Intel: In-Band ECC - Stores ECC metadata inline in standard
  non-ECC DRAM.
* IBG - Intel: [**Intel Boot Guard**](https://en.wikipedia.org/wiki/Boot_Guard)
  - Hardware-based verified boot feature.
* IBV - [**Independent BIOS Vendor**](https://en.wikipedia.org/wiki/Independent_BIOS_vendor).
* IC - [**Integrated Circuit**](https://en.wikipedia.org/wiki/Integrated_circuit).
* ICL - Intel: [**Ice Lake**](https://en.wikipedia.org/wiki/Ice_Lake).
* IDE - Software: [**Integrated Development Environment**](https://en.wikipedia.org/wiki/Integrated_development_environment).
* IDE - [**Integrated Drive Electronics**](https://en.wikipedia.org/wiki/Integrated_Drive_Electronics) -
  A type of hard drive - Used interchangeably with ATA, though IDE
  describes the drive, and ATA describes the interface. Generally
  replaced by SATA (Though again, SATA describes the interface, not
  actually the drive).
* IDSEL/AD - Initialization Device SELect/Address and Data. Each PCI
  slot has a signal called IDSEL. It is used to differentiate between
  the different slots.
* IDT - [Interrupt Descriptor Table](https://en.wikipedia.org/wiki/Interrupt_descriptor_table)
* IE - Intel: Innovation Engine - Programmable microcontroller and
  firmware region on Intel server/workstation PCHs.
* IF - AMD: [**Infinity Fabric**](https://en.wikipedia.org/wiki/HyperTransport#Infinity_Fabric)
  is a superset of AMD's earlier Hypertransport interconnect.
* IFD - Intel: Intel Flash Descriptor.
* IFWI - Intel: Integrated Firmware Image.
* IGD - Intel: Integrated Graphics Device
* IMAFC - RISC-V: [**RISC-V Base Integer instruction set**](https://en.wikipedia.org/wiki/RISC-V),
  plus integer multiply & divide, atomic instructions, single precision
  floating point instructions, and compressed instructions.
* IMC - AMD: Integrated micro-controller - An 8051 microcontroller built
  into some AMD FCHs (Fusion Controller Hubs) and Southbridge chips.
  This never worked well for anything beyond fan control and caused
  numerous issues by reading from the BIOS flash chip, preventing other
  devices from communicating with the flash chip at runtime.
* IMC - Integrated Memory Controller - This is a less usual use of the
  IMC acronym, but seems to be growing somewhat.
* IMEM - Qualcomm: Internal Memory - Small on-chip SRAM used for early
  boot data and inter-subsystem communication.
* IO or I/O - [**Input/Output**](https://en.wikipedia.org/wiki/Input/output).
* IoC - Security: Indicator of Compromise.
* IOC - Intel: I/O Cache.
* IOE - Intel: I/O Expander.
* IOAPIC - [**I/O Advanced Programmable Interrupt Controller**](https://en.wikipedia.org/wiki/Intel_APIC_Architecture#I/O_APIC)
* IOHC - AMD: I/O Hub Controller.
* IOM - Intel: I/O Manager.
* IOMMU - [**I/O Memory Management Unit**](https://en.wikipedia.org/wiki/Input%E2%80%93output_memory_management_unit)
* IOMUX - AMD: The I/O Mux block controls how each GPIO is configured.
* IOSF - Intel: Intel On-chip System Fabric.
* IOVA - I/O Virtual Address - DMA address space translated by an IOMMU.
* IP - [**Intellectual Property**](https://en.wikipedia.org/wiki/Intellectual_property).
* IP - [**Internet Protocol**](https://en.wikipedia.org/wiki/Internet_Protocol).
* IPC - Inter-Processor Communication / [**Inter-Process Communication**](https://en.wikipedia.org/wiki/Inter-process_communication).
* IPI - Inter Processor Interrupt.
* IPMI - [**Intelligent Platform Management Interface**](https://en.wikipedia.org/wiki/Intelligent_Platform_Management_Interface).
* IPU - Intel: Image Processing Unit
* IR - [**Infrared**](https://en.wikipedia.org/wiki/Infrared).
* IRQ - [**Interrupt Request**](https://en.wikipedia.org/wiki/Interrupt_request).
* ISA - [**Instruction set architecture**](https://en.wikipedia.org/wiki/Instruction_set_architecture).
* ISA (bus) - [**Industry standard architecture**](https://en.wikipedia.org/wiki/Industry_Standard_Architecture)
  - 16-bit bus on early x86 computers. Replaced generally by PCI
  (Peripheral Component Interconnect).
* ISDN - [**Integrated Services Digital Network**](https://en.wikipedia.org/wiki/ISDN)
* ISH - AMD PSP: Image Slot Header.
* ISH - Intel: Integrated Sensor Hub - A microcontroller built into the
  processor to help offload data processing from various sensors on a
  mainboard.
* ISP - [**Internet Service Provider**](https://en.wikipedia.org/wiki/Internet_service_provider).
* ISP - [**Image-Signal-Processor**](https://en.wikipedia.org/wiki/Image_processor).
* ISP - [**In-System Programming**](https://en.wikipedia.org/wiki/In-system_programming)
* IVHD - ACPI: I/O Virtualization Hardware Definition.
* IVMD - ACPI: I/O Virtualization Memory Definition.
* IVRS - I/O Virtualization Reporting Structure.
* IWYU - Include What you Use - A tool to help with include file use.


## J

* JEDEC - [**Joint Electron Device Engineering Council**](https://en.wikipedia.org/wiki/JEDEC).
* JSL - Intel: Jasper Lake.
* JTAG - The [**Joint Test Action Group**](https://en.wikipedia.org/wiki/JTAG)
  created a standard for communicating between chips to verify and test
  ICs and PCB designs. The standard was named after the group, and has
  become a standard method of accessing special debug functions on a
  chip allowing for hardware-level debug of both the hardware and
  software.


## K

* KBL - Intel: Kaby Lake.
* Kconfig - **Kernel Configuration** - The configuration system
  originally developed for the Linux kernel, used by coreboot to manage
  build-time options.
* KVM - [**Keyboard Video Mouse**](https://en.wikipedia.org/wiki/KVM_switch).


## L
* L0s - ASPM Power State: Turn off power for one direction of the PCIe
  serial link.
* L1-Cache - The fastest but smallest memory cache on a processor.
  Frequently split into Instruction and Data caches (I-Cache / D-Cache,
  also occasionally abbreviated as i$ and d$).
* L1 - ASPM Power State: The L1 power state shuts the PCIe link off
  completely until triggered to resume by the CLKREQ# signal.
* L2-Cache - The second level of memory cache on a processor, this is a
  larger cache than L1, but takes longer to access. Typically checked
  only after data has not been found in the L1-cache.
* L3-Cache - The Third, and typically final memory cache level on a
  processor. The L3 cache is typically quite a bit larger than the L1 &
  L2 caches, but again takes longer to access, though it's still much
  faster than reading memory. The L3 cache is frequently shared between
  multiple cores on a modern CPU.
* LAN - [**Local Area Network**](https://en.wikipedia.org/wiki/Local_area_network).
* LAPIC - Local APIC.
* LBA - Logical Block Address.
* LCD - Liquid Crystal Display.
* LCAP - PCIe: Link Capabilities.
* LDO - Electronics: [**Low-Dropout Regulator**](https://en.wikipedia.org/wiki/Low-dropout_regulator)
  - Linear voltage regulator that operates with a small input-to-output
  voltage differential.
* LED - [**Light Emitting Diode**](https://en.wikipedia.org/wiki/Light-emitting_diode).
* LF - [**Line Feed**](https://en.wikipedia.org/wiki/Line_Feed) -
  `\n` - The standard Unix EOL (End-of-Line) marker.
* LFP - Intel VBT/Graphics: Local Flat Panel - Built-in display panel
  (such as LVDS or eDP).
* LGTM - Looks Good To Me.
* LLC - [**Last Level Cache**](https://en.wikipedia.org/wiki/Last_Level_Cache).
* LLVM - Initially stood for Low Level Virtual Machine, but now is just
  the name of the compiler and toolchain project, as it has expanded past its original goal.
* LOM - LAN on Motherboard - An Ethernet controller integrated onto the
  mainboard.
* LP5 - LPDDR5.
* LPDDR5 - [**Low-Power DDR 5 SDRAM**](https://en.wikipedia.org/wiki/LPDDR)
* LPC - The [**Low Pin Count**](https://web.archive.org/web/20140804094712/http://www.intel.com/design/chipsets/industry/25128901.pdf)
  bus was a replacement for the ISA bus, created by serializing a number
  of parallel signals to get rid of those connections.
* LPM - USB: Link Power Management.
* LPT - Line Print Terminal, Local Print Terminal, or Line Printer -
  The [**Parallel Port**](https://en.wikipedia.org/wiki/Parallel_port).
* LRU - [**Least Recently Used**](https://en.wikipedia.org/wiki/Least_Recently_Used) -
  a rule used in operating systems that utilises a paging system. LRU
  selects a page to be paged out if it has been used less recently than
  any other page. This may be applied to a cache system as well.
* LSB - [**Least Significant Bit**](https://en.wikipedia.org/wiki/Least_Significant_Bit).
* LTE - Telecommunication: [**Long-Term Evolution**](https://en.wikipedia.org/wiki/LTE_%28telecommunication%29)
* LVDS - [**Low-Voltage Differential Signaling**](https://en.wikipedia.org/wiki/Low-voltage_differential_signaling).
* LZMA - [**Lempel–Ziv–Markov chain algorithm**](https://en.wikipedia.org/wiki/Lempel%E2%80%93Ziv%E2%80%93Markov_chain_algorithm)

## M

* M.2 - An interface specification for small peripheral cards.
  [https://en.wikipedia.org/wiki/M.2](https://en.wikipedia.org/wiki/M.2)
* MAC Address - Media Access Control Address.
* MADT - ACPI Table: Multiple APIC Description Table (signature `APIC`)
  - Describes system interrupt controllers and processors.
* MAFS - (eSPI) Master Attached Flash Sharing: Flash components are
  attached to the controller device and may be accessed by the
  peripheral devices through the eSPI flash access channel.
* MBP - Intel UEFI: ME-to-BIOS Payload.
* MBR - Master Boot Record.
* MCA - [**Machine Check Architecture**](https://en.wikipedia.org/wiki/Machine_Check_Architecture)
* MCFG - ACPI Table: PCI Express Memory Mapped
  Configuration space table.
* MCHBAR - Intel: Memory Controller Hub Base Address Register - MMIO
  base address for host bridge and memory controller registers.
* MCR - Machine Check Registers.
* MCTP - [**Management Component Transport Protocol**](https://en.wikipedia.org/wiki/Management_Component_Transport_Protocol)
* MCU - Memory Control Unit.
* MCU - [**MicroController Unit**](https://en.wikipedia.org/wiki/Microcontroller)
* MCUPM - MediaTek: MCUPM is a hardware module which is used for MCUSYS
  Power Management. MCUPM firmware (mcupm.bin) is loaded into MCUPM
  SRAM at system initialization.
* MDFIO - Intel: Multi-Die Fabric IO.
* MDN - AMD: Mendocino.
* mDP - Mini DisplayPort connector.
* MDSS - Qualcomm: Mobile Display SubSystem - Display controller and
  interface subsystem (MDP, DSI, eDP).
* ME - Intel: Management Engine.
* MEI - Intel: ME Interface (Previously known as HECI).
* Memory training - the process of finding the best speeds, voltages,
  and delays for system memory.
* MHU - Arm: Message Handling Unit.
* MIPI - The [**Mobile Industry Processor Interface**](https://en.wikipedia.org/wiki/MIPI_Alliance)
  Alliance has developed a number of different specifications for mobile
  devices. The Camera Serial Interface (CSI) is a widely used interface
  that has made its way into laptops.
* MIPS - Millions of Instructions per Second.
* MIPS (processor) - Microprocessor without Interlocked Pipelined
  Stages.
* MKBP - Matrix Keyboard Protocol.
* MKHI - Intel ME/CSE: Manageability and Kernel Host Interface - Host-
  to-ME/CSE command protocol transported over HECI/MEI.
* MM - UEFI PI: Management Mode (as in Standalone MM) - An isolated
  privileged execution environment for firmware services.
* MMC - [**MultiMedia Card**](https://en.wikipedia.org/wiki/MultiMediaCard)
* MMIO - [**Memory Mapped I/O**](https://en.wikipedia.org/wiki/MMIO)
  allows peripherals' memory or registers to be accessed directly
  through the memory bus. When the memory bus size was very small, this
  was initially done by hiding any memory at that address, effectively
  wasting that memory. In modern systems, that memory is typically
  moved to the end of the physical memory space, freeing a 'hole' to map
  devices into.
* MMU - Memory Management Unit.
* MMX - Officially, not an acronym, trademarked by Intel. Unofficially,
  Matrix Math eXtension.
* MND - Qualcomm: M/N:D counter - Fractional clock divider registers
  used with a Root Clock Generator (RCG).
* MODEM - Modulator-Demodulator.
* Modern Standby - Microsoft's name for the S0iX states.
* MOP - Macro-Operation.
* MOS - Metal-Oxide-Silicon.
* MOT - DisplayPort AUX: Middle of Transaction - Flag set on
  I2C-over-AUX messages before the final message of a transaction.
* MP - Production Timeline: Mass Production.
* MPIO - AMD: Multi-Protocol Input/Output - Configurable high-speed I/O
  subsystem handling PCIe, SATA, and other links.
* MPU - Memory Protection Unit.
* MPTable - The Intel [**MultiProcessor specification**](https://en.wikipedia.org/wiki/MultiProcessor_Specification)
  is a hardware compatibility guide for machine hardware designers and
  OS software writers to produce SMP-capable machines and OSes in a
  vendor-independent manner. Version 1.1 of the spec was released in
  1994, and the 1.4 version was released in 1995. This has been
  generally superseded by the ACPI tables.
* MRC - Intel: [**Memory Reference Code**](https://en.wikipedia.org/wiki/Memory_Reference_Code).
* MSB - Most Significant Bit.
* MSI - Message Signaled Interrupt.
* MSR - [**Model-Specific Register**](https://en.wikipedia.org/wiki/Model-specific_register).
* MTS or MT/s - MegaTransfers per second.
* MTL - Intel: Meteor Lake.
* MTL - Arm: MHU Transport Layer.
* MTRR - [**Memory Type and Range Register**](https://en.wikipedia.org/wiki/MTRR)
  allows to set the cache behaviour on memory access in x86. Basically,
  it tells the CPU how to cache certain ranges of memory (e.g.
  write-through, write-combining, write-back...). Memory ranges are
  specified over physical address ranges. In Linux, they are visible
  over `/proc/mtrr` and they can be modified there. For further
  information, see the [**Linux documentation**](https://www.kernel.org/doc/html/v5.19/x86/pat.html).
* MXM - PCIe: [**Mobile PCI Express Module**](https://en.wikipedia.org/wiki/Mobile_PCI_Express_Module)


## N

* Nack - Negative Acknowledgement.
* NB - North Bridge.
* NBCI - Nvidia: NoteBook Common Interface.
* NBIO - AMD: Northbridge I/O - Subsystem housing PCIe root complexes,
  IOMMU, and internal I/O bridges.
* NC - GPIOs: No Connect.
* NDA - [**Non-Disclosure Agreement**](https://en.wikipedia.org/wiki/Non-disclosure_agreement).
* NEM - Intel CAR: No-Eviction Mode - CPU cache mode used for
  Cache-As-RAM before DRAM initialization.
* NF - GPIOs: Native Function - GPIOs frequently have multiple different
  functions, one of which is defined as the default, or Native function.
* NFC - [**Near Field Communication**](https://en.wikipedia.org/wiki/Near-field_communication)
* NGFF - [**Next Generation Form Factor**](https://en.wikipedia.org/wiki/M.2) -
  The original name for M.2.
* NHLT - ACPI Table - Non-HDA Link Table.
* NIC - Network Interface Card.
* NMI - [**Non-maskable interrupt**](https://en.wikipedia.org/wiki/Non-maskable_interrupt).
* NRI - Native RamInit
* Nonce - Cryptography: [**Number used once**](https://en.wikipedia.org/wiki/Cryptographic_nonce)
* NOP - No Operation.
* NOR - Flash memory: [**NOR (NOT-OR) flash**](https://en.wikipedia.org/wiki/Flash_memory)
  - Non-volatile memory supporting random-access reads, commonly used to
  store system firmware over SPI (SPI-NOR).
* NPU - [**Neural Processing Unit**](https://en.wikipedia.org/wiki/Neural_processing_unit)
  - Accelerator designed for AI/machine learning workloads.
* NTFS - New Technology File System.
* NUC - Intel: [**Next Unit of Computing**](https://en.wikipedia.org/wiki/Next_Unit_of_Computing)
  - Small-form-factor PC product line.
* NUMA - [**Non-Uniform Memory Access**](https://en.wikipedia.org/wiki/Non-uniform_memory_access).
* NVMe - [**Non-Volatile Memory Express**](https://en.wikipedia.org/wiki/Non-Volatile_Memory_Express) -
  An SSD interface that allows access to the flash memory through a
  PCIe bus.
* NVPCF - Nvidia Platform and Control Framework.
* NVRAM - [**Non-Volatile Random Access Memory**](https://en.wikipedia.org/wiki/Non-volatile_random-access_memory) -
  Memory that retains its data when power is removed. Often used to
  store firmware settings. (CMOS RAM is a specific type of NVRAM).
* NVS - ACPI: Non-Volatile Sleeping - Memory region preserved across
  sleep states (e.g., S3) and shared between firmware and ACPI AML.
* NVVDD - Nvidia Power: Core voltage.
* NX - [**No Execute**](https://en.wikipedia.org/wiki/No_Execute).


## O

* OCP - [**Open Compute Project**](https://en.wikipedia.org/wiki/Open_Compute_Project).
* ODH - GPIOs: Open Drain High - High is driven to the reference
  voltage, low is a high-impedance state.
* ODL - GPIOs: [**Open Drain Low**](https://en.wikipedia.org/wiki/Open_drain_output) -
  Low is driven to ground, High is a high-impedance state.
* ODM - [**Original Design Manufacturer**](https://en.wikipedia.org/wiki/Original_design_manufacturer)
* ODT - Memory: [**On-Die Termination**](https://en.wikipedia.org/wiki/On-die_termination)
  - Termination resistance integrated inside DRAM chips to improve
  signal integrity.
* OEM - [**Original Equipment Manufacturer**](https://en.wikipedia.org/wiki/Original_equipment_manufacturer)
* OHCI - USB: [**Open Host Controller Interface**](https://en.wikipedia.org/wiki/Host_Controller_Interface_%28USB%29)
  - non-proprietary USB Host controller for USB 1.1 (May also refer to
  the open host controller for IEEE 1394, but this is less common).
* OOBE - Out Of the Box Experience.
* OpenSIL - AMD: Open Source Silicon Initialization Library
* OPP - Arm: Operating Performance Points.
* OS - [**Operating System**](https://en.wikipedia.org/wiki/Operating_system).
* OSPM - ACPI: [**Operating System-directed configuration and Power Management**](https://en.wikipedia.org/wiki/ACPI)
  - The OS subsystem that interprets ACPI tables and methods.
* OTA - Over the Air.
* OTG - USB: [**On-The-Go**](https://en.wikipedia.org/wiki/USB_On-The-Go)
* OTP - One Time Programmable.


## P

* P-state - **Processor Performance State** - ACPI-defined states (Px)
  that allow the OS to control CPU frequency and voltage for performance
  scaling.
* P2SB - Intel PCH: Primary to Sideband Bridge - PCI device providing
  access to PCH internal sideband registers (such as GPIO and PSF).
* PAE - physical address extension.
* PAL - Programmable Array Logic.
* PAM - Intel: Programmable Attribute Map - This is the legacy BIOS
  region from 0xC0000 to 0xFFFFF.
* PAT - [**Page Attribute Table**](https://en.wikipedia.org/wiki/Page_attribute_table)
  This can be used independently or in combination with MTRR to setup
  memory type access ranges. Allows more finely-grained control than
  MTRR. Compared to MTRR, which sets memory types by physical address
  ranges, PAT sets them at Page level.
* PAT - Intel: [**Performance Acceleration Technology**](https://en.wikipedia.org/wiki/Performance_acceleration_technology)
* PATA - Parallel Advanced Technology Attachment - A renaming of ATA
  after SATA became the standard.
* PAVP - [**Intel: Protected Audio-Video Path**](https://en.wikipedia.org/wiki/Intel_GMA#Protected_Audio_Video_Path)
* PC - Personal Computer.
* PC AT - Personal Computer Advanced Technology.
* PC100 - An SDRAM specification for a 100MHz memory bus.
* PCB - Printed Circuit Board.
* PCCT - ACPI Table: Platform Communication Channel Table.
* PCD - UEFI: Platform Configuration Database.
* PCH - Intel: [**Platform Controller Hub**](https://en.wikipedia.org/wiki/Platform_Controller_Hub)
* PCI - [**Peripheral Component Interconnect**](https://en.wikipedia.org/wiki/Peripheral_Component_Interconnect)
  - Replaced generally by PCIe (PCI Express).
* PCI Configuration Space - The [**PCI Config space**](https://en.wikipedia.org/wiki/PCI_Configuration_Space)
  is an [address space](https://en.wikipedia.org/wiki/Address_space) for
  all PCI devices. Originally, this address space was accessed through
  an index/data pair by writing the address that you wanted to
  read/write into the I/O address 0xCF8, then reading or writing I/O
  Address 0xCFC. This has been updated to an MMIO method which increases
  each PCI function's configuration space from 256 bytes to 4K.
* PCIe - [**PCI Express**](https://en.wikipedia.org/wiki/Pci_express)
* PCIR - PCI: PCI Data Structure - The four-byte signature (`PCIR`) and
  header describing a PCI Option ROM image.
* PCMCIA - [**Personal Computer Memory Card International Association**](https://en.wikipedia.org/wiki/Personal_Computer_Memory_Card_International_Association).
* PCO - AMD: [**Picasso**](https://en.wikichip.org/wiki/amd/cores/picasso)
* PCR - TPM: Platform Configuration Register.
* PD - GPIOs: Pull-Down - Drives the pin to ground through a resistor.
  The resistor allows the pin to be set to the reference voltage as
  needed.
* PD - USB: [**Power Delivery**](https://en.wikipedia.org/wiki/USB_hardware#USB_Power_Delivery) -
  This is a specification for communicating power needs and
  availability between two devices, typically over USB type C.
* PECI - Intel: [**Platform Environment Control Interface**](https://en.wikipedia.org/wiki/Platform_Environment_Control_Interface)
  - Single-wire interface used by a BMC or EC to read CPU thermal and
  management data.
* PEG - PCIe Graphics - A (typically) x16 PCIe slot connected to the CPU
  for higher graphics bandwidth and lower latency.
* PEI - UEFI: Pre-EFI Initialization.
* PEIM - UEFI: PEI Module.
* PEP - Windows/ACPI: Power Engine Plug-in - OS interface used for
  Modern Standby power management on Intel and AMD platforms.
* PERST - PCIe: Fundamental Reset (`PERST#`) - Sideband signal that
  holds PCIe devices in reset until power and reference clocks
  stabilize.
* PEXVDD - Nvidia Power: PCI Express Voltage.
* PHX - AMD: Phoenix SoC.
* PHY - [**PHYsical layer**](https://en.wikipedia.org/wiki/PHY) - The
  hardware that implements the send/receive functionality of a
  communication protocol.
* PI - Platform Initialization.
* PIC - [**Programmable Interrupt Controller**](https://en.wikipedia.org/wiki/Programmable_interrupt_controller)
* PII - [**Personally Identifiable Information**](https://en.wikipedia.org/wiki/Personal_data)
* PIO - [**Programmed I/O**](https://en.wikipedia.org/wiki/Programmed_input%E2%80%93output)
* PIR - PCI Interrupt Router.
* PIR Table - The [**PCI Interrupt Routing Table**](https://web.archive.org/web/20080206072638/https://www.microsoft.com/whdc/archive/pciirq.mspx)
  was a Microsoft specification that allowed windows to determine how
  each PCI slot was wired to the interrupt router.
* PIRQ - PCI IRQ.
* PIT - Generally refers to the 8253/8254 [**Programmable Interval Timer**](https://en.wikipedia.org/wiki/Programmable_interval_timer).
* PL1 - Intel Power: Power Limit 1 (Long term power limit)
* PL2 - Intel Power: Power Limit 2 (Short term power limit)
* PL4 - Intel Power: Power Limit 4 (Peak power limit)
* PLCC - [**Plastic leaded chip carrier**](https://en.wikipedia.org/wiki/Plastic_leaded_chip_carrier)
* PLD - ACPI: Physical Location of Device - Returned by the `_PLD`
  object to describe the physical position of a port or device on the
  chassis.
* PLDR - ACPI/PCIe: Platform-Level Device Reset - Reset mechanism
  invoked through ACPI power resources to reset a device (such as Wi-Fi)
  without rebooting the platform.
* PLL - [**Phase-Locked Loop**](https://en.wikipedia.org/wiki/Phase-locked_loop)
* PLTRST - Platform Reset (`PLTRST#`) - Mainboard reset signal driven by
  the PCH/southbridge to reset platform devices.
* PM - Platform Management
* PM - Power Management - Control of power usage in components/system.
* PMC - Intel: Power Management Controller.
* PMIC - Power Management IC (Pronounced "P-mick").
* PMIO - Port-Mapped I/O.
* PMP - RISC-V: Physical Memory Protection - Hardware mechanism
  enforcing read/write/execute permissions on physical memory ranges.
* PMU - [**Power Management Unit**](https://en.wikipedia.org/wiki/Power_Management_Unit).
* PNP - [**Plug and Play**](https://en.wikipedia.org/wiki/Plug_and_play).
* PON - Qualcomm PMIC: Power-On peripheral - Manages power-on/reset
  triggers, power-button handling, and reset-reason logging.
* PoP - Point-of-Presence.
* POR - Plan of Record
* POR - [**Power On Reset**](https://en.wikipedia.org/wiki/Power-on_reset).
* Port80 - The [**I/O port 0x80**](https://en.wikipedia.org/wiki/Power-on_self-test#Progress_and_error_reporting)
  is the address for BIOS writes to update diagnostic information during
  the boot process.
* POST - [**Power-On Self Test**](https://en.wikipedia.org/wiki/Power-on_self-test)
* POTS - [**Plain Old Telephone Service**](https://en.wikipedia.org/wiki/Plain_old_telephone_service)
* PPI - UEFI: PEIM-to-PEIM Interface.
* PPID - Qualcomm SPMI: Peripheral ID - 12-bit identifier combining the
  4-bit Slave ID (SID) and 8-bit peripheral base address in the SPMI
  PMIC arbiter.
* PPR - Processor Programming Reference.
* PPT - AMD: Package Power Tracking.
* PROM - Programmable Read Only Memory.
* Proto - Production Timeline: The first initial production to test key
  concepts.
* PSCI - Arm: Power State Coordination Interface - Standard firmware
  interface for CPU power management (CPU on/off, suspend, system reset)
  typically provided by TF-A BL31.
* PSE - Page Size Extension.
* PSF - Intel: Primary Sideband Fabric.
* PSP - AMD: Platform Security Processor.
* PSPP - AMD: PCIe Speed Power Policy.
* PSR - Intel: Platform Service Record.
* PSR - Graphics: Panel Self-Refresh - This is a power-savings feature
  specified in eDP.
* PTE - [**Page Table Entry**](https://en.wikipedia.org/wiki/Page_table#Page_table_entry)
* PTL - Intel: [**Panther Lake**](https://en.wikipedia.org/wiki/Panther_Lake_(microprocessor))
* PTT - Intel: Platform Trust Technology - Intel's firmware based TPM.
* PU - GPIOs: Pull-Up - Drives the pin to reference voltage through a
  resistor. The resistor allows the signal to still be set to ground
  when needed.
* PVT - Production Timeline: Production Validation Test.
* PWM - Pulse Width Modulation.
* PWROK - [**Power OK**](https://en.wikipedia.org/wiki/Power_good_signal)
  - Signal indicating that platform voltage rails have stabilized.
* PXE - Pre-boot Execution Environment.


## Q

* QMP - Qualcomm: Qualcomm Multi-protocol PHY - High-speed SerDes PHY
  for PCIe, USB3, and DisplayPort.
* QMP - Qualcomm: Qualcomm Messaging Protocol - Mailbox protocol to
  the Always-On Subsystem.
* QOS - Quality of Service.
* QSPI - Quad Serial Peripheral Interface
* QTEE - Qualcomm Trusted Execution Environment
* QUP - Qualcomm: Qualcomm Universal Peripheral - Configurable serial
  engine block (QUPv3 is version 3) supporting I2C, SPI, and UART.

## R

* RAID - redundant array of inexpensive disks - as opposed to SLED -
  single large expensive disk.
* RAM - [**Random Access Memory**](https://en.wikipedia.org/wiki/Random-access_memory).
* RAMID - Boards that have soldered-down memory (no DIMMs) can have
  various different sizes, speeds, and brands of memory chips attached.
  Because there is no SPD (for cost savings), the memory needs to be
  identified in a different manner. The simplest of these is done using
  a set of 3 or 4 GPIOs to allow 8 to 16 different memory chips to be
  used.
* RAPL - Running Average Power Limit.
* RCB - PCIe: Read Completion Boundary - Sets the address alignment on
  which a read request may be serviced with multiple completions.
* RCBA - Intel PCH: Root Complex Base Address - MMIO region containing
  chipset configuration registers on legacy Intel ICH/PCH platforms.
* RCG - Qualcomm: Root Clock Generator - Programmable clock source block
  driving branch clocks across Qualcomm SoCs.
* RCS - [**Revision control system**](https://en.wikipedia.org/wiki/Revision_Control_System)
* RDIMM - Memory: [**Registered Dual In-line Memory Module**](https://en.wikipedia.org/wiki/Registered_memory)
  - Server DIMM that buffers command and address signals through a
  register.
* Real mode - The original 20-bit addressing mode of the 8086 & 8088
  computers, allowing the system to access 1MiB of memory through a
  Segment:Offset index pair. In 2022, this is still the mode that
  x86-64 processors are in at the reset vector!
* RDMA - [**Remote Direct Memory Access**](https://en.wikipedia.org/wiki/Remote_Direct_Memory_Access)
  is a concept whereby two or more computers communicate via DMA
  directly from main memory of one system to the main memory of another.
* REUT - Intel: Robust Electrical Unified Testing - Memory controller
  hardware engine used to run pattern tests during DRAM training.
* RFC - Request for Comment.
* RFI - [**Radio-Frequency Interference**](https://en.wikipedia.org/wiki/Electromagnetic_interference)
* RGB - Red, Green, Blue.
* RISC - Reduced Instruction Set Computer.
* RMA - Return Merchandise Authorization.
* RMRR - Intel VT-d / ACPI: Reserved Memory Region Reporting - A DMAR
  structure describing memory regions reserved for hardware DMA.
* RO - Read Only.
* ROM - Read Only Memory.
* RoT - Root of Trust.
* RPL - Intel: [**Raptor Lake**](https://en.wikipedia.org/wiki/Raptor_Lake)
* RPP - Intel: Raptor Point PCH.
* RRG - AMD (ATI): Register Reference Guide.
* RSDP - Root System Description Pointer.
* RSDT - ACPI Table: Root System Description Table - 32-bit ACPI table
  pointing to other system description tables (superseded by XSDT).
* RTC - Real Time Clock.
* RTD3 - Power State: Runtime D3.
* RTFM - Read the Fucking (or others like 'Fine' or 'Friendly' if you
  don't enjoy cursing) Manual.
* RTOS - Real-Time Operating System.
* RVP - Intel: Reference Validation Platform.
* RW - Read / Write.
* RX - Receive.


## S

* S-states - ACPI System Power States: [**Sleep states**](https://uefi.org/specs/ACPI/6.4/16_Waking_and_Sleeping/sleeping-states.html)
* S0 - ACPI System Power State: Fully running.
* S0 - S5 - ACPI System power states level 0 - 5, with each higher
  numbered power state being (theoretically) lower power than the
  previous, and (again theoretically) taking longer to get back to a
  fully running system than the previous.
* S0iX - **S0 Low Power Idle** - Low-power states (e.g., S0i1, S0i3)
  entered while the system remains in the ACPI S0 state, enabling faster
  resume times than S3. Often associated with Microsoft's "Modern
  Standby".
* S1 - ACPI System Power State: Standby - This isn't used much anymore,
  but it used to put the Processor into a powered, but idle state, power
  down any drives, and turn off the display. This would wake up almost
  instantly because no processor context was lost in this state.
* S2 - ACPI System Power State: Lower power than S1, Higher power than
  S3. This state was never well defined or widely implemented.
* S3 - ACPI System Power State: Suspend to RAM - A low-power state where
  the processor context is copied to the system Memory, then the
  processor and all peripherals are powered off. On wake, or resume,
  the system starts to boot normally, then switches to restore the
  memory registers to the previous settings, restore the processor
  context from memory, and jump back to the operating system to pick up
  where it left off.
* S4 - ACPI System Power State: Suspend to Disk. The processor context
  and all the contents of memory are copied to the hard drive. This is
  typically fully handled by the operating system, so resume is a normal
  boot through all of the firmware, then the OS restores the original
  contents of memory. Any critical processor state is restored.
* S5 - ACPI System Power State: System is "completely powered off", but
  still has power going to the board.
* SA - Intel: [**System Agent**](https://en.wikipedia.org/wiki/Uncore) -
  Uncore portion of an Intel processor housing the memory controller,
  PCIe root complex, and display engine.
* SAFS - (eSPI) Slave Attached Flash Sharing: Flash is attached to the
  peripheral device. Only valid for server platforms.
* SAGV - Intel: System Agent Geyserville. The original internal name
  for the feature eventually released as Speedstep which controls the
  processor voltage and frequencies.
* SAI - Intel: Security Attributes of Initiator - Hardware
  access-control policy defining which agents may read or write a
  register.
* SAR - The [**Specific Absorption Rate**](https://en.wikipedia.org/wiki/Specific_absorption_rate)
  is the measurement for the amount of Radio Frequency (RF) energy
  absorbed by the body in units of Watts per Kilogram. This may be built
  into coreboot as a table.
* SAS - [**Serial Attached SCSI**](https://en.wikipedia.org/wiki/Serial_Attached_SCSI)
  - A serialized version of SCSI used mostly
  for high performance hard drives and tape drives.
* SATA - [**Serial Advanced Technology Attachment**](https://en.wikipedia.org/wiki/Serial_Advanced_Technology_Attachment).
* SB - [**South Bridge**](https://en.wikipedia.org/wiki/South_Bridge).
* SB-RMI - AMD: Sideband Remote Management Interface.
* SB-TSI - SideBand Temperature Sensor Interface.
* SBA - [**SideBand Addressing**](https://en.wikipedia.org/wiki/Sideband_addressing).
* SBI - SideBand Interface.
* SBOM - Software Bill of Materials.
* SCI - System Control Interrupt.
* SCP - Arm: System Control Processor.
* SCP - Network Protocol: Secure Copy.
* SCSI - Small Computer System Interface - A high-bandwidth
  communication interface for peripherals. This is a very old interface
  that has seen numerous updates and is still used today, primarily in
  SAS (Serial Attached SCSI). The initial version is now often referred
  to as Parallel SCSI.
* SD - [**Secure Digital**](https://en.wikipedia.org/wiki/SD_card) card.
* SDAM - Qualcomm PMIC: Shared Direct Access Memory - Persistent PMIC
  RAM blocks used to exchange state (such as reboot reasons and USB-PD
  data) across resets and subsystems.
* SDHCI - SD Host Controller Interface.
* SDRAM - Synchronous DRAM.
* SDLE - AMD: Stardust Dynamic Load Emulator.
* SDXI - SNIA: Smart Data Accelerator Interface - Standardized
  memory-to-memory DMA and data-movement engine specification.
* SECRAM - QEMU/Arm: Secure RAM - Fixed-address secure memory region
  used on QEMU AArch64.
* SEEP - Serial EEPROM (Electrically Erasable Programmable Read-Only
  Memory).
* SEV - AMD: Secure Encrypted Virtualization.
* SF - Snoop Filter.
* SFF - [**Small Form Factor**](https://en.wikipedia.org/wiki/Small_form_factor_%28desktop_and_motherboard%29).
* Shadow RAM - RAM which content is copied from ROM residing at the same
  address for speedup purposes.
* Shim - A small piece of code whose only purpose is to act as an
  interface to load another piece of code.
* SHRM - Qualcomm: Shared Resource Manager.
* SIMD - Single Instruction, Multiple Data.
* SIMM - Single Inline Memory Module.
* SIPI - Startup Inter Processor Interrupt.
* SIO - [**Super I/O**](https://en.wikipedia.org/wiki/Super_I/O)
* SKL - Intel: Skylake.
* SKU - Stock Keeping Unit.
* SLIT - ACPI Table: System Locality Distance Information Table.
* SMART - [**Self-Monitoring Analysis And Reporting Technology**](https://en.wikipedia.org/wiki/Self-Monitoring,_Analysis_and_Reporting_Technology)
* SMBIOS - [**System Management BIOS**](https://en.wikipedia.org/wiki/System_Management_BIOS)
* SMBus -  [**System Management Bus**](https://en.wikipedia.org/wiki/System_Management_Bus)
  * [https://www.smbus.org/](https://web.archive.org/web/20260913174353/https://www.smbus.org/)
* SMC - Arm: Secure Monitor Call - Instruction used to trap from the
  non-secure world into EL3 secure monitor firmware (such as TF-A).
* SME - AMD: Secure Memory Encryption.
* SMI - System management interrupt.
* SMM - [**System management mode**](https://en.wikipedia.org/wiki/System_Management_Mode)
* SMMSTORE - coreboot: [**System Management Mode Store**](https://doc.coreboot.org/drivers/smmstore.html)
* SMMU - Arm: [**System Memory Management Unit**](https://en.wikipedia.org/wiki/Input%E2%80%93output_memory_management_unit)
  - Arm's IOMMU architecture.
* SMN - AMD: System Management Network.
* SMP - [**Symmetric Multiprocessing**](https://en.wikipedia.org/wiki/Symmetric_multiprocessing).
* SMRAM - System Management RAM.
* SMT - Simultaneous Multithreading.
* SMT - Surface Mount.
* SMT - Symmetric Multithreading.
* SNP - AMD: Secure Nested Paging.
* SMU - AMD: System Management Unit.
* SO-DIMM - Small Outline Dual In-Line Memory Module.
* SoC - System on a Chip.
* SOCCP - Qualcomm: SoC Control Processor - Dedicated microcontroller
  handling SoC control-plane tasks such as USB-C and battery charging.
* SOIC - [**Small-Outline Integrated Circuit**](https://en.wikipedia.org/wiki/Small-outline_integrated_circuit)
* SPCR - ACPI Table: Serial Port Console Redirection Table.
* SPD - [**Serial Presence Detect**](https://en.wikipedia.org/wiki/Serial_presence_detect)
* SPDX - [**Software Package Data Exchange**](https://en.wikipedia.org/wiki/Software_Package_Data_Exchange)
  - Standard format for declaring software and documentation licenses.
* SPI - [**Serial Peripheral Interface**](https://en.wikipedia.org/wiki/Serial_Peripheral_Interface)
* SPL - AMD: Security Patch Level.
* SPM - MediaTek: System Power Manager.
* SPMI - MIPI: System Power Management Interface.
* SPR - Sapphire Rapids.
* SRAM - [**Static Random Access Memory**](https://en.wikipedia.org/wiki/Static_random-access_memory).
* SRAT - ACPI Table: System Resource Affinity Table.
* SSD - [**Solid State Drive.**](https://en.wikipedia.org/wiki/Solid-state_drive)
* SSDT - Secondary System Description Table - ACPI table.
* SSE - [**Streaming SIMD Extensions.**](https://en.wikipedia.org/wiki/Streaming_SIMD_Extensions)
* SSH - Network Protocol: [**Secure Shell.**](https://en.wikipedia.org/wiki/Secure_Shell)
* SSI - **Server System Infrastructure**.
* SSI-CEB - Physical board format: [**SSI Compact Electronics Bay**](https://en.wikipedia.org/wiki/SSI_CEB)
* SSI-EEB - Physical board format: [**SSI Enterprise Electronics Bay**](https://en.wikipedia.org/wiki/SSI_CEB)
  is a wider version of ATX with different standoff placement.
* SSI-MEB - Physical board format: [**SSI Midrange Electronics Bay**](https://en.wikipedia.org/wiki/SSI_CEB)
* SSI-TEB - Physical board format: [**SSI Thin Electronics Bay**](https://en.wikipedia.org/wiki/SSI_CEB)
* SSP - [**Speech Signal Processor**](https://en.wikipedia.org/wiki/Speech_processing)
* SSPHY - USB: USB3 Super-Speed PHY.
* STAPM - AMD: Skin Temperature Aware Power Management.
* STB - AMD: Smart Trace Buffer.
* STG - **System-Top-Group** - Used internally by some vendors (e.g.,
  MediaTek) to refer to a collection of subsystems within an SoC.
* SuperIO - The [**Super I/O**](https://en.wikipedia.org/wiki/Super_I/O)
  (SIO) device provides a system with any of a number of different
  peripherals. Most common are: A PS/2 Keyboard and mouse port, LPT
  Ports, UARTS, Watchdog Timers, Floppy drive Controllers, GPIOs, or any
  of a number of various other devices.
* SVC - Arm: **Supervisor Call**.
* SVI2/3 - Serial VID (Voltage Identification) Interface 2.0 / 3.0.
* SWCM - Intel: Software Connection Manager.


## T

* TBT - Thunderbolt.
* TBT - Intel: Turbo Boost Technology.
* tBUF - I2C: The bus free time between a STOP and START condition.
* TCC - Intel: Thermal Control Circuit.
* TCG - **Trusted Computing Group** - The industry standards body
  responsible for defining specifications for the TPM and related trust
  technologies.
* TCP - Transmission Control Protocol.
* TCPC - Type C Port Controller.
* TCSS - Intel: Type C SubSystem.
* TDMA - Time-Division Multiple Access.
* TDP - [**Thermal Design Power**](https://en.wikipedia.org/wiki/Thermal_design_power)
* TEE - [**Trusted Execution Environment**](https://en.wikipedia.org/wiki/Trusted_execution_environment)
* TF-A - Arm: Trusted Firmware-A - Reference secure-world firmware
  implementation for Arm Cortex-A and Neoverse processors.
* TFTP - Network Protocol: Trivial File Transfer Protocol.
* TGL - Intel: Tiger Lake.
* THC - Touch Host Controller.
* Ti50 - Google: The next generation GSC (Google Security chip) on
  ChromeOS devices after Cr50.
* TLA - Tektronix Logic Analyzer.
* TLA - Three Letter Acronym.
* TLB - [**Translation Lookaside Buffer**](https://en.wikipedia.org/wiki/Translation_lookaside_buffer)
* TLMM - Qualcomm: Top-Level Mode Multiplexer - GPIO and pin-muxing
  controller block on Qualcomm SoCs.
* TME - Intel: Total Memory Encryption.
* TME - Qualcomm: Trust Management Engine.
* TOCTOU - Time-Of-Check to Time-Of-Use.
* TOLUD - Top of Low Usable DRAM - Highest physical address of usable
  DRAM below 4 GiB.
* TOLUM - Top of Low Usable Memory.
* ToM - Top of Memory.
* TOUUD - Top of Upper Usable DRAM - Highest physical address of usable
  DRAM above 4 GiB.
* TPM - Trusted Platform Module.
* TS - TimeStamp.
* TSC - [**Time Stamp Counter**](https://en.wikipedia.org/wiki/Time_Stamp_Counter)
* TSEG - TOM (Top of Memory) Segment.
* TSN - Time-Sensitive Networking.
* TSR - Temperature Sensor.
* TWAIN - Technology without an interesting name.
* TX - Transmit.
* TXE - Intel: Trusted eXecution Engine.
* TXT - Intel: [**Trusted Execution Technology**](https://en.wikipedia.org/wiki/Trusted_Execution_Technology)
  - Hardware-based dynamic root of trust for measured launch.
* TZ - Arm: [**TrustZone**](https://en.wikipedia.org/wiki/ARM_architecture_family#Security_extensions)
  - Hardware-enforced isolation between secure and non-secure worlds.


## U

* UART - [**Universal asynchronous receiver-transmitter**](https://en.wikipedia.org/wiki/Universal_asynchronous_receiver-transmitter) -
  A hardware device for asynchronous serial communication that
  converts parallel data to serial data for transmission and vice versa.
  This is a fundamental component in electronics that handles
  communication between devices, commonly used for debugging,
  device-to-device communication, and connecting to external
  peripherals.
* UBM - Universal Backplane Management - Specification for discovering
  and managing server storage backplane topologies (PCIe/NVMe/SAS/SATA).
* UC - **UnCacheable** - A memory type setting in MTRR/PAT that
  indicates memory that should not be cached by the CPU, typically used
  for memory-mapped I/O or other special memory regions where caching
  would be inappropriate or could cause problems.
* uCode - [**Microcode**](https://en.wikipedia.org/wiki/Microcode) -
  Low-level firmware that controls the operation of a processor's
  internal circuitry, often used to fix bugs or add features to
  processors after they are manufactured.
* UDK - UEFI: **UEFI Development Kit** - A development environment for
  creating UEFI applications and drivers, providing tools, libraries,
  and documentation for UEFI development.

* UDP - User Datagram Protocol.

* UDMA - ATA: [**Ultra DMA**](https://en.wikipedia.org/wiki/UDMA) - The
  fastest transfer mode for ATA Hard Drives.
* UEFI - Unified Extensible Firmware Interface.
* UFC - User Facing Camera.
* UFP - USB: Upstream Facing Port.
* UFS - Universal Flash storage.
* UFSC - ChromeOS CBI: Unified Firmware and Second-source Config - CBI
  field encoding board hardware options for `fw_config`.
* UHCI - USB: [**Universal Host Controller Interface**](https://en.wikipedia.org/wiki/Host_controller_interface_%28USB%2C_Firewire%29#UHCI)
  - Intel proprietary USB 1.x Host controller.
* UMA - Unified Memory Architecture.
* UMI - AMD: [**Unified Media Interface**](https://en.wikipedia.org/wiki/Unified_Media_Interface)
* Unreal mode - Real mode running in a way that allows it to access the
  entire 4GiB of the 32-bit address space - Also known as Big real mode
  or Flat mode.
* UPD - Updatable Product Data.
* UPS - Uninterruptible Power Supply.
* USART - Universal Synchronous/Asynchronous Receiver/Transmitter.
* USB - Universal Serial Bus.
* USF - Intel: Universal Scalable Firmware.


## V

* VBIOS - **Video BIOS** - The firmware that initializes and controls
  the graphics hardware in a computer system. This is the firmware that
  runs on the graphics card or integrated graphics processor to handle
  low-level graphics operations and provide basic video functionality
  before the operating system's graphics drivers take over.
* VBNV - **Vboot Non-Volatile storage** - A storage area used by Chrome
  OS's vboot system to store persistent data across system reboots. This
  is a specific implementation used in Chrome OS devices to store
  important system state information that needs to persist even when the
  system is powered off.
* VBOOT / vboot - **Google Verified Boot** - The secure boot process used
  by Google, primarily on ChromeOS devices, to verify the integrity of
  the firmware and OS.
* VB2 - coreboot/ChromeOS: [**vboot2**](https://chromium.googlesource.com/chromiumos/platform/vboot_reference/+/HEAD/firmware/README) -
  The second version of Google's verified boot library
* VBT - [**Video BIOS Table**](https://web.archive.org/web/20260618094341/https://www.kernel.org/doc/html/latest/gpu/i915.html#video-bios-table-vbt)
* VDDQ - Memory/Power: The supply voltage for the DQ/DQS (data and data
  strobe) signals of DRAM chips (for example, 1.5 V on DDR3, 1.35 V on
  DDR3L, 1.2 V on DDR4, 1.1 V on DDR5, or 0.5 V on LPDDR5). The DQ/DQS
  signals are used for actual data transfer between the memory
  controller and the DRAM chips.
* VESA - [**Video Electronics Standards Association**](https://en.wikipedia.org/wiki/Video_Electronics_Standards_Association) -
  An organization that develops and maintains display and display
  interface standards for the computer industry. This organization is
  best known for developing standards like VGA (Video Graphics Array),
  DisplayPort, and other display-related specifications that are widely
  used in computer graphics and display technology.
* VFCT - AMD ACPI Table: VBIOS Fetch Table - Exposes the graphics Option
  ROM / VBIOS image to the OS.
* VGA - [**Video Graphics Array**](https://en.wikipedia.org/wiki/Video_Graphics_Array) -
  A display standard for a video interface introduced by IBM in 1987
  that was widely used in x86 PCs from the late 1980s through the 1990s,
  and its legacy support is still present in modern systems through VGA
  ports or adapters.
* VID - **Vendor Identifier**.
* VID - AMD: [**Voltage Identifier**](https://en.wikipedia.org/wiki/Voltage_Identification) -
  A value used to indicate the voltage requested by or supplied to an
  AMD component.
* VLB - [**VESA Local Bus**](https://en.wikipedia.org/wiki/VESA_Local_Bus) -
  A 32-bit computer bus standard that was primarily used for video
  cards in the early 1990s, designed to provide faster access to system
  memory than the ISA bus. This was a historical bus standard that was
  popular in the early 1990s for video cards, but was eventually
  replaced by PCI. It was designed to provide faster access to system
  memory by directly connecting to the CPU's memory bus.
* VMX - Intel: **Virtual Machine Extensions** - Intel's hardware
  virtualization technology that provides CPU-level support for running
  multiple operating systems simultaneously on a single processor.
* VOIP - [**Voice over IP**](https://en.wikipedia.org/wiki/Voice_over_IP) -
  A technology that allows voice communications and multimedia
  sessions to be transmitted over Internet Protocol (IP) networks, such
  as the Internet.
* Voodoo mode - a silly name for Big Real mode.
* VPD - **Vital Product Data** - Used to store essential product
  information and configuration data in a computer system's firmware.
* VPN - **Virtual Private Network** - A secure network connection that
  creates an encrypted tunnel between a device and a remote server,
  allowing secure data transmission over public networks.
* VPU - Intel: **Versatile Processor Unit** - A specialized processing
  unit in Intel processors designed for handling specific workloads and
  tasks, similar to other specialized processing units like NPUs (Neural
  Processing Units) or GPUs (Graphics Processing Units).
* VR - **Voltage Regulator** - A device that maintains a constant output
  voltage regardless of changes in input voltage or load conditions.
  This is a fundamental component in computer systems that helps
  maintain stable power delivery to various components, ensuring
  reliable operation.
* VRAM - **Video Random Access Memory** - A specialized type of memory
  used to store image data for display on a computer screen, commonly
  found on graphics cards and integrated graphics processors.
* VREF - Memory/Power: Reference voltage for the input lines of a chip
  that determines the voltage level at which the threshold between a
  logical 1 and a logical 0 occurs. Usually 1/2 VDDQ.
* VRM - **Voltage Regulator Module** - A module that provides the
  correct voltage to a microprocessor or other component by converting
  the main system voltage to the required voltage level.
* VSCC - Intel SPI: Vendor Specific Component Capabilities - SPI flash
  register and descriptor table defining flash erase opcodes and sizes
  for hardware sequencing.
* VT-d - Intel: **Virtualization Technology for Directed I/O** - Intel's
  hardware virtualization feature that provides I/O device
  virtualization and DMA protection for virtual machines. This
  technology allows virtual machines to directly access physical I/O
  devices while maintaining isolation and security through
  hardware-enforced memory protection and DMA remapping.
* VTT - Memory/Power: **Tracking Termination Voltage** - A voltage
  reference used in memory systems for proper signal termination and
  impedance matching. This voltage is particularly important in memory
  systems as it helps maintain signal integrity by providing the correct
  termination voltage for data lines. It's typically half of the main
  memory voltage (VDDQ) and is used to properly terminate memory bus
  signals.
* vUART - **Virtual UART**.


## W

* WAN - [**Wide Area Network**](https://en.wikipedia.org/wiki/Wide_area_network)
  - A telecommunications network that extends over a large geographic
  area, typically connecting multiple local area networks (LANs)
  together.
* WB - Cache Policy: [**Write-Back**](https://en.wikipedia.org/wiki/Cache_%28computing%29)
  - A cache policy where writes are initially stored only in the cache
  and written back to memory later, improving performance but requiring
  cache coherency mechanisms.
* WC - Cache Policy: [**Write-Combining**](https://en.wikipedia.org/wiki/Cache_%28computing%29)
  - A cache policy where multiple write operations to the same cache
  line are buffered and combined before being written to memory, which
  can improve performance by reducing the number of memory bus
  transactions.
* WCAM - **World-facing Camera** - A camera on a device that is not
  intended to be used as a webcam, but instead to film scenes away from
  the user. For clamshell devices, this may be on the keyboard panel for
  devices that open 360 degrees, or on the outside of the cover. For
  tablets, it's on the side away from the screen.
* WCL - Intel: [**Wildcat Lake**](https://en.wikipedia.org/wiki/Panther_Lake_%28microprocessor%29#Wildcat_Lake).
* WDT - [**WatchDog Timer**](https://en.wikipedia.org/wiki/Watchdog_timer) -
  A hardware timer that automatically resets a computer system if it
  becomes unresponsive or hangs, helping to recover from system
  failures.
* WFC - **World Facing Camera** - see WCAM.
* WLAN - **Wireless Local Area Network** - A wireless computer network
  that links two or more devices using wireless communication to form a
  local area network within a limited area such as a home, school,
  computer laboratory, or office building.
* WO - **Write-only** - A register that can only be written to, not read
  from. This is a common hardware register access mode where the
  register can only be modified by writing to it, but its current value
  cannot be read back. This is often used for registers that trigger
  actions when written to, where reading the value back would not be
  meaningful or could cause side effects.
* WOL - [**Wake-on-LAN**](https://en.wikipedia.org/wiki/Wake-on-LAN) - A
  networking standard that allows a computer to be turned on remotely by
  sending a special network packet (magic packet) to its network
  interface.
* WP - Cache policy: [**Write-Protect**](https://en.wikipedia.org/wiki/Cache_%28computing%29)
  - A cache policy that prevents modification of cached data, which can
  be useful for protecting critical system data or read-only memory
  regions.
* WPT - Intel: **Wildcat Point** - PCH for Broadwell.
* WT - Cache Policy: [**Write Through**](https://en.wikipedia.org/wiki/Cache_%28computing%29)
  - A cache policy where any write operation is immediately propagated
  to both the cache and the underlying memory, ensuring data consistency
  but potentially at the cost of performance since every write must
  complete both operations.
* WWAN - Telecommunication: **Wireless WAN** - A wireless wide area
  network that provides wireless broadband access over a large
  geographic area, typically using cellular networks like 4G or 5G.


## X

* x64 - Another name for [**x86-64**](https://en.wikipedia.org/wiki/X86-64)
  or AMD64. This is the 64-bit extension to the x86 architecture, which
  was originally developed by AMD and is now widely used in modern
  processors from both AMD and Intel. It allows x86 processors to run in
  64-bit mode, providing access to larger amounts of memory and
  additional CPU features.
* x86 - [**x86**](https://en.wikipedia.org/wiki/X86) Originally referred
  to any device compatible with the 8088/8086 architectures, this now
  typically means compatibility with the 80386 32-bit instruction set
  (also referred to as IA-32).
* x86-64 - The 64-bit extension to the x86 architecture. Also known as
  [**AMD64**](https://en.wikipedia.org/wiki/X86-64) as it was developed
  by AMD. Long-mode refers to when the processor is running in the
  64-bit mode.
* XBAR - AMD: Abbreviation for **crossbar**, their command packet switch
  which manages data flow between different components within their
  processors and System-on-Chips (SoCs).
* XHCI - USB: [**Extensible Host Controller Interface**](https://en.wikipedia.org/wiki/Extensible_Host_Controller_Interface)
  - USB Host controller supporting 1.x, 2.0, and 3.x devices.
* XPU - Qualcomm: External Protection Unit - TrustZone access-control
  firewall protecting memory regions and hardware registers.
* XSDT - ACPI Table: Extended System Description Table - 64-bit ACPI
  table pointing to other system description tables (replaces RSDT).
* XS-PHY - MediaTek: eXtended SuperSpeed PHY - USB physical layer
  controller on MediaTek SoCs.


## Y

* YCC - Color Space: [**YCbCr**](https://en.wikipedia.org/wiki/YCbCr) -
  This is a color space format commonly used in video and digital
  imaging where Y represents the luma (brightness) component, and Cb and
  Cr represent the blue-difference and red-difference chroma components
  respectively.

## Z

* ZIF - **Zero Insertion Force** - A type of chip socket that allows a
  chip to be inserted and removed without applying any force, using a
  lever or other mechanism to secure the chip in place. This is
  particularly important for protecting delicate CPU pins and ensuring
  safe installation/removal of processors in computer systems.


## References:
* [AMD Glossary of terms](https://www.amd.com/system/files/documents/glossary-of-terms-20220505-for-web.pdf)
