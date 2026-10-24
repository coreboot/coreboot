# SPDX-License-Identifier: GPL-2.0-only

turin_fabric_opensil ?= src/vendorcode/amd/opensil/turin_poc/opensil

ifneq ($(wildcard $(turin_fabric_opensil)/Include/xPrfFabricAcpi.h),)
tests-y += turin-numa-1p-test turin-numa-2p-test
turin-numa-1p-test-srcs += tests/soc/amd/turin_poc/numa-test.c src/soc/amd/turin_poc/numa.c
turin-numa-1p-test-srcs += src/acpi/acpi.c src/acpi/acpi_apic.c
turin-numa-1p-test-srcs += src/device/device_util.c
turin-numa-1p-test-mocks += check_acpi_tables_write_limit
turin-numa-1p-test-cflags += -Isrc/soc/amd/turin_poc/include -Isrc/soc/amd/common/block/include
turin-numa-1p-test-cflags += -I$(turin_fabric_opensil)/Include
turin-numa-1p-test-cflags += -Wno-address-of-packed-member
turin-numa-1p-test-config += CONFIG_MAX_SOCKET=1 CONFIG_MAX_CPUS=384
turin-numa-1p-test-config += CONFIG_TURIN_MAX_NUMA_DOMAINS=64 CONFIG_TURIN_MAX_MEMORY_RANGES=1024
$(call copy-test,turin-numa-1p-test,turin-numa-2p-test)
turin-numa-2p-test-config := CONFIG_MAX_SOCKET=2 CONFIG_MAX_CPUS=768
turin-numa-2p-test-config += CONFIG_TURIN_MAX_NUMA_DOMAINS=64 CONFIG_TURIN_MAX_MEMORY_RANGES=1024
endif

ifneq ($(wildcard $(turin_fabric_opensil)/Include/xPrfFabric.h),)
tests-y += turin-fabric-1p-test turin-fabric-2p-test

turin-fabric-1p-test-srcs += tests/soc/amd/turin_poc/fabric-test.c
turin-fabric-1p-test-srcs += src/soc/amd/turin_poc/fabric.c
turin-fabric-1p-test-srcs += src/soc/amd/common/block/root_complex/root_complex.c
turin-fabric-1p-test-srcs += src/device/device_util.c tests/stubs/die.c
turin-fabric-1p-test-cflags += -Isrc/soc/amd/turin_poc/include
turin-fabric-1p-test-cflags += -Isrc/soc/amd/common/block/include
turin-fabric-1p-test-cflags += -I$(turin_fabric_opensil)/Include
turin-fabric-1p-test-cflags += -D_MSC_EXTENSIONS=0 -Wno-unknown-pragmas
turin-fabric-1p-test-config += CONFIG_MAX_SOCKET=1 CONFIG_ECAM_MMCONF_BUS_NUMBER=256
turin-fabric-1p-test-config += CONFIG_ECAM_MMCONF_LENGTH=0x10000000

$(call copy-test,turin-fabric-1p-test,turin-fabric-2p-test)
turin-fabric-2p-test-config := CONFIG_MAX_SOCKET=2 CONFIG_ECAM_MMCONF_BUS_NUMBER=512
turin-fabric-2p-test-config += CONFIG_ECAM_MMCONF_LENGTH=0x20000000

tests-y += turin-fabric-2p-single-segment-test
$(call copy-test,turin-fabric-2p-test,turin-fabric-2p-single-segment-test)
turin-fabric-2p-single-segment-test-config := CONFIG_MAX_SOCKET=2
turin-fabric-2p-single-segment-test-config += CONFIG_ECAM_MMCONF_BUS_NUMBER=256
turin-fabric-2p-single-segment-test-config += CONFIG_ECAM_MMCONF_LENGTH=0x10000000
endif

tests-y += turin-io-test turin-smm-io-test

