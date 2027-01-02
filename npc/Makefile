TOPNAME = top
VERILATOR = verilator
BUILD_DIR = ./build
OBJ_DIR = $(BUILD_DIR)/obj_dir
BIN = $(BUILD_DIR)/$(TOPNAME)
VSRCS = $(wildcard vsrc/*.v)
CSRCS = $(wildcard csrc/*.cpp)
CSRCS += $(SRC_AUTO_BIND)
NXDC_FILES = constr/top.nxdc
VERILATOR_CFLAGS += -MMD -cc --build -Wall --trace \
										-O3 --x-assign fast --x-initial fast --noassert
 # rules for verilator
INCFLAGS = $(addprefix -I, $(INC_PATH))
CXXFLAGS += $(INCFLAGS) -DTOP_NAME="\"V$(TOPNAME)\""  
$(shell mkdir -p $(BUILD_DIR))

include $(NVBOARD_HOME)/scripts/nvboard.mk

all:
	@echo "Write this Makefile by your self."

# constraint file
SRC_AUTO_BIND = $(abspath $(BUILD_DIR)/auto_bind.cpp)
$(SRC_AUTO_BIND): $(NXDC_FILES)
	 python3 $(NVBOARD_HOME)/scripts/auto_pin_bind.py $^ $@
lint:
	$(VERILATOR) --lint-only -Wall\
		--top-module $(TOPNAME) $(VSRCS)
wave:
	gtkwave wave.vcd&

sim:  $(VSRCS) $(CSRCS) $(NVBOARD_ARCHIVE)
	@rm -rf $(OBJ_DIR)
	$(VERILATOR) $(VERILATOR_CFLAGS) \
       --top-module $(TOPNAME) $^ \
       $(addprefix -CFLAGS , $(CXXFLAGS)) $(addprefix -LDFLAGS , $(LDFLAGS)) \
       --Mdir $(OBJ_DIR) --exe -o $(abspath $(BIN))
	./build/$(TOPNAME)
 	
	$(call git_commit , "sim RTL") # DO NOT REMOVE THIS LINE!!!
	@echo "Write this Makefile by your self."

.PHONY: clean all sim lint
clean: 
	rm -f *.o 
include ../Makefile
