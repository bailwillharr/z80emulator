#pragma once

#pragma warning(push)
#pragma warning(disable : 4201)

#include <bit>

#include "types.h"

// verify little-endian otherwise unions won't work!!
static_assert(std::endian::native == std::endian::little);

namespace z80cpu {

/* this also holds any state that would be reset when the Z80 is reset */
struct Registers {
    union {
        U16 af = 0xFFFFu;
        struct {
            union {
                U8 f;
                struct {
                    U1 cf : 1; // carry flag
                    U1 nf : 1; // whether last op was addition (0) or subtraction (1)
                    U1 pf : 1; // parity of result or 2s compliment signed overflow (set if 2-c val doesn't fit in reg) (VF)
                    U1 xf : 1; // copy of bit 3 of result
                    U1 hf : 1; // half-carry of addition or subtraction
                    U1 yf : 1; // copy of bit 5 of result
                    U1 zf : 1; // set if result is zero
                    U1 sf : 1; // set is 2s compliment value is negative, simply a copy of MSb
                };
            };
            U8 a;
        };
    };
    union {
        U16 s_af = 0xFFFFu;
        struct {
            U8 s_f, s_a; // x86 is little-endian so you've gotta do it in this order
        };
    };
    union {
        U16 bc = 0xFFFFu;
        struct {
            U8 c, b;
        };
    };
    union {
        U16 s_bc = 0xFFFFu;
        struct {
            U8 s_c, s_b;
        };
    };
    union {
        U16 de = 0xFFFFu;
        struct {
            U8 e, d;
        };
    };
    union {
        U16 s_de = 0xFFFFu;
        struct {
            U8 s_e, s_d;
        };
    };
    union {
        U16 hl = 0xFFFFu;
        struct {
            U8 l, h;
        };
    };
    union {
        U16 s_hl = 0xFFFFu;
        struct {
            U8 s_l, s_h;
        };
    };

    union {
        U16 ir = 0x0000u; // "After a hardware reset, or after power on, the R register is reset to 0."
        struct {
            U8 r, i;
        };
    };
    union {
        U16 ix = 0xFFFFu;
        struct {
            U8 ixl, ixh;
        };
    };
    union {
        U16 iy = 0xFFFFu;
        struct {
            U8 iyl, iyh;
        };
    };

    union {
        U16 sp = 0xFFFFu;
        struct {
            U8 spl, sph;
        };
    };
    union {
        U16 pc = 0x0000u;
        struct {
            U8 pcl, pch;
        };
    };
    bool iff1 = false;
    bool iff2 = false;
    enum IM : U8 { IM0 = 0u, IM1 = 1u, IM2 = 2u } im = IM::IM0;

    /* set to 2 after EI, decremented after EI and following instruction if != 0.
       Maskable interrupts are then only accepted when ei_interrupt_block_counter == 0 */
    int ei_interrupt_block_counter = 0;
};

} // namespace z80cpu

#pragma warning(pop)