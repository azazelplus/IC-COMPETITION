ROOT_DIR := $(abspath $(dir $(lastword $(MAKEFILE_LIST))))
BUILD_DIR := $(ROOT_DIR)/build
OBJ_DIR := $(BUILD_DIR)/obj
BIN := $(BUILD_DIR)/refc-sim
SO := $(BUILD_DIR)/refc-ref.so

CC := gcc
CFLAGS := -O2 -g -std=gnu11 -fPIC -Wall -Wextra -I$(ROOT_DIR)/include
SO_CFLAGS := $(CFLAGS) -DREF_DIFFTEST_SILENT

SRCS := $(shell find $(ROOT_DIR)/src -type f -name '*.c' | sort)
MAIN_SRC := $(ROOT_DIR)/src/main.c
CORE_SRCS := $(filter-out $(MAIN_SRC),$(SRCS))
CORE_OBJS := $(patsubst $(ROOT_DIR)/src/%.c,$(OBJ_DIR)/%.o,$(CORE_SRCS))
SO_OBJS := $(patsubst $(ROOT_DIR)/src/%.c,$(OBJ_DIR)/ref-so/%.o,$(CORE_SRCS))
MAIN_OBJ := $(OBJ_DIR)/main.o

IC_HOME ?= $(abspath $(ROOT_DIR)/..)
IC_AM_HOME ?= $(IC_HOME)/abstract-machine
CPU_TESTS_HOME ?= $(IC_HOME)/cpu-tests
AM_HOME ?= $(IC_AM_HOME)
ARCH ?= riscv32e-ysyxsoc
AM_COMMON_CFLAGS ?= -fno-pic -mcmodel=medany -mstrict-align -march=rv32e -mabi=ilp32e
TEST ?= dummy
TEST_BUILD_DIR := $(BUILD_DIR)/tests/$(TEST)
TEST_MAKEFILE := $(TEST_BUILD_DIR)/Makefile.$(TEST)
TEST_SRC := $(if $(filter $(TEST),mem-test),$(ROOT_DIR)/tests/mem-test.c,$(CPU_TESTS_HOME)/tests/$(TEST).c)
TEST_BIN := $(TEST_BUILD_DIR)/build/$(TEST)-$(ARCH).bin

.PHONY: all clean run ref-so test-bin test-run list-tests prep-test

all: $(BIN) $(SO)

$(OBJ_DIR)/%.o: $(ROOT_DIR)/src/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c -o $@ $<

$(OBJ_DIR)/ref-so/%.o: $(ROOT_DIR)/src/%.c
	@mkdir -p $(dir $@)
	$(CC) $(SO_CFLAGS) -c -o $@ $<

$(BIN): $(CORE_OBJS) $(MAIN_OBJ)
	@mkdir -p $(dir $@)
	$(CC) -o $@ $^

$(SO): $(SO_OBJS)
	@mkdir -p $(dir $@)
	$(CC) -shared -o $@ $^

run: $(BIN)
ifndef IMAGE
	$(error Usage: make run IMAGE=/path/to/program.bin)
endif
	$(BIN) --image=$(IMAGE) --output=$(BUILD_DIR)

ref-so: $(SO)

list-tests:
	@find $(CPU_TESTS_HOME)/tests -maxdepth 1 -name '*.c' -printf '%f\n' | sed 's/\.c$$//' | sort

prep-test: $(TEST_SRC)
	@mkdir -p $(TEST_BUILD_DIR)
	@printf 'IC_HOME = $(IC_HOME)\nIC_AM_HOME = $(IC_AM_HOME)\nAM_HOME = $(IC_AM_HOME)\nCPU_TESTS_HOME = $(CPU_TESTS_HOME)\nINC_PATH += $(CPU_TESTS_HOME)/include\nNAME = $(TEST)\nSRCS = $(TEST_SRC)\ninclude $(IC_AM_HOME)/Makefile\n' > $(TEST_MAKEFILE)

test-bin: prep-test
	$(MAKE) -s -f $(TEST_MAKEFILE) ARCH=$(ARCH) IC_HOME=$(IC_HOME) IC_AM_HOME=$(IC_AM_HOME) AM_HOME=$(IC_AM_HOME) CPU_TESTS_HOME=$(CPU_TESTS_HOME) COMMON_CFLAGS="$(AM_COMMON_CFLAGS)" image
	@echo Built $(TEST_BIN)

test-run: test-bin $(BIN)
	$(BIN) --image=$(TEST_BIN) --output=$(BUILD_DIR)/run-$(TEST)

clean:
	rm -rf $(BUILD_DIR)