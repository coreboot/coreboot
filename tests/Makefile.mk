# SPDX-License-Identifier: GPL-2.0-only

# Place the build output in one of two places depending on COV, so that code
# built with code coverage never mixes with code built without code coverage.
ifeq ($(COV),1)
testobj := $(obj)/coverage
else
testobj := $(obj)/tests
endif

objutil := $(testobj)/util

include $(top)/tests/Makefile.common

# Enable GDB debug build if requested
GDB_DEBUG ?= 0
ifneq ($(GDB_DEBUG),0)
TEST_CFLAGS += -g -Og
endif

# Enable code coverage if requested
ifeq ($(COV),1)
TEST_CFLAGS += --coverage
TEST_LDFLAGS += --coverage
endif

# Use system cmoka in default, or build from 3rdparty source code if requested
USE_SYSTEM_CMOCKA ?= 1
ifeq ($(USE_SYSTEM_CMOCKA),1)
# Only probe for Cmocka (and possibly warn that it will be built from 3rdparty)
# when the requested goals actually build or run unit tests. Otherwise every
# unrelated 'make' invocation would run the check and print the warning.
cmocka_goals := unit-tests build-unit-tests run-unit-tests \
	junit.xml-unit-tests coverage-init \
	coverage-core-baseline coverage-report
need_cmocka := $(strip \
	$(filter $(cmocka_goals),$(MAKECMDGOALS)) \
	$(filter build-tests/% run-tests/% try-tests/% tests/%,$(MAKECMDGOALS)))
ifneq ($(need_cmocka),)
ifeq ($(shell $(HOSTPKG_CONFIG) --atleast-version=2.0.5 cmocka || echo 1),1)
$(warning No system cmocka >= 2.0.5, build from 3rdparty instead...)
USE_SYSTEM_CMOCKA=0
endif
endif
endif
ifeq ($(USE_SYSTEM_CMOCKA),1)
CMOCKA_SYSTEM_CFLAGS := $(if $(need_cmocka),$(shell $(HOSTPKG_CONFIG) --cflags cmocka))
CMOCKA_SYSTEM_LIBS := $(if $(need_cmocka),$(shell $(HOSTPKG_CONFIG) --libs cmocka),-lcmocka)
TEST_COMMON_DEPENDENCIES := $(TEST_KCONFIG_AUTOCONFIG)
endif

stages := decompressor bootblock romstage smm verstage
stages += ramstage rmodule postcar libagesa

alltests :=
subdirs := tests/arch tests/acpi tests/commonlib tests/console tests/cpu
subdirs += tests/device tests/drivers tests/ec tests/lib
subdirs += tests/mainboard tests/northbridge tests/security tests/soc
subdirs += tests/southbridge tests/superio tests/vendorcode tests/util

define tests-handler
alltests += $(1)$(2)
# The APIC table helpers use the common sorting implementation.
$(if $(filter src/acpi/acpi_apic.c,$($(2)-srcs)), \
	$(eval $(2)-srcs += src/commonlib/sort.c))
$(foreach attribute,$(attributes),
	$(eval $(1)$(2)-$(attribute) += $($(2)-$(attribute))))
$(foreach attribute,$(attributes),
	$(eval $(2)-$(attribute) := ))

# Sanity check for stage attribute value
$(eval $(1)$(2)-stage := $(if $($(1)$(2)-stage),$($(1)$(2)-stage),ramstage))
$(if $(findstring $($(1)$(2)-stage), $(stages)),,
	$(error Wrong $(1)$(2)-stage value $($(1)$(2)-stage). \
		Check your $(dir $(1)$(2))Makefile.mk))
endef

$(call add-special-class, tests)
$(call evaluate_subdirs)

