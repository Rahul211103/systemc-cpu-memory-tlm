# CPU-Memory SystemC TLM 2.0 Simulation

A system-level hardware model simulating CPU-initiated memory transactions with
realistic DRAM-like timing using the SystemC simulation kernel and TLM 2.0
blocking transport interface.

---

## File Structure

```
cpu_memory_system/
├── sc_main.cpp          # Top-level: instantiate + bind modules
├── cpu_initiator.h      # CPU module (TLM 2.0 initiator)
├── memory_model.h       # DRAM memory model (TLM 2.0 target)
├── Makefile             # Build system
└── README.md
```

---

## Architecture

```
┌──────────────────────────────────────────────────────┐
│                   SystemC Kernel                     │
│                                                      │
│   ┌─────────────────┐     TLM 2.0 Socket Binding    │
│   │  CpuInitiator   │ ──────────────────────────►   │
│   │  (SC_MODULE)    │   b_transport(payload, delay)  │
│   │                 │                                │
│   │  SC_THREAD      │   ◄────────────────────────── │
│   │  cpu_thread()   │       Response + data          │
│   │                 │                                │
│   │  initiator_     │                       ┌────────┴──────┐
│   │  socket         │                       │  MemoryModel  │
│   └─────────────────┘                       │  (SC_MODULE)  │
│                                             │               │
│                                             │  std::map<>   │
│                                             │  mem_storage  │
│                                             │               │
│                                             │  READ:  50ns  │
│                                             │  WRITE: 30ns  │
│                                             └───────────────┘
└──────────────────────────────────────────────────────┘
```

---

## Key Design Decisions

| Feature | Implementation |
|---|---|
| Timing model | `sc_time delay` accumulated in `b_transport`, applied via `wait(delay)` in initiator |
| Memory storage | `std::map<uint64_t, uint8_t>` — sparse byte-addressable |
| Transfer width | 32-bit (4 bytes), little-endian |
| Read latency | 50 ns (DRAM CAS latency approximation) |
| Write latency | 30 ns |
| Error handling | `TLM_ADDRESS_ERROR_RESPONSE` for unaligned access |
| Bus protocol | TLM 2.0 Blocking Transport (AT extension-ready) |

---

## Build & Run

### Prerequisites
- SystemC 2.3.3 or later (TLM 2.0 is bundled)
- GCC with C++17 support

### Install SystemC (Ubuntu/Debian)
```bash
wget https://www.accellera.org/images/downloads/standards/systemc/systemc-2.3.3.tar.gz
tar -xzf systemc-2.3.3.tar.gz && cd systemc-2.3.3
mkdir build && cd build
cmake .. -DCMAKE_INSTALL_PREFIX=/usr/local/systemc-2.3.3
make -j$(nproc) && sudo make install
```

### Build
```bash
make SYSTEMC_HOME=/usr/local/systemc-2.3.3
```

### Run
```bash
make run
```

---

## Expected Output (abbreviated)

```
============================================================
   SystemC TLM 2.0 — CPU-Memory Interaction Simulation
============================================================

0 s [CPU] === Phase 1: Writing data to memory ===
0 s [MEMORY] WRITE @ 0x00000000 | Data: 0xdeadbeef | Latency: 30 ns
30 ns [MEMORY] WRITE @ 0x00000004 | Data: 0xcafebabe | Latency: 30 ns
...
160 ns [CPU] === Phase 2: Reading back data ===
160 ns [MEMORY]  READ @ 0x00000000 | Data: 0xdeadbeef | Latency: 50 ns
...
[CPU] Verification:
  r0: 0xdeadbeef  [PASS]
  r1: 0xcafebabe  [PASS]
  r2: 0x12345678  [PASS]
  r3: 0xabcd1234  [PASS]
  r4: 0x00ff00ff  [PASS]
...
============================================================
[CPU] Simulation complete.
============================================================

[MEMORY DUMP] Address range: 0x00000000 - 0x0000000c
  0x00000000 : 21 43 12 21
  0x00000004 : be ba fe ca
  ...
```

---

## Extending to TLM 2.0 Approximately-Timed (AT) Model

To extend to non-blocking (AT) transport for bus-level pipelining:

1. Replace `simple_initiator_socket` with a socket supporting `nb_transport_fw/bw`
2. Implement the 4-phase handshake:
   - `BEGIN_REQ` → `END_REQ` → `BEGIN_RESP` → `END_RESP`
3. Use `sc_event` to synchronize response receipt with the CPU thread
4. Add a bus arbiter module between CPU and memory for multi-initiator scenarios

This models out-of-order transaction completion, bus pipelining, and realistic
interconnect latency — exactly as in AXI/AHB bus protocols.
