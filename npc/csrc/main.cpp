#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#define MAX_rep 50 
#include "Vtop.h"
#include "verilated.h"
#include "verilated_vcd_c.h"
int main(int argc, char** argv) {
    VerilatedContext* contextp = new VerilatedContext;
    contextp->commandArgs(argc, argv);
    contextp->traceEverOn(true);

    Vtop* top = new Vtop{contextp};

    // Initialize waveform tracing
    VerilatedVcdC* tfp = new VerilatedVcdC;
    top->trace(tfp, 99);
    tfp->open("wave.vcd");

    int count = 0;

    while (!contextp->gotFinish() && count < MAX_rep) {
        int a = rand() & 1;
        int b = rand() & 1;

        top->a = a;
        top->b = b;

        top->eval();

        // Record current signal values
        tfp->dump(contextp->time());

        printf("a = %d, b = %d, f = %d\n", a, b, top->f);
        assert(top->f == (a ^ b));

        // Advance simulation time
        contextp->timeInc(1);

        count++;
    }

    top->final();

    tfp->close();
    delete tfp;
    delete top;
    delete contextp;

    return 0;
}