$(foreach test, $(alltests), \
	$(eval $(test)-srcobjs := $(addprefix $(testobj)/$(test)/, \
		$(patsubst %.c,%.o,$(filter src/%,$($(test)-srcs))))) \
	$(eval $(test)-sysobjs := $(addprefix $(testobj)/$(test)/, \
		$(patsubst %.c,%.o,$($(test)-syssrcs)))) \
	$(eval $(test)-objs := $(addprefix $(testobj)/$(test)/, \
		$(patsubst %.c,%.o,$($(test)-srcs)))))
$(foreach test, $(alltests), \
	$(eval $(test)-bin := $(testobj)/$(test)/run))
$(foreach test, $(alltests), \
	$(eval $(call TEST_CC_template,$(test))))

$(foreach test, $(alltests), \
	$(eval all-test-objs += $($(test)-objs)))
$(foreach test, $(alltests), \
	$(eval test-bins += $($(test)-bin)))

DEPENDENCIES += $(addsuffix .d,$(basename $(all-test-objs)))
-include $(DEPENDENCIES)

.PHONY: $(alltests) $(addprefix clean-,$(alltests)) $(addprefix try-,$(alltests))
.PHONY: $(addprefix build-,$(alltests)) $(addprefix run-,$(alltests))
.PHONY: unit-tests build-unit-tests run-unit-tests clean-unit-tests
.PHONY: junit.xml-unit-tests clean-junit.xml-unit-tests

# %g in CMOCKA_XML_FILE will be replaced with "__TEST_NAME__(<test-group-name>)"
# by macro cb_run_group_tests(), which should be used for running tests.
# __TEST_NAME__ contains test name including path e.g. tests_lib_rtc-test
ifeq ($(JUNIT_OUTPUT),y)
$(addprefix run-,$(alltests)): export CMOCKA_MESSAGE_OUTPUT=xml
$(addprefix run-,$(alltests)): export CMOCKA_XML_FILE=$(testobj)/junit-%g.xml
endif

$(addprefix run-,$(alltests)): run-%: $$(%-bin)
ifeq ($(JUNIT_OUTPUT),y)
	rm -f $(testobj)/junit-$(subst /,_,$(patsubst $(testobj)/%/,%,$(dir $^)))\(*\).xml
endif
	rm -f $(testobj)/$(subst /,_,$^).failed
	-$^ || echo failed > $(testobj)/$(subst /,_,$^).failed
ifeq ($(JUNIT_OUTPUT),y)
# cmocka 2.0.x escapes '/' as HTML5 '&sol;', which is invalid XML 1.0.
	for xml in $(testobj)/junit-$(subst /,_,$(patsubst $(testobj)/%/,%,$(dir $^)))\(*\).xml; do \
		if [ -f "$$xml" ]; then \
			sed -e 's/&sol;/\//g' "$$xml" > "$$xml.tmp" && mv "$$xml.tmp" "$$xml"; \
		fi; \
	done
endif

$(addprefix build-,$(alltests)): build-%: $$(%-bin)

$(alltests): run-$$(@)

$(addprefix try-,$(alltests)): try-%: clean-% $(TEST_COMMON_DEPENDENCIES)
	mkdir -p $(testobj)/$*
	echo "<testcase classname='coreboot_build_unit_test' name='$*'>" >> $(testobj)/$*.tmp; \
	$(MAKE) V=$(V) Q=$(Q) COV=$(COV) JUNIT_OUTPUT=y "build-$*" >> $(testobj)/$*.tmp.2 2>&1 \
		&& type="system-out" || type="failure"; \
	if [ $$type = "failure" ]; then \
		echo "<failure type='buildFailed'>" >> $(testobj)/$*.tmp; \
	else \
		echo "<$$type>" >> $(testobj)/$*.tmp; \
	fi; \
	echo '<![CDATA[' >> $(testobj)/$*.tmp; \
	cat $(testobj)/$*.tmp.2 >> $(testobj)/$*.tmp; \
	echo "]]></$$type>" >> $(testobj)/$*.tmp; \
	rm -f $(testobj)/$*.tmp.2; \
	echo "</testcase>" >> $(testobj)/$*.tmp; \
	if [ $$type != 'failure' ]; then \
		$(MAKE) V=$(V) Q=$(Q) COV=$(COV) JUNIT_OUTPUT=y "run-$*"; \
	fi


