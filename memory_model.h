#ifndef MEMORY_MODEL_H
#define MEMORY_MODEL_H

#include <systemc.h>
#include <tlm.h>
#include <tlm_utils/simple_target_socket.h>
#include <map>
#include <iostream>
#include <iomanip>

// ============================================================
//  MemoryModel — TLM 2.0 Target (DRAM-like memory)
//  Simulates realistic read/write latency using wait()
// ============================================================
SC_MODULE(MemoryModel) {

    // TLM 2.0 simple target socket
    tlm_utils::simple_target_socket<MemoryModel> socket;

    // Configurable latency parameters (in nanoseconds)
    sc_time READ_LATENCY;
    sc_time WRITE_LATENCY;

    // Internal storage: word-addressed
    std::map<uint64_t, uint8_t> mem_storage;

    SC_CTOR(MemoryModel)
        : socket("socket"),
          READ_LATENCY(50, SC_NS),   // DRAM CAS latency ~50ns
          WRITE_LATENCY(30, SC_NS)   // Write slightly faster
    {
        // Register the blocking transport callback
        socket.register_b_transport(this, &MemoryModel::b_transport);

        std::cout << "[MEMORY] Initialized — Read latency: "
                  << READ_LATENCY << ", Write latency: "
                  << WRITE_LATENCY << "\n";
    }

    // --------------------------------------------------------
    //  b_transport — TLM 2.0 Blocking Transport Interface
    // --------------------------------------------------------
    void b_transport(tlm::tlm_generic_payload& trans, sc_time& delay) {

        tlm::tlm_command cmd    = trans.get_command();
        uint64_t         addr   = trans.get_address();
        uint8_t*         data   = trans.get_data_ptr();
        unsigned int     length = trans.get_data_length();

        // Validate address alignment
        if (addr % 4 != 0) {
            std::cerr << "[MEMORY] ERROR: Unaligned access at 0x"
                      << std::hex << addr << "\n";
            trans.set_response_status(tlm::TLM_ADDRESS_ERROR_RESPONSE);
            return;
        }

        if (cmd == tlm::TLM_WRITE_COMMAND) {
            // ---- WRITE transaction ----
            delay += WRITE_LATENCY;
            for (unsigned int i = 0; i < length; ++i)
                mem_storage[addr + i] = data[i];

            std::cout << sc_time_stamp()
                      << " [MEMORY] WRITE @ 0x" << std::hex << std::setw(8)
                      << std::setfill('0') << addr
                      << " | Data: 0x";
            for (int i = length - 1; i >= 0; --i)
                std::cout << std::hex << std::setw(2)
                          << std::setfill('0') << (int)data[i];
            std::cout << " | Latency: " << WRITE_LATENCY << "\n";

        } else if (cmd == tlm::TLM_READ_COMMAND) {
            // ---- READ transaction ----
            delay += READ_LATENCY;
            for (unsigned int i = 0; i < length; ++i)
                data[i] = mem_storage.count(addr + i) ? mem_storage[addr + i] : 0xFF;

            std::cout << sc_time_stamp()
                      << " [MEMORY]  READ @ 0x" << std::hex << std::setw(8)
                      << std::setfill('0') << addr
                      << " | Data: 0x";
            for (int i = length - 1; i >= 0; --i)
                std::cout << std::hex << std::setw(2)
                          << std::setfill('0') << (int)data[i];
            std::cout << " | Latency: " << READ_LATENCY << "\n";

        } else {
            trans.set_response_status(tlm::TLM_COMMAND_ERROR_RESPONSE);
            return;
        }

        trans.set_response_status(tlm::TLM_OK_RESPONSE);
    }

    // Utility: dump memory contents
    void dump(uint64_t start, uint64_t end) {
        std::cout << "\n[MEMORY DUMP] Address range: 0x"
                  << std::hex << start << " - 0x" << end << "\n";
        for (uint64_t addr = start; addr <= end; addr += 4) {
            std::cout << "  0x" << std::hex << std::setw(8)
                      << std::setfill('0') << addr << " : ";
            for (int i = 3; i >= 0; --i) {
                uint8_t byte = mem_storage.count(addr + i)
                               ? mem_storage[addr + i] : 0x00;
                std::cout << std::setw(2) << std::setfill('0')
                          << (int)byte << " ";
            }
            std::cout << "\n";
        }
    }
};

#endif // MEMORY_MODEL_H
