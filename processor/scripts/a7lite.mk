A7LITE_BUILD_DIR ?= $(BUILD_DIR)/a7lite
A7LITE_GEN_DIR ?= $(A7LITE_BUILD_DIR)/generate

# 烧录的bin路径, 当前是demmo程序quicksort.
A7LITE_BIN ?= quicksort.asmbin

A7LITE_SBT_TARGET_DIR ?= $(A7LITE_BUILD_DIR)/target
A7LITE_SBT_FLAG = "set target := file(\"$(A7LITE_SBT_TARGET_DIR)\")"

# 编译scala, 生成a7lite的Verilog代码到 build/a7lite/generate/
# 传参给sbt: A7LITE_GEN_DIR, A7LITE_BIN
a7lite:
	mkdir -p $(A7LITE_GEN_DIR)
	A7LITE_GEN_DIR=$(A7LITE_GEN_DIR) A7LITE_BIN=$(A7LITE_BIN) sbt $(A7LITE_SBT_FLAG) "runMain board.a7lite.VerilogGenerator"

# *********************************vivado自动化*********************************

bitstream-a7lite: a7lite
	cd vivado/a7lite && vivado -mode batch -source generate_bitstream.tcl
# 
program-a7lite: bitstream-a7lite
	cd vivado/a7lite && vivado -mode batch -source program_device.tcl

