TOPNAME = top
VERILATOR = verilator

VSRCS = $(wildcard vsrc/*.v)
CSRCS = $(wildcard csrc/*.cpp)

VERILATOR_FLAGS = --cc --exe --build -j 0 -Wall --trace


all:
	@echo "Write this Makefile by your self."

wave:
	gtkwave wave.vcd&

sim:
	$(VERILATOR) $(VERILATOR_FLAGS) --top-module $(TOPNAME) $(VSRCS) $(CSRCS)
	./obj_dir/V$(TOPNAME)
 	
	$(call git_commit , "sim RTL") # DO NOT REMOVE THIS LINE!!!
	@echo "Write this Makefile by your self."

.PHONY: clean all sim
clean: 
	rm -f *.o 
include ../Makefile