turin-io-test-srcs += tests/soc/amd/turin_poc/io-test.c
turin-io-test-srcs += src/soc/amd/common/block/smn/smn.c
turin-io-test-srcs += src/soc/amd/common/block/root_complex/root_complex.c
turin-io-test-srcs += src/soc/amd/common/block/root_complex/non_pci_resources.c
turin-io-test-srcs += src/soc/amd/common/block/psp/psp_gen2_mmio.c
turin-io-test-srcs += src/soc/amd/turin_poc/root_complex.c
turin-io-test-srcs += src/soc/amd/turin_poc/domain.c
turin-io-test-srcs += src/device/device_util.c tests/stubs/die.c
turin-io-test-cflags += -Isrc/soc/amd/turin_poc/include
turin-io-test-cflags += -Isrc/soc/amd/common/block/include
turin-io-test-cflags += -include tests/soc/amd/turin_poc/include/mock-pci.h
turin-io-test-config += CONFIG_MAX_SOCKET=2 CONFIG_ECAM_MMCONF_BUS_NUMBER=512
turin-io-test-config += CONFIG_ECAM_MMCONF_LENGTH=0x20000000
turin-io-test-mocks += resource_range_idx

$(call copy-test,turin-io-test,turin-smm-io-test)
turin-smm-io-test-stage := smm
turin-smm-io-test-srcs := $(filter-out src/soc/amd/turin_poc/domain.c \
	src/device/device_util.c \
	src/soc/amd/common/block/root_complex/root_complex.c \
	src/soc/amd/common/block/root_complex/non_pci_resources.c,$(turin-smm-io-test-srcs))

# Build CPU tests only when the openSIL submodule provides Include/xPrfCpu.h;
# skip them otherwise.
ifneq ($(wildcard $(turin_fabric_opensil)/Include/xPrfCpu.h),)
tests-y += turin-cpu-1p-test turin-cpu-2p-test
turin-cpu-1p-test-srcs += tests/soc/amd/turin_poc/cpu-test.c src/soc/amd/turin_poc/cpu.c
turin-cpu-1p-test-srcs += src/soc/amd/common/block/cpu/cpu.c
turin-cpu-1p-test-srcs += src/soc/amd/common/block/acpi/cpu_power_state.c
turin-cpu-1p-test-srcs += src/acpi/acpi_apic.c src/acpi/acpigen.c
turin-cpu-1p-test-srcs += src/device/device_util.c src/device/device_const.c
turin-cpu-1p-test-mocks += get_cpu_count_from_cpuid get_threads_per_core
turin-cpu-1p-test-cflags += -Isrc/soc/amd/turin_poc/include -Isrc/soc/amd/common/block/include -I$(turin_fabric_opensil)/Include
turin-cpu-1p-test-cflags += -include tests/soc/amd/turin_poc/include/mock-msr.h
turin-cpu-1p-test-config += CONFIG_SOC_AMD_COMMON_BLOCK_CPU_COUNT_FROM_TOPOLOGY=1
turin-cpu-1p-test-config += CONFIG_MAX_SOCKET=1 CONFIG_MAX_CPUS=384
turin-cpu-1p-test-config += CONFIG_ACPI_COMMON_MADT_LAPIC=1 CONFIG_ACPI_COMMON_MADT_IOAPIC=0
turin-cpu-1p-test-config += CONFIG_X2APIC_ONLY=1 CONFIG_XAPIC_ONLY=0
turin-cpu-1p-test-config += CONFIG_ACPI_SSDT_PSD_INDEPENDENT=1
turin-cpu-1p-test-config += CONFIG_SOC_AMD_COMMON_BLOCK_ACPI_CPPC=0
turin-cpu-1p-test-config += CONFIG_ACPI_CPU_STRING=\"C%03X\"
$(call copy-test,turin-cpu-1p-test,turin-cpu-2p-test)
turin-cpu-2p-test-config := $(filter-out CONFIG_MAX_SOCKET=% CONFIG_MAX_CPUS=%, \
	$(turin-cpu-1p-test-config)) CONFIG_MAX_SOCKET=2 CONFIG_MAX_CPUS=768
