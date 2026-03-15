ROOT_DIR ?= $(shell pwd)
BUILD_DIR ?= $(ROOT_DIR)/build

include scripts/verilator.mk
include scripts/vcs.mk
include scripts/sta.mk
include scripts/a7lite.mk

clean:
	rm -rf $(BUILD_DIR)

.PHONY:clean