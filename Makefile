# ============================================================
#  Makefile — CPU-Memory SystemC TLM 2.0 Simulation
#
#  Prerequisites:
#    - SystemC 2.3.3+ installed (with TLM bundled)
#    - Set SYSTEMC_HOME to your SystemC install prefix
#
#  Usage:
#    make              # build
#    make run          # build and run
#    make clean        # remove build artifacts
# ============================================================

# ---- Paths (adjust to your SystemC installation) ----
SYSTEMC_HOME ?= /usr/local/systemc-2.3.3

CXX       := g++
CXXFLAGS  := -std=c++17 -Wall -O2 \
             -I$(SYSTEMC_HOME)/include \
             -I$(SYSTEMC_HOME)/include/tlm

LDFLAGS   := -L$(SYSTEMC_HOME)/lib-linux64 \
             -lsystemc -lpthread

TARGET    := cpu_memory_sim
SRCS      := sc_main.cpp
HDRS      := cpu_initiator.h memory_model.h

# ---- Build rules ----
all: $(TARGET)

$(TARGET): $(SRCS) $(HDRS)
	$(CXX) $(CXXFLAGS) -o $@ $(SRCS) $(LDFLAGS)
	@echo "Build successful: ./$(TARGET)"

run: $(TARGET)
	@echo "Running simulation..."
	./$(TARGET)

clean:
	rm -f $(TARGET) *.o

.PHONY: all run clean