endif

tests-y += turin-root-acpi-test
turin-root-acpi-test-srcs += tests/soc/amd/turin_poc/root-acpi-test.c
turin-root-acpi-test-srcs += src/soc/amd/turin_poc/root_acpi.c src/acpi/acpigen.c
turin-root-acpi-test-srcs += src/acpi/acpigen_pci_root_resource_producer.c
turin-root-acpi-test-srcs += src/device/device_util.c
turin-root-acpi-test-srcs += tests/stubs/console.c tests/stubs/die.c
turin-root-acpi-test-cflags += -Isrc/soc/amd/turin_poc/include
turin-root-acpi-test-cflags += -Isrc/soc/amd/common/block/include

tests-y += turin-ivrs-1p-test turin-ivrs-2p-test
turin-ivrs-1p-test-srcs += tests/soc/amd/turin_poc/ivrs-test.c
turin-ivrs-1p-test-srcs += src/soc/amd/turin_poc/ivrs.c src/soc/amd/common/block/acpi/ivrs.c
turin-ivrs-1p-test-srcs += src/acpi/acpi.c src/soc/amd/common/block/acpi/madt.c
turin-ivrs-1p-test-mocks += acpi_create_madt_ioapic_from_hw
turin-ivrs-1p-test-mocks += check_acpi_tables_write_limit
turin-ivrs-1p-test-cflags += -Isrc/soc/amd/turin_poc/include -Isrc/soc/amd/common/block/include
turin-ivrs-1p-test-cflags += -include tests/soc/amd/common/include/mock-amd-hardware.h
turin-ivrs-1p-test-cflags += -Wno-address-of-packed-member
turin-ivrs-1p-test-config += CONFIG_MAX_SOCKET=1 CONFIG_SOC_AMD_COMMON_BLOCK_EMMC=0
turin-ivrs-1p-test-config += CONFIG_ARCH_RAMSTAGE_X86_32=0 CONFIG_ARCH_RAMSTAGE_X86_64=1
$(call copy-test,turin-ivrs-1p-test,turin-ivrs-2p-test)
turin-ivrs-2p-test-config := CONFIG_MAX_SOCKET=2 CONFIG_SOC_AMD_COMMON_BLOCK_EMMC=0
turin-ivrs-2p-test-config += CONFIG_ARCH_RAMSTAGE_X86_32=0 CONFIG_ARCH_RAMSTAGE_X86_64=1

turin-ivrs-1p-test-config += CONFIG_SOC_AMD_COMMON_BLOCK_ACPI_IVRS_MULTI_DOMAIN=1

turin-ivrs-2p-test-config += CONFIG_SOC_AMD_COMMON_BLOCK_ACPI_IVRS_MULTI_DOMAIN=1

ifneq ($(wildcard $(turin_fabric_opensil)/xUSL/FCH/FchMultiFch-api.h),)
tests-y += turin-socket-gpio-test
turin-socket-gpio-test-srcs += tests/soc/amd/turin_poc/socket-gpio-test.c
turin-socket-gpio-test-srcs += src/soc/amd/turin_poc/socket_gpio.c
turin-socket-gpio-test-srcs += src/vendorcode/amd/opensil/turin_poc/fch.c tests/stubs/console.c
turin-socket-gpio-test-cflags += -Isrc/soc/amd/turin_poc/include
turin-socket-gpio-test-cflags += -Isrc/soc/amd/common/block/include
turin-socket-gpio-test-cflags += -I$(turin_fabric_opensil)/Include
turin-socket-gpio-test-cflags += -I$(turin_fabric_opensil)/xUSL
turin-socket-gpio-test-cflags += -include tests/soc/amd/turin_poc/include/mock-gpio-mmio.h
turin-socket-gpio-test-config += CONFIG_MAX_SOCKET=2
endif