TESTS_BUILD_XML_FILE := $(testobj)/junit-tests-build.xml

$(TESTS_BUILD_XML_FILE): clean-junit.xml-unit-tests $(addprefix try-,$(alltests))
	mkdir -p $(dir $@)
	echo '<?xml version="1.0" encoding="utf-8"?><testsuite>' > $@
	for tst in $(alltests); do \
		cat $(testobj)/$$tst.tmp >> $@; \
	done
	echo "</testsuite>" >> $@

junit.xml-unit-tests: $(TESTS_BUILD_XML_FILE)

clean-junit.xml-unit-tests:
	rm -f $(TESTS_BUILD_XML_FILE)


# Build a code coverage report by collecting all the gcov files into a single
# report. If COV is not set, this might be a user error, and they're trying
# to generate a coverage report without first having built and run the code
# with code coverage. So absence of COV=1 will be corrected,

LCOV ?= lcov
GENHTML ?= genhtml
COV_CORE_BASELINE ?= 0
COV_HTML ?= 0

LCOV_MAJOR := $(shell $(LCOV) --version 2>/dev/null | \
	sed -n 's/.*version \([0-9]*\).*/\1/p')
ifneq ($(filter-out 0 1,$(LCOV_MAJOR)),)
LCOV_FLAGS := --rc branch_coverage=1 \
	--ignore-errors inconsistent,mismatch,negative,unused,empty
GENHTML_FLAGS := --branch-coverage \
	--ignore-errors inconsistent,corrupt,mismatch,negative,unused,empty
else
LCOV_FLAGS := --rc lcov_branch_coverage=1
GENHTML_FLAGS := --branch-coverage
endif
LCOV_EXCLUDES := --exclude '$(testsrc)/*' --exclude '$(abspath $(testsrc))/*' --exclude 'tests/*' \
	--exclude '*/3rdparty/*' --exclude '/usr/include/*' \
	--exclude '/usr/lib/*'

core_baseline_obj := $(obj)/coverage_core_baseline
core_baseline_dirs := src/acpi src/commonlib src/commonlib/bsd \
	src/commonlib/storage src/console src/device src/lib \
	src/security/memory src/security/vboot
