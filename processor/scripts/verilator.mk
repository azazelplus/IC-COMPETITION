VERILATOR_BUILD_DIR ?= $(BUILD_DIR)/verilator
VERILATOR_GEN_DIR ?= $(VERILATOR_BUILD_DIR)/generate
VERILATOR_OBJ_DIR ?= $(VERILATOR_BUILD_DIR)/obj_dir
VERILATOR_BIN ?= $(VERILATOR_OBJ_DIR)/VTop
VERILATOR_SBT_TARGET_DIR ?= $(VERILATOR_BUILD_DIR)/target
VERILATOR_SBT_FLAG = "set target := file(\"$(VERILATOR_SBT_TARGET_DIR)\")"

VERILATOR_VSRC_LIST = $(VERILATOR_GEN_DIR)/filelist.f
VERILATOR_FILELIST_VSRC = $$(awk '/^[[:space:]]*$$/ { next } { print "$(VERILATOR_GEN_DIR)/" $$0 }' $(VERILATOR_VSRC_LIST))
VERILATOR_VSRC = $(shell find $(VERILATOR_GEN_DIR) -type f \( -name "*.v" -o -name "*.sv" \))
VERILATOR_VINC_DIR += $(VERILATOR_GEN_DIR)
VERILATOR_VINC_DIR += $(VERILATOR_GEN_DIR)/verification
VERILATOR_VINC_DIR += $(VERILATOR_GEN_DIR)/verification/assert
VERILATOR_VINC_DIR += $(VERILATOR_GEN_DIR)/verification/assume
VERILATOR_VINC_DIR += $(VERILATOR_GEN_DIR)/verification/cover

VERILATOR_CINC_DIR = $(ROOT_DIR)/sim/verilator/include $(VERILATOR_OBJ_DIR)
VERILATOR_CSRC_DIR = $(ROOT_DIR)/sim/verilator/src
VERILATOR_CSRC = $(shell find $(VERILATOR_CSRC_DIR) -type f \( -name "*.c" -o -name "*.cpp" \))

VERILATOR_FLAG += 
VERILATOR_FLAG += --trace-fst
VERILATOR_FLAG += --exe
VERILATOR_FLAG += --cc
VERILATOR_FLAG += $(foreach d,$(VERILATOR_VINC_DIR),-I$(d))
ifeq ($(gdb),1)
VERILATOR_FLAG += --CFLAGS "-g -O0 $(foreach d,$(VERILATOR_CINC_DIR),-I$(d))"
VERILATOR_FLAG += --LDFLAGS "-g"
SIM_EXEC_CMD = gdb --args $(VERILATOR_BIN)
else
VERILATOR_FLAG += --CFLAGS "-O3 $(foreach d,$(VERILATOR_CINC_DIR),-I$(d))"
SIM_EXEC_CMD = $(VERILATOR_BIN)
endif
VERILATOR_FLAG += --top-module Top

VERILATOR_SIM_OUTPUT_PATH ?= $(VERILATOR_BUILD_DIR)
VERILATOR_SIM_IMAGE ?= /home/zzj/prj/ic-competition2/alu-tests/build/alutest-riscv32e-ysyxsoc.bin

ifneq ($(VERILATOR_SIM_REF_SO),)
VERILATOR_SIM_ARGS += --diff=$(VERILATOR_SIM_REF_SO)
endif
ifneq ($(VERILATOR_SIM_OUTPUT_PATH),)
VERILATOR_SIM_ARGS += --output=$(VERILATOR_SIM_OUTPUT_PATH)
endif
ifneq ($(VERILATOR_SIM_IMAGE),)
VERILATOR_SIM_ARGS += --image=$(VERILATOR_SIM_IMAGE)
endif

$(VERILATOR_VSRC_LIST):
	mkdir -p $(VERILATOR_SBT_TARGET_DIR)
	VERILATOR_GEN_DIR=$(VERILATOR_GEN_DIR) sbt $(VERILATOR_SBT_FLAG) "runMain board.verilator.VerilogGenerator"

verilator: $(VERILATOR_VSRC_LIST)
	mkdir -p $(VERILATOR_GEN_DIR)
	mkdir -p $(VERILATOR_OBJ_DIR)
	verilator $(VERILATOR_FLAG) $(VERILATOR_CSRC) $(VERILATOR_VSRC) \
		--Mdir $(VERILATOR_OBJ_DIR) -o $(VERILATOR_BIN)
	make -C $(VERILATOR_OBJ_DIR) -f $(VERILATOR_BIN).mk

verilator-sim: verilator
	$(SIM_EXEC_CMD) $(VERILATOR_SIM_ARGS)

.PHONY: verilator verilator-sim verilator-gdb $(VERILATOR_VSRC_LIST)
