#include <systemc.h>
#include <tlm.h>
#include "cpu_initiator.h"
#include "memory_model.h"

// ============================================================
//  sc_main — Top-level: instantiate and bind CPU <-> Memory
// ============================================================
int sc_main(int argc, char* argv[]) {

    // Instantiate modules
    CpuInitiator cpu("cpu");
    MemoryModel  mem("memory");

    // Bind TLM 2.0 sockets — CPU initiator → Memory target
    cpu.socket.bind(mem.socket);

    // Run simulation (time-bounded safety stop at 100µs)
    sc_start(100, SC_US);

    // Dump final memory state for inspection
    mem.dump(0x00000000, 0x0000000C);
    mem.dump(0x00001000, 0x00001000);
    mem.dump(0x00002000, 0x0000201C);

    std::cout << "\n[TOP] All done. Total simulated time: "
              << sc_time_stamp() << "\n";

    return 0;
}