core_baseline_srcs := $(wildcard $(addsuffix /*.c,$(core_baseline_dirs)))
core_baseline_cmocka := $(if $(filter 1,$(USE_SYSTEM_CMOCKA)),\
	$(CMOCKA_SYSTEM_CFLAGS),-I$(cmockasrc)/include)
core_baseline_cflags := $(TEST_CFLAGS) $(core_baseline_cmocka) \
	$(TEST_INCLUDES) -I$(core_baseline_obj) -D__RAMSTAGE__ -D__TEST_SRCOBJ__
core_baseline_lcov_dirs = -d $(testobj) \
	$(if $(filter 1,$(COV_CORE_BASELINE)),-d $(core_baseline_obj))

.PHONY: coverage-init coverage-core-baseline
.PHONY: coverage-report clean-coverage-report

ifeq ($(COV),1)
coverage-core-baseline: $(TEST_KCONFIG_AUTOHEADER)
	mkdir -p $(core_baseline_obj)
	printf '// Generated by tests/Makefile.mk\n#include <%s>\n' \
		"$(notdir $(TEST_KCONFIG_AUTOHEADER))" > $(core_baseline_obj)/config.h
	for srcfile in $(core_baseline_srcs); do \
		objfile="$(core_baseline_obj)/$$(echo "$$srcfile" | tr '/' '_').o"; \
		$(HOSTCC) $(HOSTCFLAGS) $(core_baseline_cflags) \
			-c "$$srcfile" -o "$$objfile" 2>/dev/null || \
			rm -f "$$objfile" "$${objfile%.o}.gcno"; \
	done

coverage-init: $(if $(filter 1,$(COV_CORE_BASELINE)),coverage-core-baseline)
	mkdir -p $(testobj)
	$(LCOV) $(LCOV_FLAGS) -c -i $(core_baseline_lcov_dirs) \
		-o $(testobj)/baseline.info $(LCOV_EXCLUDES)

coverage-report:
	rm -f $(testobj)/run.info
	$(LCOV) $(LCOV_FLAGS) -c -d $(testobj) \
		-o $(testobj)/run.info $(LCOV_EXCLUDES)
	if [ -s $(testobj)/baseline.info ] && [ -s $(testobj)/run.info ]; then \
		$(LCOV) $(LCOV_FLAGS) -a $(testobj)/baseline.info \
			-a $(testobj)/run.info -o $(testobj)/tests.info; \
	elif [ -s $(testobj)/run.info ]; then \
		cp $(testobj)/run.info $(testobj)/tests.info; \
	else \
		cp $(testobj)/baseline.info $(testobj)/tests.info; \
	fi
	cp $(testobj)/tests.info $(testobj)/lcov.info
ifeq ($(COV_HTML),1)
	$(GENHTML) $(GENHTML_FLAGS) -q -o $(testobj)/$(coverage_dir) \
		-t "coreboot unit tests" -s $(testobj)/tests.info
endif

clean-coverage-report:
	rm -Rf $(testobj)/$(coverage_dir) $(core_baseline_obj) \
		$(testobj)/baseline.info $(testobj)/run.info \
		$(testobj)/tests.info $(testobj)/lcov.info
else
coverage-core-baseline coverage-init coverage-report clean-coverage-report:
	$(MAKE) COV=1 COV_CORE_BASELINE=$(COV_CORE_BASELINE) \
		COV_HTML=$(COV_HTML) USE_SYSTEM_CMOCKA=$(USE_SYSTEM_CMOCKA) V=$(V) Q=$(Q) $@
endif

unit-tests: build-unit-tests run-unit-tests

build-unit-tests: $(test-bins)

run-unit-tests: $(alltests)
	if [ `find $(testobj) -name '*.failed' | wc -l` -gt 0 ]; then \
		echo "**********************"; \
		echo "     TESTS FAILED"; \
		echo "**********************"; \
		exit 1; \
	else \
		echo "**********************"; \
		echo "   ALL TESTS PASSED"; \
		echo "**********************"; \
		exit 0; \
	fi

$(addprefix clean-,$(alltests)): clean-%:
	rm -rf $(testobj)/$*

clean-unit-tests:
	rm -rf $(testobj)

list-unit-tests:
	@echo "unit-tests:"
	for t in $(sort $(alltests)); do \
		echo "  $$t"; \
	done

help-unit-tests help::
	@echo  '*** coreboot unit-tests targets ***'
	@echo  '  Use "COV=1 make [target]" to enable code coverage for unit tests'
	@echo  '  Use "GDB_DEBUG=1 make [target]" to build with debug symbols'
	@echo  '  Use "USE_SYSTEM_CMOCKA=0 make [target]" to build Cmocka from source'
	@echo  '  unit-tests            - Run all unit-tests from tests/'
	@echo  '  clean-unit-tests      - Remove unit-tests build artifacts'
	@echo  '  list-unit-tests       - List all unit-tests'
	@echo  '  <unit-test>           - Build and run single unit-test'
	@echo  '  clean-<unit-test>     - Remove single unit-test build artifacts'
	@echo  '  coverage-init         - Capture zero-baseline coverage info'
	@echo  '  coverage-core-baseline - Compile core sources for baseline'
	@echo  '  coverage-report       - Generate a code coverage report'
	@echo  '  clean-coverage-report - Remove the code coverage report'
	@echo
