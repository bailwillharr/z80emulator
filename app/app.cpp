#include <array>
#include <iostream>
#include <format>

#include <cstdio>
#include <cinttypes>

#include "z80cpu/z80.h"

static void printRegisters(const z80cpu::Registers& regs)
{
    std::cout << "Main registers:\n";
    std::cout << std::format("AF\t{:2X} {:2X}\n", regs.a, regs.f);
    std::cout << std::format("BC\t{:2X} {:2X}\n", regs.b, regs.c);
    std::cout << std::format("DE\t{:2X} {:2X}\n", regs.d, regs.e);
    std::cout << std::format("HL\t{:2X} {:2X}\n", regs.h, regs.l);

    std::cout << "\n";

    std::cout << "Alternate registers:\n";
    std::cout << std::format("AF'\t{:2X} {:2X}\n", regs.s_a, regs.s_f);
    std::cout << std::format("BC'\t{:2X} {:2X}\n", regs.s_b, regs.s_c);
    std::cout << std::format("DE'\t{:2X} {:2X}\n", regs.s_d, regs.s_e);
    std::cout << std::format("HL'\t{:2X} {:2X}\n", regs.s_h, regs.s_l);

    std::cout << "\n";

    std::cout << std::format("IR\t{:2X} {:2X}\n", regs.i, regs.r);
    std::cout << std::format("IX\t{:2X} {:2X}\n", regs.ixh, regs.ixl);
    std::cout << std::format("IY\t{:2X} {:2X}\n", regs.iyh, regs.iyl);
    std::cout << std::format("SP\t{:2X} {:2X}\n", regs.sph, regs.spl);
    std::cout << std::format("PC\t{:2X} {:2X}\n", regs.pch, regs.pcl);

    std::cout << "\n";

    std::cout << "Flags:\n";
    std::cout << "Carry " << (bool)regs.cf << "\n";
    std::cout << "Add/Subtract " << (bool)regs.nf << "\n";
    std::cout << "Parity/Overflow: " << (bool)regs.pf << "\n";
    std::cout << "Bit 3: " << (bool)regs.xf << "\n";
    std::cout << "Half Carry: " << (bool)regs.hf << "\n";
    std::cout << "Bit 5: " << (bool)regs.yf << "\n";
    std::cout << "Zero: " << (bool)regs.zf << "\n";
    std::cout << "Sign: " << (bool)regs.sf << "\n";
}

int main()
{
    z80cpu::Z80 myCPU;
    int64_t cycles = 0;

    myCPU.writeMem(0x0000, 0x3E); // ld a, $47
    myCPU.writeMem(0x0001, 0x48);

    myCPU.writeMem(0x0002, 0x37); // scf
    myCPU.writeMem(0x0003, 0x3F); // ccf
    myCPU.writeMem(0x0004, 0x3C); // inc a
    myCPU.writeMem(0x0005, 0x27); // daa

    myCPU.writeMem(0x0006, 0x37); // scf
    myCPU.writeMem(0x0007, 0x3F); // ccf
    myCPU.writeMem(0x0008, 0x3C); // inc a
    myCPU.writeMem(0x0009, 0x27); // daa

    // a should be $50

    while (cycles < 40) {
        cycles = myCPU.getClockCycles();

        z80cpu::Registers regs = myCPU.getRegisters();
        printf("clock cycles: %04" PRId64 "\t", cycles);
        printf("pc: 0x%04X\t", regs.pc);
        printf("sp: 0x%04X\t", regs.sp);
        printf("a: 0x%02X\n", regs.a);

#if 0
        std::array<char, 32> buf{};
        printf("interrupt? (y/n)\n");
        fgets(buf.data(), static_cast<int>(buf.size()), stdin);
        bool interrupt = false;
        if (strchr(buf.data(), 'y')) interrupt = true;
        
        printf("nmi? (y/n)\n");
        fgets(buf.data(), static_cast<int>(buf.size()), stdin);
        bool nmi = false;
        if (strchr(buf.data(), 'y')) nmi = true;

        myCPU.run(interrupt, nmi);
#endif
        myCPU.run(false, false);
    };

    printRegisters(myCPU.getRegisters());
}