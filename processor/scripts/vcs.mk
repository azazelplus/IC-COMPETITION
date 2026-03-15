VCS ?= vcs
VCS_BUILD_DIR ?= $(BUILD_DIR)/vcs
VCS_GEN_DIR ?= $(VCS_BUILD_DIR)/generate
VCS_SBT_TARGET_DIR ?= $(VCS_BUILD_DIR)/target
VCS_SBT_FLAG = "set target := file(\"$(VCS_SBT_TARGET_DIR)\")"

VCS_CSRC_DIR ?= $(ROOT_DIR)/vcs/csrc
VCS_CSRC :=
VCS_CSRC += $(VCS_CSRC_DIR)/dpi.c
VCS_CSRC += $(VCS_CSRC_DIR)/memory.c
VCS_CSRC += $(VCS_CSRC_DIR)/state.c

VCS_VSRC_DIR ?= $(ROOT_DIR)/vcs/vsrc
VCS_VSRC =
VCS_VSRC += $(VCS_VSRC_DIR)/harness.sv
VCS_FILELIST ?= $(VCS_GEN_DIR)/filelist.f
VCS_FILELIST_VSRC = $$(awk '/^[[:space:]]*$$/ { next } { print "$(VCS_GEN_DIR)/" $$0 }' $(VCS_FILELIST))

SIMV ?= simv
FW ?= ../../src/main/resources/quicksort.asmbin
TIMEOUT ?= 100000
WAVE ?= none
WAVE_ARGS = $(if $(filter vcd,$(WAVE)),+vcd=1,$(if $(filter fsdb,$(WAVE)),+fsdb=1,))
FSDB_FLAGS = $(if $(filter fsdb,$(WAVE)),+define+FSDB,)
SBT_SIM_ENV ?= CPU_IN_SIMULATION=1

$(VCS_FILELIST): 
	mkdir -p $(VCS_GEN_DIR)
	mkdir -p $(VCS_SBT_TARGET_DIR)
	$(SBT_SIM_ENV) VCS_GEN_DIR=$(VCS_GEN_DIR) sbt $(VCS_SBT_FLAG) "runMain board.vcs.VerilogGenerator"

vcs-gen: $(VCS_FILELIST)

vcs: $(VCS_FILELIST)
	cd $(VCS_BUILD_DIR) && $(VCS) -full64 -sverilog -debug_access+all -kdb -lca \
		+vcs+lic+wait \
		-timescale=1ns/1ps \
		$(FSDB_FLAGS) \
		$(VCS_VSRC) $(VCS_FILELIST_VSRC) $(VCS_CSRC) \
		-o $(SIMV)

vcs-sim: vcs
	cd $(VCS_BUILD_DIR) && ./$(SIMV) +instruction=$(FW) +timeout=$(TIMEOUT) $(WAVE_ARGS) $(SIM_ARGS)

.PHONY: vcs vcs-sim
