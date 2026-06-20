#include "z80.h"

#include <stdexcept>

#include <cassert>

namespace z80cpu {

[[noreturn]] static void unsupported() { throw std::runtime_error("Unsupported instruction"); }

/* returns 1 if an even number of bits are set */
static U1 getEvenParity(U8 b) {
    // Copied from a random website. Only works for 1 byte. Supposed to be efficient
    return (~(((b * 0x0101010101010101ULL) & 0x8040201008040201ULL) % 0x1FF)) & 1; }

Z80::Z80() : Z80(std::make_shared<std::vector<U8>>(MEMORY_SIZE)) {}

Z80::Z80(std::shared_ptr<std::vector<U8>> mem) : Z80(mem, mem->begin()) {}

Z80::Z80(std::shared_ptr<std::vector<U8>> mem, std::vector<U8>::iterator offset) : m_system_mem(mem), m_cpu_mem(offset, MEMORY_SIZE) {}

Z80::~Z80() {}

// executes the next instruction and then performs an interrupt if requested
int64_t Z80::run(bool interrupt, bool nmi)
{

    // opcode fetch-decode-execute 4 t-states
    const U8 opcode = readMem(m_regs.pc);

    // clock cycles are added once per instruction just before returning

    /* True if a 'halt' instruction was just executed.
       'halt' is re-executed every M-cycle until an interrupt is accepted,
       in which case the PC is finally incremented. */
    bool just_halted = false;

    switch (opcode) {
        case 0x00: { // nop
            // do nothing
            m_regs.pc += 1;
            m_clock_cycles += 4;
        } break;
        case 0x01: { // ld bc, nn
            m_regs.pc += 1;
            m_regs.c = readMem(m_regs.pc);
            m_regs.pc += 1;
            m_regs.b = readMem(m_regs.pc);
            m_regs.pc += 1;
            m_clock_cycles += 10;
        } break;
        case 0x02: { // ld (bc), a
            m_regs.pc += 1;
            writeMem(m_regs.bc, m_regs.a);
            m_clock_cycles += 7;
        } break;
        case 0x03: { // inc bc
            m_regs.pc += 1;
            m_regs.bc += 1;
            m_clock_cycles += 6;
        } break;
        case 0x04: { // inc b
            m_regs.pc += 1;
            const U8 old_b = m_regs.b;
            m_regs.b += 1;
            m_regs.nf = 0;
            if ((old_b & 0x80) == 0 && (m_regs.b & 0x80) != 0) { // if sign bit was 0, now is 1, there's overflow
                m_regs.pf = 1;
            }
            else {
                m_regs.pf = 0;
            }
            m_regs.xf = (m_regs.b >> 3) & 0x01;
            m_regs.hf = ((old_b & 0x0F) == 0x0F) ? 1 : 0; // inc only causes half carry if bottom nibble was 1111
            m_regs.yf = (m_regs.b >> 5) & 0x01;
            m_regs.zf = (m_regs.b == 0) ? 1 : 0;
            m_regs.sf = (m_regs.b >> 7) & 0x01;
            m_clock_cycles += 4;
        } break;
        case 0x05: { // dec b
            m_regs.pc += 1;
            const U8 old_b = m_regs.b;
            m_regs.b -= 1;
            m_regs.nf = 1;
            if ((old_b & 0x80) != 0 && (m_regs.b & 0x80) == 0) { // if sign bit was 1, now is 0, there's underflow
                m_regs.pf = 1;
            }
            else {
                m_regs.pf = 0;
            }
            m_regs.xf = (m_regs.b >> 3) & 0x01;
            m_regs.hf = ((old_b & 0x0F) != 0x00) ? 1 : 0; // dec will cause half carry if bottom nibble wasn't 0000
            m_regs.yf = (m_regs.b >> 5) & 0x01;
            m_regs.zf = (m_regs.b == 0) ? 1 : 0;
            m_regs.sf = (m_regs.b >> 7) & 0x01;
            m_clock_cycles += 4;
        } break;
        case 0x06: { // ld b, n
            m_regs.pc += 1;
            m_regs.b = readMem(m_regs.pc);
            m_regs.pc += 1;
            m_clock_cycles += 7;
        } break;
        case 0x07: { // rlca
            m_regs.pc += 1;
            m_regs.cf = ((m_regs.a >> 7) & 0x01);
            m_regs.a = (m_regs.a << 1) | (m_regs.cf & 0x01);
            m_regs.nf = 0;
            m_regs.xf = (m_regs.a >> 3) & 0x01;
            m_regs.hf = 0;
            m_regs.yf = (m_regs.a >> 5) & 0x01;
            m_clock_cycles += 4;
        } break;
        case 0x08: { // ex af, af'
            m_regs.pc += 1;
            std::swap(m_regs.af, m_regs.s_af);
            m_clock_cycles += 4;
        } break;
        case 0x09: { // add hl, bc
            m_regs.pc += 1;
            if (static_cast<int>(m_regs.hl) + static_cast<int>(m_regs.bc) > 65535) {
                m_regs.cf = 1;
            }
            else {
                m_regs.cf = 0;
            }
            if ((m_regs.hl & 0x0FFF) + (m_regs.bc & 0x0FFF) > 0x0FFF) {
                m_regs.hf = 1;
            }
            else {
                m_regs.hf = 0;
            }
            m_regs.hl += m_regs.bc;
            m_regs.nf = 0;
            m_regs.xf = (m_regs.h >> 3) & 0x01;
            m_regs.yf = (m_regs.h >> 5) & 0x01;
            m_regs.zf = (m_regs.hl == 0) ? 1 : 0;
            m_clock_cycles += 11;
        } break;
        case 0x0A: { // ld a, (bc)
            m_regs.pc += 1;
            m_regs.a = readMem(m_regs.bc);
            m_clock_cycles += 7;
        } break;
        case 0x0B: { // dec bc
            m_regs.pc += 1;
            m_regs.bc -= 1;
            m_clock_cycles += 6;
        } break;
        case 0x0C: { // inc c
            m_regs.pc += 1;
            U8 old_c = m_regs.c;
            m_regs.c += 1;
            m_regs.nf = 0;
            if ((old_c & 0x80) == 0 && (m_regs.c & 0x80) != 0) { // if sign bit was 0, now is 1, there's overflow
                m_regs.pf = 1;
            }
            else {
                m_regs.pf = 0;
            }
            m_regs.xf = (m_regs.c >> 3) & 0x01;
            m_regs.hf = ((old_c & 0x0F) == 0x0F) ? 1 : 0; // inc only causes half carry if bottom nibble was 1111
            m_regs.yf = (m_regs.c >> 5) & 0x01;
            m_regs.zf = (m_regs.c == 0) ? 1 : 0;
            m_regs.sf = (m_regs.c >> 7) & 0x01;
            m_clock_cycles += 4;
        } break;
        case 0x0D: { // dec c
            m_regs.pc += 1;
            U8 old_c = m_regs.c;
            m_regs.c -= 1;
            m_regs.nf = 1;
            if ((old_c & 0x80) != 0 && (m_regs.c & 0x80) == 0) { // if sign bit was 1, now is 0, there's underflow
                m_regs.pf = 1;
            }
            else {
                m_regs.pf = 0;
            }
            m_regs.xf = (m_regs.c >> 3) & 0x01;
            m_regs.hf = ((old_c & 0x0F) != 0x00) ? 1 : 0; // dec will cause half carry if bottom nibble wasn't 0000
            m_regs.yf = (m_regs.c >> 5) & 0x01;
            m_regs.zf = (m_regs.c == 0) ? 1 : 0;
            m_regs.sf = (m_regs.c >> 7) & 0x01;
            m_clock_cycles += 4;
        } break;
        case 0x0E: { // ld c, n
            m_regs.pc += 1;
            m_regs.c = readMem(m_regs.pc);
            m_regs.pc += 1;
            m_clock_cycles += 7;
        } break;
        case 0x0F: { // rrca
            m_regs.pc += 1;
            m_regs.cf = m_regs.a & 0x01;
            m_regs.a = (m_regs.a >> 1) | ((m_regs.cf << 7) & 0x80);
            m_regs.nf = 0;
            m_regs.xf = (m_regs.a >> 3) & 0x01;
            m_regs.hf = 0;
            m_regs.yf = (m_regs.a >> 5) & 0x01;
            m_clock_cycles += 4;
        } break;
        case 0x10: { // djnz d
            m_regs.pc += 1;
            U16 signed_offset = static_cast<U16>(readMem(m_regs.pc));
            m_regs.pc += 1;
            if ((signed_offset & 0x0080) != 0) { // if negative, make first 8 bits 0xFF
                signed_offset |= 0xFF00;
            }
            m_regs.b -= 1;
            if (m_regs.b != 0) {
                m_regs.pc += signed_offset;
                m_clock_cycles += 13;
            }
            else {
                m_clock_cycles += 8;
            }
        } break;
        case 0x11: { // ld de, nn
            m_regs.pc += 1;
            m_regs.e = readMem(m_regs.pc);
            m_regs.pc += 1;
            m_regs.d = readMem(m_regs.pc);
            m_regs.pc += 1;
            m_clock_cycles += 10;
        } break;
        case 0x12: { // ld (de), a
            m_regs.pc += 1;
            writeMem(m_regs.de, m_regs.a);
            m_clock_cycles += 7;
        } break;
        case 0x13: { // inc de
            m_regs.pc += 1;
            m_regs.de += 1;
            m_clock_cycles += 6;
        } break;
        case 0x14: { // inc d
            m_regs.pc += 1;
            U8 old_d = m_regs.d;
            m_regs.d += 1;
            m_regs.nf = 0;
            if ((old_d & 0x80) == 0 && (m_regs.d & 0x80) != 0) { // if sign bit was 0, now is 1, there's overflow
                m_regs.pf = 1;
            }
            else {
                m_regs.pf = 0;
            }
            m_regs.xf = (m_regs.d >> 3) & 0x01;
            m_regs.hf = ((old_d & 0x0F) == 0x0F) ? 1 : 0; // inc only causes half carry if bottom nibble was 1111
            m_regs.yf = (m_regs.d >> 5) & 0x01;
            m_regs.zf = (m_regs.d == 0) ? 1 : 0;
            m_regs.sf = (m_regs.d >> 7) & 0x01;
            m_clock_cycles += 4;
        } break;
        case 0x15: { // dec d
            m_regs.pc += 1;
            U8 old_d = m_regs.d;
            m_regs.d -= 1;
            m_regs.nf = 1;
            if ((old_d & 0x80) != 0 && (m_regs.d & 0x80) == 0) { // if sign bit was 1, now is 0, there's underflow
                m_regs.pf = 1;
            }
            else {
                m_regs.pf = 0;
            }
            m_regs.xf = (m_regs.d >> 3) & 0x01;
            m_regs.hf = ((old_d & 0x0F) != 0x00) ? 1 : 0; // dec will cause half carry if bottom nibble wasn't 0000
            m_regs.yf = (m_regs.d >> 5) & 0x01;
            m_regs.zf = (m_regs.d == 0) ? 1 : 0;
            m_regs.sf = (m_regs.d >> 7) & 0x01;
            m_clock_cycles += 4;
        } break;
        case 0x16: { // ld d, n
            m_regs.pc += 1;
            m_regs.d = readMem(m_regs.pc);
            m_regs.pc += 1;
            m_clock_cycles += 7;
        } break;
        case 0x17: { // rla
            m_regs.pc += 1;
            U1 old_cf = m_regs.cf;
            m_regs.cf = (m_regs.a >> 7) & 0x01;
            m_regs.a = (m_regs.a << 1) | (old_cf & 0x01);
            m_regs.nf = 0;
            m_regs.xf = (m_regs.a >> 3) & 1;
            m_regs.hf = 0;
            m_regs.yf = (m_regs.a >> 5) & 1;
            m_clock_cycles += 4;
        } break;
        case 0x18: { // jr d
            m_regs.pc += 1;
            U16 signed_offset = readMem(m_regs.pc);
            m_regs.pc += 1;
            if ((signed_offset & 0x0080) != 0) { // if negative, make first 8 bits 0xFF
                signed_offset |= 0xFF00;
            }
            m_regs.pc += signed_offset;
            m_clock_cycles += 12;
        } break;
        case 0x19: { // add hl, de
            m_regs.pc += 1;
            if (static_cast<int>(m_regs.hl) + static_cast<int>(m_regs.de) > 65535) {
                m_regs.cf = 1;
            }
            else {
                m_regs.cf = 0;
            }
            if ((m_regs.hl & 0x0FFF) + (m_regs.de & 0x0FFF) > 0x0FFF) {
                m_regs.hf = 1;
            }
            else {
                m_regs.hf = 0;
            }
            m_regs.hl += m_regs.de;
            m_regs.nf = 0;
            m_regs.xf = (m_regs.h >> 3) & 0x01;
            m_regs.yf = (m_regs.h >> 5) & 0x01;
            m_regs.zf = (m_regs.hl == 0) ? 1 : 0;
            m_clock_cycles += 11;
        } break;
        case 0x1A: { // ld a, (de)
            m_regs.pc += 1;
            m_regs.a = readMem(m_regs.de);
            m_clock_cycles += 7;
        } break;
        case 0x1B: { // dec de
            m_regs.pc += 1;
            m_regs.de -= 1;
            m_clock_cycles += 6;
        } break;
        case 0x1C: { // inc e
            m_regs.pc += 1;
            U8 old_e = m_regs.e;
            m_regs.e += 1;
            m_regs.nf = 0;
            if ((old_e & 0x80) == 0 && (m_regs.e & 0x80) != 0) { // if sign bit was 0, now is 1, there's overflow
                m_regs.pf = 1;
            }
            else {
                m_regs.pf = 0;
            }
            m_regs.xf = (m_regs.e >> 3) & 0x01;
            m_regs.hf = ((old_e & 0x0F) == 0x0F) ? 1 : 0; // inc only causes half carry if bottom nibble was 1111
            m_regs.yf = (m_regs.e >> 5) & 0x01;
            m_regs.zf = (m_regs.e == 0) ? 1 : 0;
            m_regs.sf = (m_regs.e >> 7) & 0x01;
            m_clock_cycles += 4;
        } break;
        case 0x1D: { // dec e
            m_regs.pc += 1;
            U8 old_e = m_regs.e;
            m_regs.e -= 1;
            m_regs.nf = 1;
            if ((old_e & 0x80) != 0 && (m_regs.e & 0x80) == 0) { // if sign bit was 1, now is 0, there's underflow
                m_regs.pf = 1;
            }
            else {
                m_regs.pf = 0;
            }
            m_regs.xf = (m_regs.e >> 3) & 0x01;
            m_regs.hf = ((old_e & 0x0F) != 0x00) ? 1 : 0; // dec will cause half carry if bottom nibble wasn't 0000
            m_regs.yf = (m_regs.e >> 5) & 0x01;
            m_regs.zf = (m_regs.e == 0) ? 1 : 0;
            m_regs.sf = (m_regs.e >> 7) & 0x01;
            m_clock_cycles += 4;
        } break;
        case 0x1E: { // ld e, n
            m_regs.pc += 1;
            m_regs.e = readMem(m_regs.pc);
            m_regs.pc += 1;
            m_clock_cycles += 7;
        } break;
        case 0x1F: { // rra
            m_regs.pc += 1;
            U1 old_cf = m_regs.cf;
            m_regs.cf = m_regs.a & 0x01;
            m_regs.a = (m_regs.a >> 1) | (old_cf << 7);
            m_regs.nf = 0;
            m_regs.hf = 0;
            m_regs.xf = (m_regs.a >> 3) & 1;
            m_regs.yf = (m_regs.a >> 5) & 1;
            m_clock_cycles += 4;
        } break;
        case 0x20: { // jr nz, d
            m_regs.pc += 1;
            U16 signed_offset = static_cast<U16>(readMem(m_regs.pc));
            m_regs.pc += 1;
            if ((signed_offset & 0x0080) != 0) { // if negative, make first 8 bits 0xFF
                signed_offset |= 0xFF00;
            }
            if (m_regs.zf == 0) {
                m_regs.pc += signed_offset;
                m_clock_cycles += 12;
            }
            else {
                m_clock_cycles += 7;
            }
        } break;
        case 0x21: { // ld hl, nn
            m_regs.pc += 1;
            m_regs.l = readMem(m_regs.pc);
            m_regs.pc += 1;
            m_regs.h = readMem(m_regs.pc);
            m_regs.pc += 1;
            m_clock_cycles += 10;
        } break;
        case 0x22: { // ld (nn), hl
            m_regs.pc += 1;
            U16 nn = readMem(m_regs.pc);
            m_regs.pc += 1;
            nn |= static_cast<U16>(readMem(m_regs.pc)) << 8;
            m_regs.pc += 1;
            writeMem(nn + 1, m_regs.h);
            writeMem(nn, m_regs.l);
            m_clock_cycles += 16;
        } break;
        case 0x23: { // inc hl
            m_regs.pc += 1;
            m_regs.hl += 1;
            m_clock_cycles += 6;
        } break;
        case 0x24: { // inc h
            m_regs.pc += 1;
            U8 old_h = m_regs.h;
            m_regs.h += 1;
            m_regs.nf = 0;
            if ((old_h & 0x80) == 0 && (m_regs.h & 0x80) != 0) { // if sign bit was 0, now is 1, there's overflow
                m_regs.pf = 1;
            }
            else {
                m_regs.pf = 0;
            }
            m_regs.xf = (m_regs.h >> 3) & 0x01;
            m_regs.hf = ((old_h & 0x0F) == 0x0F) ? 1 : 0; // inc only causes half carry if bottom nibble was 1111
            m_regs.yf = (m_regs.h >> 5) & 0x01;
            m_regs.zf = (m_regs.h == 0) ? 1 : 0;
            m_regs.sf = (m_regs.h >> 7) & 0x01;
            m_clock_cycles += 4;
        } break;
        case 0x25: { // dec h
            m_regs.pc += 1;
            U8 old_h = m_regs.h;
            m_regs.h -= 1;
            m_regs.nf = 1;
            if ((old_h & 0x80) != 0 && (m_regs.h & 0x80) == 0) { // if sign bit was 1, now is 0, there's underflow
                m_regs.pf = 1;
            }
            else {
                m_regs.pf = 0;
            }
            m_regs.xf = (m_regs.h >> 3) & 0x01;
            m_regs.hf = ((old_h & 0x0F) != 0x00) ? 1 : 0; // dec will cause half carry if bottom nibble wasn't 0000
            m_regs.yf = (m_regs.h >> 5) & 0x01;
            m_regs.zf = (m_regs.h == 0) ? 1 : 0;
            m_regs.sf = (m_regs.h >> 7) & 0x01;
            m_clock_cycles += 4;
        } break;
        case 0x26: { // ld h, n
            m_regs.pc += 1;
            m_regs.h = readMem(m_regs.pc);
            m_regs.pc += 1;
            m_clock_cycles += 7;
        } break;
        case 0x27: { // daa
            m_regs.pc += 1;

            // inputs: a, cf, nf, hf
            const U8 old_a = m_regs.a;
            U8 diff = 0x00;

            if (m_regs.a > 0x99 || m_regs.cf == 1) {
                diff |= 0x60;
                m_regs.cf = 1;
            }
            else {
                diff &= 0x0F;
                m_regs.cf = 0;
            }
            if ((m_regs.a & 0x0F) > 9 || m_regs.hf == 1) {
                diff |= 0x06;
            }
            else {
                diff &= 0xF0;
            }

            if (m_regs.nf == 0) {
                m_regs.a += diff;
            }
            else {
                m_regs.a -= diff;
            }

            m_regs.hf = ((old_a ^ m_regs.a) >> 4) & 1;
            m_regs.xf = (m_regs.a >> 3) & 1;
            m_regs.yf = (m_regs.a >> 5) & 1;
            m_regs.pf = getEvenParity(m_regs.a);
            m_regs.zf = (m_regs.a == 0) ? 1 : 0;
            m_regs.sf = (m_regs.a >> 7) & 1;
            // leave n

            m_clock_cycles += 4;
        } break;
        case 0x28: { // jr z, d
            m_regs.pc += 1;
            U16 signed_offset = static_cast<U16>(readMem(m_regs.pc));
            m_regs.pc += 1;
            if ((signed_offset & 0x0080) != 0) { // if negative, make first 8 bits 0xFF
                signed_offset |= 0xFF00;
            }
            if (m_regs.zf == 1) {
                m_regs.pc += signed_offset;
                m_clock_cycles += 12;
            }
            else {
                m_clock_cycles += 7;
            }
        } break;
        case 0x29: { // add hl, hl
            m_regs.pc += 1;
            if (static_cast<int>(m_regs.hl) + static_cast<int>(m_regs.hl) > 65535) {
                m_regs.cf = 1;
            }
            else {
                m_regs.cf = 0;
            }
            if ((m_regs.hl & 0x0FFF) + (m_regs.hl & 0x0FFF) > 0x0FFF) {
                m_regs.hf = 1;
            }
            else {
                m_regs.hf = 0;
            }
            m_regs.hl += m_regs.hl;
            m_regs.nf = 0;
            m_regs.xf = (m_regs.h >> 3) & 0x01;
            m_regs.yf = (m_regs.h >> 5) & 0x01;
            m_regs.zf = (m_regs.hl == 0) ? 1 : 0;
            m_clock_cycles += 11;
        } break;
        case 0x2A: { // ld hl, (nn)
            m_regs.pc += 1;
            U16 nn = readMem(m_regs.pc);
            m_regs.pc += 1;
            nn |= static_cast<U16>(readMem(m_regs.pc)) << 8;
            m_regs.pc += 1;
            m_regs.h = readMem(nn + 1);
            m_regs.l = readMem(nn);
            m_clock_cycles += 16;
        } break;
        case 0x2B: { // dec hl
            m_regs.pc += 1;
            m_regs.hl -= 1;
            m_clock_cycles += 6;
        } break;
        case 0x2C: { // inc l
            m_regs.pc += 1;
            U8 old_l = m_regs.l;
            m_regs.l += 1;
            m_regs.nf = 0;
            if ((old_l & 0x80) == 0 && (m_regs.l & 0x80) != 0) { // if sign bit was 0, now is 1, there's overflow
                m_regs.pf = 1;
            }
            else {
                m_regs.pf = 0;
            }
            m_regs.xf = (m_regs.l >> 3) & 0x01;
            m_regs.hf = ((old_l & 0x0F) == 0x0F) ? 1 : 0; // inc only causes half carry if bottom nibble was 1111
            m_regs.yf = (m_regs.l >> 5) & 0x01;
            m_regs.zf = (m_regs.l == 0) ? 1 : 0;
            m_regs.sf = (m_regs.l >> 7) & 0x01;
            m_clock_cycles += 4;
        } break;
        case 0x2D: { // dec l
            m_regs.pc += 1;
            U8 old_l = m_regs.l;
            m_regs.l -= 1;
            m_regs.nf = 1;
            if ((old_l & 0x80) != 0 && (m_regs.l & 0x80) == 0) { // if sign bit was 1, now is 0, there's underflow
                m_regs.pf = 1;
            }
            else {
                m_regs.pf = 0;
            }
            m_regs.xf = (m_regs.l >> 3) & 0x01;
            m_regs.hf = ((old_l & 0x0F) != 0x00) ? 1 : 0; // dec will cause half carry if bottom nibble wasn't 0000
            m_regs.yf = (m_regs.l >> 5) & 0x01;
            m_regs.zf = (m_regs.l == 0) ? 1 : 0;
            m_regs.sf = (m_regs.l >> 7) & 0x01;
            m_clock_cycles += 4;
        } break;
        case 0x2E: { // ld l, n
            m_regs.pc += 1;
            m_regs.l = readMem(m_regs.pc);
            m_regs.pc += 1;
            m_clock_cycles += 7;
        } break;
        case 0x2F: { // cpl
            m_regs.pc += 1;
            // a <- ~a
            m_regs.a = ~m_regs.a;
            m_regs.nf = 1;
            m_regs.xf = (m_regs.a >> 3) & 1;
            m_regs.hf = 1;
            m_regs.yf = (m_regs.a >> 5) & 1;
        } break;
        case 0x30: { // jr nc, d
            m_regs.pc += 1;
            U16 signed_offset = static_cast<U16>(readMem(m_regs.pc));
            m_regs.pc += 1;
            if ((signed_offset & 0x0080) != 0) { // if negative, make first 8 bits 0xFF
                signed_offset |= 0xFF00;
            }
            if (m_regs.cf == 0) {
                m_regs.pc += signed_offset;
                m_clock_cycles += 12;
            }
            else {
                m_clock_cycles += 7;
            }
        } break;
        case 0x31: { // ld sp, nn
            m_regs.pc += 1;
            m_regs.spl = readMem(m_regs.pc);
            m_regs.pc += 1;
            m_regs.sph = readMem(m_regs.pc);
            m_regs.pc += 1;
            m_clock_cycles += 10;
        } break;
        case 0x32: { // ld (nn), a
            m_regs.pc += 1;
            U16 nn = readMem(m_regs.pc);
            m_regs.pc += 1;
            nn |= static_cast<U16>(readMem(m_regs.pc)) << 8;
            m_regs.pc += 1;
            writeMem(nn, m_regs.a);
            m_clock_cycles += 13;
        } break;
        case 0x33: { // inc sp
            m_regs.pc += 1;
            m_regs.sp += 1;
            m_clock_cycles += 6;
        } break;
        case 0x34: { // inc (hl)
            m_regs.pc += 1;
            U8 n = readMem(m_regs.hl);
            const U8 old_n = n;
            n += 1;
            m_regs.nf = 0;
            if ((old_n & 0x80) == 0 && (n & 0x80) != 0) { // if sign bit was 0, now is 1, there's overflow
                m_regs.pf = 1;
            }
            else {
                m_regs.pf = 0;
            }
            m_regs.xf = (n >> 3) & 0x01;
            m_regs.hf = ((n & 0x0F) == 0x0F) ? 1 : 0; // inc only causes half carry if bottom nibble was 1111
            m_regs.yf = (n >> 5) & 0x01;
            m_regs.zf = (n == 0) ? 1 : 0;
            m_regs.sf = (n >> 7) & 0x01;
            // write back
            writeMem(m_regs.hl, n);
            m_clock_cycles += 11;
        } break;
        case 0x35: { // dec (hl)
            m_regs.pc += 1;
            U8 n = readMem(m_regs.hl);
            const U8 old_n = n;
            n -= 1;
            m_regs.nf = 1;
            if ((old_n & 0x80) != 0 && (n & 0x80) == 0) { // if sign bit was 1, now is 0, there's underflow
                m_regs.pf = 1;
            }
            else {
                m_regs.pf = 0;
            }
            m_regs.xf = (n >> 3) & 0x01;
            m_regs.hf = ((old_n & 0x0F) != 0x00) ? 1 : 0; // dec will cause half carry if bottom nibble wasn't 0000
            m_regs.yf = (n >> 5) & 0x01;
            m_regs.zf = (n == 0) ? 1 : 0;
            m_regs.sf = (n >> 7) & 0x01;
            // write back
            writeMem(m_regs.hl, n);
            m_clock_cycles += 11;
        } break;
        case 0x36: { // ld (hl), n
            m_regs.pc += 1;
            const U8 n = readMem(m_regs.pc);
            m_regs.pc += 1;
            writeMem(m_regs.hl, n);
            m_clock_cycles += 10;
        } break;
        case 0x37: { // scf
            m_regs.pc += 1;
            m_regs.cf = 1;
            m_regs.nf = 0;
            m_regs.xf = (m_regs.a >> 3) & 1;
            m_regs.hf = 0;
            m_regs.yf = (m_regs.a >> 5) & 1;
            m_clock_cycles += 4;
        } break;
        case 0x38: { // jr c, d
            m_regs.pc += 1;
            U16 signed_offset = static_cast<U16>(readMem(m_regs.pc));
            m_regs.pc += 1;
            if ((signed_offset & 0x0080) != 0) { // if negative, make first 8 bits 0xFF
                signed_offset |= 0xFF00;
            }
            if (m_regs.cf == 1) {
                m_regs.pc += signed_offset;
                m_clock_cycles += 12;
            }
            else {
                m_clock_cycles += 7;
            }
        } break;
        case 0x39: { // add hl, sp
            m_regs.pc += 1;
            if (static_cast<int>(m_regs.hl) + static_cast<int>(m_regs.sp) > 65535) {
                m_regs.cf = 1;
            }
            else {
                m_regs.cf = 0;
            }
            if ((m_regs.hl & 0x0FFF) + (m_regs.sp & 0x0FFF) > 0x0FFF) {
                m_regs.hf = 1;
            }
            else {
                m_regs.hf = 0;
            }
            m_regs.hl += m_regs.sp;
            m_regs.nf = 0;
            m_regs.xf = (m_regs.h >> 3) & 0x01;
            m_regs.yf = (m_regs.h >> 5) & 0x01;
            m_regs.zf = (m_regs.hl == 0) ? 1 : 0;
            m_clock_cycles += 11;
        } break;
        case 0x3A: { // ld a, (nn)
            m_regs.pc += 1;
            U16 nn = readMem(m_regs.pc);
            m_regs.pc += 1;
            nn |= static_cast<U16>(readMem(m_regs.pc)) << 8;
            m_regs.pc += 1;
            m_regs.a = readMem(nn);
            m_clock_cycles += 13;
        } break;
        case 0x3B: { // dec sp
            m_regs.pc += 1;
            m_regs.sp -= 1;
            m_clock_cycles += 6;
        } break;
        case 0x3C: { // inc a
            m_regs.pc += 1;
            const U8 old_a = m_regs.a;
            m_regs.a += 1;
            m_regs.nf = 0;
            if ((old_a & 0x80) == 0 && (m_regs.a & 0x80) != 0) { // if sign bit was 0, now is 1, there's overflow
                m_regs.pf = 1;
            }
            else {
                m_regs.pf = 0;
            }
            m_regs.xf = (m_regs.a >> 3) & 0x01;
            m_regs.hf = ((old_a & 0x0F) == 0x0F) ? 1 : 0; // inc only causes half carry if bottom nibble was 1111
            m_regs.yf = (m_regs.a >> 5) & 0x01;
            m_regs.zf = (m_regs.a == 0) ? 1 : 0;
            m_regs.sf = (m_regs.a >> 7) & 0x01;
            m_clock_cycles += 4;
        } break;
        case 0x3D: { // dec a
            m_regs.pc += 1;
            const U8 old_a = m_regs.a;
            m_regs.a -= 1;
            m_regs.nf = 1;
            if ((old_a & 0x80) != 0 && (m_regs.a & 0x80) == 0) { // if sign bit was 1, now is 0, there's underflow
                m_regs.pf = 1;
            }
            else {
                m_regs.pf = 0;
            }
            m_regs.xf = (m_regs.a >> 3) & 0x01;
            m_regs.hf = ((old_a & 0x0F) != 0x00) ? 1 : 0; // dec will cause half carry if bottom nibble wasn't 0000
            m_regs.yf = (m_regs.a >> 5) & 0x01;
            m_regs.zf = (m_regs.a == 0) ? 1 : 0;
            m_regs.sf = (m_regs.a >> 7) & 0x01;
            m_clock_cycles += 4;
        } break;
        case 0x3E: { // ld a, n
            m_regs.pc += 1;
            m_regs.a = readMem(m_regs.pc);
            m_regs.pc += 1;
            m_clock_cycles += 7;
        } break;
        case 0x3F: {               // ccf
            m_regs.pc += 1;
            m_regs.hf = m_regs.cf; // previously carry flag value
            m_regs.cf = ~m_regs.cf;
            m_regs.nf = 0;
            m_regs.xf = (m_regs.a >> 3) & 1;
            m_regs.yf = (m_regs.a >> 5) & 1;
            m_clock_cycles += 4;
        } break;
        case 0x40: { // ld b, b
            m_regs.pc += 1;
            m_regs.b = m_regs.b;
            m_clock_cycles += 4;
        } break;
        case 0x41: { // ld b, c
            m_regs.pc += 1;
            m_regs.b = m_regs.c;
            m_clock_cycles += 4;
        } break;
        case 0x42: { // ld b, d
            m_regs.pc += 1;
            m_regs.b = m_regs.d;
            m_clock_cycles += 4;
        } break;
        case 0x43: { // ld b, e
            m_regs.pc += 1;
            m_regs.b = m_regs.e;
            m_clock_cycles += 4;
        } break;
        case 0x44: { // ld b, h
            m_regs.pc += 1;
            m_regs.b = m_regs.h;
            m_clock_cycles += 4;
        } break;
        case 0x45: { // ld b, l
            m_regs.pc += 1;
            m_regs.b = m_regs.l;
            m_clock_cycles += 4;
        } break;
        case 0x46: { // ld b, (hl)
            m_regs.pc += 1;
            m_regs.b = readMem(m_regs.hl);
            m_clock_cycles += 7;
        } break;
        case 0x47: { // ld b, a
            m_regs.pc += 1;
            m_regs.b = m_regs.a;
            m_clock_cycles += 4;
        } break;
        case 0x48: { // ld c, b
            m_regs.pc += 1;
            m_regs.c = m_regs.b;
            m_clock_cycles += 4;
        } break;
        case 0x49: { // ld c, c
            m_regs.pc += 1;
            m_regs.c = m_regs.c;
            m_clock_cycles += 4;
        } break;
        case 0x4A: { // ld c, d
            m_regs.pc += 1;
            m_regs.c = m_regs.d;
            m_clock_cycles += 4;
        } break;
        case 0x4B: { // ld c, e
            m_regs.pc += 1;
            m_regs.c = m_regs.e;
            m_clock_cycles += 4;
        } break;
        case 0x4C: { // ld c, h
            m_regs.pc += 1;
            m_regs.c = m_regs.h;
            m_clock_cycles += 4;
        } break;
        case 0x4D: { // ld c, l
            m_regs.pc += 1;
            m_regs.c = m_regs.l;
            m_clock_cycles += 4;
        } break;
        case 0x4E: { // ld c, (hl)
            m_regs.pc += 1;
            m_regs.c = readMem(m_regs.hl);
            m_clock_cycles += 7;
        } break;
        case 0x4F: { // ld c, a
            m_regs.pc += 1;
            m_regs.c = m_regs.a;
            m_clock_cycles += 4;
        } break;
        case 0x50: { // ld d, b
            m_regs.pc += 1;
            m_regs.d = m_regs.b;
            m_clock_cycles += 4;
        } break;
        case 0x51: { // ld d, c
            m_regs.pc += 1;
            m_regs.d = m_regs.c;
            m_clock_cycles += 4;
        } break;
        case 0x52: { // ld d, d
            m_regs.pc += 1;
            m_regs.d = m_regs.d;
            m_clock_cycles += 4;
        } break;
        case 0x53: { // ld d, e
            m_regs.pc += 1;
            m_regs.d = m_regs.e;
            m_clock_cycles += 4;
        } break;
        case 0x54: { // ld d, h
            m_regs.pc += 1;
            m_regs.d = m_regs.h;
            m_clock_cycles += 4;
        } break;
        case 0x55: { // ld d, l
            m_regs.pc += 1;
            m_regs.d = m_regs.l;
            m_clock_cycles += 4;
        } break;
        case 0x56: { // ld d, (hl)
            m_regs.pc += 1;
            m_regs.d = readMem(m_regs.hl);
            m_clock_cycles += 7;
        } break;
        case 0x57: { // ld d, a
            m_regs.pc += 1;
            m_regs.d = m_regs.a;
            m_clock_cycles += 4;
        } break;
        case 0x58: { // ld e, b
            m_regs.pc += 1;
            m_regs.e = m_regs.b;
            m_clock_cycles += 4;
        } break;
        case 0x59: { // ld e, c
            m_regs.pc += 1;
            m_regs.e = m_regs.c;
            m_clock_cycles += 4;
        } break;
        case 0x5A: { // ld e, d
            m_regs.pc += 1;
            m_regs.e = m_regs.d;
            m_clock_cycles += 4;
        } break;
        case 0x5B: { // ld e, e
            m_regs.pc += 1;
            m_regs.e = m_regs.e;
            m_clock_cycles += 4;
        } break;
        case 0x5C: { // ld e, h
            m_regs.pc += 1;
            m_regs.e = m_regs.h;
            m_clock_cycles += 4;
        } break;
        case 0x5D: { // ld e, l
            m_regs.pc += 1;
            m_regs.e = m_regs.l;
            m_clock_cycles += 4;
        } break;
        case 0x5E: { // ld e, (hl)
            m_regs.pc += 1;
            m_regs.e = readMem(m_regs.hl);
            m_clock_cycles += 7;
        } break;
        case 0x5F: { // ld e, a
            m_regs.pc += 1;
            m_regs.e = m_regs.a;
            m_clock_cycles += 4;
        } break;
        case 0x60: { // ld h, b
            m_regs.pc += 1;
            m_regs.h = m_regs.b;
            m_clock_cycles += 4;
        } break;
        case 0x61: { // ld h, c
            m_regs.pc += 1;
            m_regs.h = m_regs.c;
            m_clock_cycles += 4;
        } break;
        case 0x62: { // ld h, d
            m_regs.pc += 1;
            m_regs.h = m_regs.d;
            m_clock_cycles += 4;
        } break;
        case 0x63: { // ld h, e
            m_regs.pc += 1;
            m_regs.h = m_regs.e;
            m_clock_cycles += 4;
        } break;
        case 0x64: { // ld h, h
            m_regs.pc += 1;
            m_regs.h = m_regs.h;
            m_clock_cycles += 4;
        } break;
        case 0x65: { // ld h, l
            m_regs.pc += 1;
            m_regs.h = m_regs.l;
            m_clock_cycles += 4;
        } break;
        case 0x66: { // ld h, (hl)
            m_regs.pc += 1;
            m_regs.h = readMem(m_regs.hl);
            m_clock_cycles += 7;
        } break;
        case 0x67: { // ld h, a
            m_regs.pc += 1;
            m_regs.h = m_regs.a;
            m_clock_cycles += 4;
        } break;
        case 0x68: { // ld l, b
            m_regs.pc += 1;
            m_regs.l = m_regs.b;
            m_clock_cycles += 4;
        } break;
        case 0x69: { // ld l, c
            m_regs.pc += 1;
            m_regs.l = m_regs.c;
            m_clock_cycles += 4;
        } break;
        case 0x6A: { // ld l, d
            m_regs.pc += 1;
            m_regs.l = m_regs.d;
            m_clock_cycles += 4;
        } break;
        case 0x6B: { // ld l, e
            m_regs.pc += 1;
            m_regs.l = m_regs.e;
            m_clock_cycles += 4;
        } break;
        case 0x6C: { // ld l, h
            m_regs.pc += 1;
            m_regs.l = m_regs.h;
            m_clock_cycles += 4;
        } break;
        case 0x6D: { // ld l, l
            m_regs.pc += 1;
            m_regs.l = m_regs.l;
            m_clock_cycles += 4;
        } break;
        case 0x6E: { // ld l, (hl)
            m_regs.pc += 1;
            m_regs.l = readMem(m_regs.hl);
            m_clock_cycles += 7;
        } break;
        case 0x6F: { // ld l, a
            m_regs.pc += 1;
            m_regs.l = m_regs.a;
            m_clock_cycles += 4;
        } break;
        case 0x70: { // ld (hl), b
            m_regs.pc += 1;
            writeMem(m_regs.hl, m_regs.b);
            m_regs.h = m_regs.b;
            m_clock_cycles += 7;
        } break;
        case 0x71: { // ld (hl), c
            m_regs.pc += 1;
            writeMem(m_regs.hl, m_regs.c);
            m_clock_cycles += 7;
        } break;
        case 0x72: { // ld (hl), d
            m_regs.pc += 1;
            writeMem(m_regs.hl, m_regs.d);
            m_clock_cycles += 7;
        } break;
        case 0x73: { // ld (hl), e
            m_regs.pc += 1;
            writeMem(m_regs.hl, m_regs.e);
            m_clock_cycles += 7;
        } break;
        case 0x74: { // ld (hl), h
            m_regs.pc += 1;
            writeMem(m_regs.hl, m_regs.h);
            m_clock_cycles += 7;
        } break;
        case 0x75: { // ld (hl), l
            m_regs.pc += 1;
            writeMem(m_regs.hl, m_regs.l);
            m_clock_cycles += 7;
        } break;
        case 0x76: { // halt
            /* don't increment PC to ensure this function re-executes until an interrupt is accepted.
               PC is incremented below in the interrupt code if an interrupt is accepted. */
            just_halted = true;
            m_clock_cycles += 4;
        } break;
        case 0x77: { // ld (hl), a
            m_regs.pc += 1;
            writeMem(m_regs.hl, m_regs.a);
            m_clock_cycles += 7;
        } break;
        case 0x78: { // ld a, b
            m_regs.pc += 1;
            m_regs.a = m_regs.b;
            m_clock_cycles += 4;
        } break;
        case 0x79: { // ld a, c
            m_regs.pc += 1;
            m_regs.a = m_regs.c;
            m_clock_cycles += 4;
        } break;
        case 0x7A: { // ld a, d
            m_regs.pc += 1;
            m_regs.a = m_regs.d;
            m_clock_cycles += 4;
        } break;
        case 0x7B: { // ld a, e
            m_regs.pc += 1;
            m_regs.a = m_regs.e;
            m_clock_cycles += 4;
        } break;
        case 0x7C: { // ld a, h
            m_regs.pc += 1;
            m_regs.a = m_regs.h;
            m_clock_cycles += 4;
        } break;
        case 0x7D: { // ld a, l
            m_regs.pc += 1;
            m_regs.a = m_regs.l;
            m_clock_cycles += 4;
        } break;
        case 0x7E: { // ld a, (hl)
            m_regs.pc += 1;
            m_regs.a = readMem(m_regs.hl);
            m_clock_cycles += 7;
        } break;
        case 0x7F: { // ld a, a
            m_regs.pc += 1;
            m_regs.a = m_regs.a;
            m_clock_cycles += 4;
        } break;

        case 0xED: { // Misc. instructions
            m_regs.pc += 1;
            U8 opcode2 = readMem(m_regs.pc);
            switch (opcode2) {
                case 0x45: { // retn
                    m_regs.pcl = readMem(m_regs.sp);
                    m_regs.sp += 1;
                    m_regs.pch = readMem(m_regs.sp);
                    m_regs.sp += 1;
                    m_regs.iff1 = m_regs.iff2;
                    m_clock_cycles += 14;
                } break;
                default:
                    unsupported();
            }
        } break;
        default:
            unsupported();
    }

    if (m_regs.ei_interrupt_block_counter > 0) {
        m_regs.ei_interrupt_block_counter -= 1;
    }

    if (nmi) { // check for NMI (higher priority than normal INT)
        if (just_halted) {
            // increment PC to exit halt state
            m_regs.pc += 1;
        }
        m_regs.iff1 = false;
        m_regs.sp -= 1;
        writeMem(m_regs.sp, m_regs.pch);
        m_regs.sp -= 1;
        writeMem(m_regs.sp, m_regs.pcl);
        m_regs.pch = 0x00;
        m_regs.pcl = 0x66;
        m_clock_cycles += 11;
        // no wait state inserted for NMI
    }
    else if (interrupt && m_regs.iff1 && m_regs.ei_interrupt_block_counter == 0) { // check for interrupt
        if (just_halted) {
            // increment PC to exit halt state
            m_regs.pc += 1;
        }
        m_regs.iff1 = false;
        m_regs.iff2 = false;
        switch (m_regs.im) {
            case Registers::IM::IM0:
                unsupported();
            case Registers::IM::IM1:
                m_regs.sp -= 1;
                writeMem(m_regs.sp, m_regs.pch);
                m_regs.sp -= 1;
                writeMem(m_regs.sp, m_regs.pcl);
                m_regs.pch = 0x00;
                m_regs.pcl = 0x38;
                m_clock_cycles += 11;
                m_clock_cycles += 2; // 2 wait states added for interrupts
                break;
            case Registers::IM::IM2:
                unsupported();
            default:
                assert(false);
        }
    }

    return m_clock_cycles;
}

Registers& Z80::getRegisters() { return m_regs; }

int64_t Z80::getClockCycles() const { return m_clock_cycles; }

/* ensures that indices overflow and underflow properly */
U8 Z80::readMem(U16 addr) const { return m_cpu_mem[addr]; }

void Z80::writeMem(U16 addr, U8 data) const { m_cpu_mem[addr] = data; }

std::shared_ptr<std::vector<U8>> Z80::getSystemMem() const { return m_system_mem; }

} // namespace z80cpu