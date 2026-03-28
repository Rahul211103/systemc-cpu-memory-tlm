#ifndef CPU_INITIATOR_H
#define CPU_INITIATOR_H

#include <systemc.h>
#include <tlm.h>
#include <tlm_utils/simple_initiator_socket.h>
#include <cstring>
#include <iostream>
#include <iomanip>

// ============================================================
//  CpuInitiator — TLM 2.0 Initiator (CPU model)
//  Issues read/write transactions to memory via b_transport.
//  Uses SC_THREAD for hardware-accurate sequential timing.
// ============================================================
SC_MODULE(CpuInitiator) {

    // TLM 2.0 simple initiator socket
    tlm_utils::simple_initiator_socket<CpuInitiator> socket;

    // Reusable generic payload
    tlm::tlm_generic_payload trans;

    // Byte-enable and data buffers
    static const int DATA_WIDTH = 4;  // 32-bit (4 bytes) transfers
    uint8_t data_buf[DATA_WIDTH];

    SC_CTOR(CpuInitiator)
        : socket("socket")
    {
        SC_THREAD(cpu_thread);   // Main CPU execution thread
    }

    // --------------------------------------------------------
    //  Helper: perform a 32-bit write
    // --------------------------------------------------------
    void mem_write(uint64_t addr, uint32_t value) {
        sc_time delay = SC_ZERO_TIME;

        // Pack value into byte buffer (little-endian)
        memcpy(data_buf, &value, DATA_WIDTH);

        trans.set_command(tlm::TLM_WRITE_COMMAND);
        trans.set_address(addr);
        trans.set_data_ptr(data_buf);
        trans.set_data_length(DATA_WIDTH);
        trans.set_streaming_width(DATA_WIDTH);
        trans.set_byte_enable_ptr(nullptr);
        trans.set_dmi_allowed(false);
        trans.set_response_status(tlm::TLM_INCOMPLETE_RESPONSE);

        socket->b_transport(trans, delay);   // Blocking call — waits for memory

        if (trans.is_response_error()) {
            SC_REPORT_ERROR("CpuInitiator",
                "Write transaction returned error response");
        }

        wait(delay);   // Advance simulation time by memory latency
    }

    // --------------------------------------------------------
    //  Helper: perform a 32-bit read
    // --------------------------------------------------------
    uint32_t mem_read(uint64_t addr) {
        sc_time delay = SC_ZERO_TIME;
        uint32_t result = 0;

        memset(data_buf, 0xFF, DATA_WIDTH);

        trans.set_command(tlm::TLM_READ_COMMAND);
        trans.set_address(addr);
        trans.set_data_ptr(data_buf);
        trans.set_data_length(DATA_WIDTH);
        trans.set_streaming_width(DATA_WIDTH);
        trans.set_byte_enable_ptr(nullptr);
        trans.set_dmi_allowed(false);
        trans.set_response_status(tlm::TLM_INCOMPLETE_RESPONSE);

        socket->b_transport(trans, delay);

        if (trans.is_response_error()) {
            SC_REPORT_ERROR("CpuInitiator",
                "Read transaction returned error response");
        }

        wait(delay);  // Advance simulation time by memory latency
        memcpy(&result, data_buf, DATA_WIDTH);
        return result;
    }

    // --------------------------------------------------------
    //  SC_THREAD: CPU execution model
    //  Simulates a program performing memory operations
    // --------------------------------------------------------
    void cpu_thread() {

        std::cout << "\n";
        std::cout << "============================================================\n";
        std::cout << "   SystemC TLM 2.0 — CPU-Memory Interaction Simulation\n";
        std::cout << "============================================================\n\n";

        // ---- Phase 1: Sequential Writes ----
        std::cout << sc_time_stamp()
                  << " [CPU] === Phase 1: Writing data to memory ===\n";

        mem_write(0x00000000, 0xDEADBEEF);
        mem_write(0x00000004, 0xCAFEBABE);
        mem_write(0x00000008, 0x12345678);
        mem_write(0x0000000C, 0xABCD1234);
        mem_write(0x00001000, 0x00FF00FF);  // Different page

        wait(10, SC_NS);  // CPU pipeline stall / bus idle

        // ---- Phase 2: Read-back and Verify ----
        std::cout << "\n" << sc_time_stamp()
                  << " [CPU] === Phase 2: Reading back data ===\n";

        uint32_t r0 = mem_read(0x00000000);
        uint32_t r1 = mem_read(0x00000004);
        uint32_t r2 = mem_read(0x00000008);
        uint32_t r3 = mem_read(0x0000000C);
        uint32_t r4 = mem_read(0x00001000);

        std::cout << "\n[CPU] Verification:\n";
        verify("r0", r0, 0xDEADBEEF);
        verify("r1", r1, 0xCAFEBABE);
        verify("r2", r2, 0x12345678);
        verify("r3", r3, 0xABCD1234);
        verify("r4", r4, 0x00FF00FF);

        wait(20, SC_NS);  // CPU computes between memory ops

        // ---- Phase 3: Read-Modify-Write (RMW) ----
        std::cout << "\n" << sc_time_stamp()
                  << " [CPU] === Phase 3: Read-Modify-Write ===\n";
        uint32_t val = mem_read(0x00000000);
        val ^= 0xFFFFFFFF;  // Bitwise NOT (invert)
        mem_write(0x00000000, val);
        uint32_t final_val = mem_read(0x00000000);
        std::cout << "[CPU] RMW result @ 0x00000000: 0x"
                  << std::hex << std::setw(8) << std::setfill('0')
                  << final_val << "\n";

        // ---- Phase 4: Burst-like sequential access ----
        std::cout << "\n" << sc_time_stamp()
                  << " [CPU] === Phase 4: Burst sequential write (cache-line fill) ===\n";
        uint32_t base = 0x00002000;
        for (int i = 0; i < 8; ++i) {
            mem_write(base + (i * 4), 0xA0000000 + i);
        }

        std::cout << "\n" << sc_time_stamp()
                  << " [CPU] === Phase 4b: Burst sequential read ===\n";
        for (int i = 0; i < 8; ++i) {
            uint32_t d = mem_read(base + (i * 4));
            std::cout << "[CPU] Burst[" << i << "] = 0x"
                      << std::hex << std::setw(8)
                      << std::setfill('0') << d << "\n";
        }

        std::cout << "\n============================================================\n";
        std::cout << sc_time_stamp() << " [CPU] Simulation complete.\n";
        std::cout << "============================================================\n\n";

        sc_stop();  // Halt simulation
    }

    // --------------------------------------------------------
    //  Utility: print pass/fail comparison
    // --------------------------------------------------------
    void verify(const char* reg, uint32_t got, uint32_t expected) {
        bool ok = (got == expected);
        std::cout << "  " << reg << ": 0x" << std::hex
                  << std::setw(8) << std::setfill('0') << got;
        if (ok)
            std::cout << "  [PASS]\n";
        else
            std::cout << "  [FAIL] expected 0x"
                      << std::setw(8) << std::setfill('0')
                      << expected << "\n";
    }
};

#endif // CPU_INITIATOR_H
