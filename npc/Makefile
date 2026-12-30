TOPNAME = top
VERILATOR = verilator

VSRCS = $(wildcard vsrcs/*.v)
CSRCS = $(wildcard csrcs/*.cpp)

VERILATOR_FLAGS = --cc --exe --build -j 0 -Wall


all:
	@echo "Write this Makefile by your self."


sim:
	$(VERILATOR) $(VERILATOR_FLAGS) --top-module $(TOPNAME) $(VSRCS) $(CSRCS)
	./obj_dir/V$(TOPNAME)
 	
	$(call git_commit , "sim RTL") # DO NOT REMOVE THIS LINE!!!
	@echo "Write this Makefile by your self."

.PHONY: clean all sim
clean: 
	rm -f *.o 
include ../Makefile
