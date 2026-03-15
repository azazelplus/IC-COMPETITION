# Static Timing Analysis
STA_DESIGN = Top
STA_SDC_FILE = $(YOSYS_STA_HOME)/scripts/default.sdc
STA_RTL_FILES = $(shell find ./verilog/verilator/ -name "*.v" -o -name "*.sv")
STA_OUTPUT_DIR = $(addprefix $(shell pwd)/,"./build/result")
STA_CLK_FREQ_MHZ ?= 5000
STA_CLK_PORT_NAME ?= clock

sta: verilator
	mkdir -p $(STA_OUTPUT_DIR)
	@$(MAKE) -C $(YOSYS_STA_HOME) sta \
		DESIGN=$(STA_DESIGN) \
		SDC_FILE=$(STA_SDC_FILE) \
		CLK_FREQ_MHZ=$(STA_CLK_FREQ_MHZ) \
		CLK_PORT_NAME=$(STA_CLK_PORT_NAME) \
		O=$(STA_OUTPUT_DIR) \
		RTL_FILES="$(addprefix $(shell pwd)/,$(STA_RTL_FILES))"

.PHONY: sta
