CROSS_COMPILE := ccache riscv64-unknown-elf-
COMMON_CFLAGS := -fno-pic -mcmodel=medany -mstrict-align
COMMON_CFLAGS += -march=rv32e_zicsr -mabi=ilp32e  # overwrite

ASFLAGS       += $(COMMON_CFLAGS) -O0

CFLAGS        += $(COMMON_CFLAGS) -static
CFLAGS    += -fdata-sections -ffunction-sections

LDFLAGS       += -melf32lriscv
LDFLAGS       += --gc-sections


AM_SRCS := $(patsubst $(AM_HOME)/am/src/%,%,\
           $(shell find $(AM_HOME)/am/src/ysyxsoc -type f \( -name "*.c" -o -name "*.S" \)))

LDSCRIPTS += $(AM_HOME)/scripts/soclinker.ld

MAINARGS_MAX_LEN = 64
MAINARGS_PLACEHOLDER = the_insert-arg_rule_in_Makefile_will_insert_mainargs_here
CFLAGS += -DMAINARGS_MAX_LEN=$(MAINARGS_MAX_LEN) -DMAINARGS_PLACEHOLDER=$(MAINARGS_PLACEHOLDER)

image: image-dep
	@$(OBJDUMP) -d $(IMAGE).elf > $(IMAGE).txt
	@echo + OBJCOPY "->" $(IMAGE_REL).bin
	@$(OBJCOPY) -S --set-section-flags .bss=alloc,contents -O binary $(IMAGE).elf $(IMAGE).bin

insert-arg: image
	@python $(AM_HOME)/tools/insert-arg.py $(IMAGE).bin $(MAINARGS_MAX_LEN) $(MAINARGS_PLACEHOLDER) "$(mainargs)"

.PHONY: insert-arg image


