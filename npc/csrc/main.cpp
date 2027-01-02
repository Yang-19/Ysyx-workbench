#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <signal.h>

#include "Vtop.h"
#include "verilated.h"
#include "verilated_vcd_c.h"
#include <nvboard.h>

static volatile sig_atomic_t running = 1;

void nvboard_bind_all_pins(TOP_NAME* top);

static void stop_sim(int sig) {
    running = 0;
}

int main(int argc, char** argv) {
    VerilatedContext* contextp = new VerilatedContext;
    contextp->commandArgs(argc, argv);
    contextp->traceEverOn(true);

    Vtop* dut = new Vtop{contextp};

    // Initialize waveform tracing
    VerilatedVcdC* tfp = new VerilatedVcdC;
    dut->trace(tfp, 99);
    tfp->open("wave.vcd");

    // Initialize NVBoard
    nvboard_bind_all_pins(dut);
    nvboard_init();

    // Allow Ctrl+C to terminate simulation
    signal(SIGINT, stop_sim);

    while (running && !contextp->gotFinish()) {
        nvboard_update();

        dut->eval();

        tfp->dump(contextp->time());

        assert(dut->f == (dut->a ^ dut->b));

        contextp->timeInc(1);
    }

    // Release resources
    dut->final();
    tfp->close();

    nvboard_quit();

    delete tfp;
    delete dut;
    delete contextp;

    return 0;
}
