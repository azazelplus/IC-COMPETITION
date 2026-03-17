TOOLCHAIN_PREFIX ?= $(shell if printf '#include <stdint.h>\n' | riscv64-unknown-elf-gcc -march=rv32e -mabi=ilp32e -E - >/dev/null 2>&1; then echo riscv64-unknown-elf-; else echo riscv64-linux-gnu-; fi)
CROSS_COMPILE ?= ccache $(TOOLCHAIN_PREFIX)
COMMON_CFLAGS := -fno-pic -mcmodel=medany -mstrict-align
COMMON_CFLAGS += -march=rv32e -mabi=ilp32e  # overwrite

ASFLAGS       += $(COMMON_CFLAGS) -O0

CFLAGS        += $(COMMON_CFLAGS) -static
CFLAGS    += -fdata-sections -ffunction-sections

LDFLAGS       += -melf32lriscv
LDFLAGS       += --gc-sections

IC_AM_HOME ?= $(AM_HOME)
AM_HOME := $(IC_AM_HOME)
IC_HOME ?= $(abspath $(IC_AM_HOME)/..)
PROCESSOR_HOME := $(IC_HOME)/processor
REFC_HOME := $(IC_HOME)/refc
DIFFTEST_REF_SO := $(REFC_HOME)/build/refc-ref.so
VERILATOR_SIM_OUTPUT_PATH := $(PROCESSOR_HOME)/build/verilator

AM_SRCS := $(patsubst $(IC_AM_HOME)/am/src/%,%,\
           $(shell find $(IC_AM_HOME)/am/src/ysyxsoc -type f \( -name "*.c" -o -name "*.S" \)))

LDSCRIPTS += $(IC_AM_HOME)/scripts/soclinker.ld

MAINARGS_MAX_LEN = 64
MAINARGS_PLACEHOLDER = the_insert-arg_rule_in_Makefile_will_insert_mainargs_here
CFLAGS += -DMAINARGS_MAX_LEN=$(MAINARGS_MAX_LEN) -DMAINARGS_PLACEHOLDER=$(MAINARGS_PLACEHOLDER)

image: image-dep
	@$(OBJDUMP) -d $(IMAGE).elf > $(IMAGE).txt
	@echo + OBJCOPY "->" $(IMAGE_REL).bin
	@$(OBJCOPY) -S --set-section-flags .bss=alloc,contents -O binary $(IMAGE).elf $(IMAGE).bin

insert-arg: image
	@python $(IC_AM_HOME)/tools/insert-arg.py $(IMAGE).bin $(MAINARGS_MAX_LEN) $(MAINARGS_PLACEHOLDER) "$(mainargs)"

run: image
	@$(MAKE) -C $(REFC_HOME) ref-so
	@$(MAKE) -C $(PROCESSOR_HOME) verilator-sim \
		VERILATOR_SIM_IMAGE=$(IMAGE).bin \
		VERILATOR_SIM_REF_SO=$(DIFFTEST_REF_SO) \
		VERILATOR_SIM_OUTPUT_PATH=$(VERILATOR_SIM_OUTPUT_PATH)

.PHONY: insert-arg image run