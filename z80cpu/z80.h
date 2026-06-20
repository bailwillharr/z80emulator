#pragma once

#include <memory>
#include <span>
#include <vector>

#include <cstdint>

#include "registers.h"
#include "types.h"

namespace z80cpu {

constexpr std::size_t MEMORY_SIZE = 1 << (sizeof(U16) * 8);

class Z80 {
    std::shared_ptr<std::vector<U8>> m_system_mem;
    std::span<U8, MEMORY_SIZE> m_cpu_mem;
    int64_t m_clock_cycles{};
    Registers m_regs{};

public:
    Z80();
    Z80(std::shared_ptr<std::vector<U8>> mem);
    Z80(std::shared_ptr<std::vector<U8>> mem, std::vector<U8>::iterator offset);
    Z80(const Z80&) = delete;
    Z80(Z80&&) = delete;

    ~Z80();

    Z80& operator=(const Z80&) = delete;
    Z80&& operator=(Z80&&) = delete;

    int64_t run(bool interrupt, bool nmi);

    // getters
    Registers& getRegisters();
    int64_t getClockCycles() const;

    U8 readMem(U16 addr) const;
    void writeMem(U16 addr, U8 data) const;

    // returns system memory (it isn't exclusively owned by the CPU)
    std::shared_ptr<std::vector<U8>> getSystemMem() const;

};

} // namespace z80cpu