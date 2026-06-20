// clang-format off

#include "pch.h"
#include "CppUnitTest.h"

#include "z80cpu/z80.h"

#include <Windows.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace test_z80cpu
{
	TEST_CLASS(Test_Z80)
	{
	public:
		
		TEST_METHOD(z80_construct) {
			z80cpu::Z80 myCPU;
		}

		TEST_METHOD(z80_construct_mem)
        {
            auto mem = std::make_shared<std::vector<z80cpu::U8>>(65536);
			z80cpu::Z80 myCPU(mem);
		}

		TEST_METHOD(z80_construct_mem_offset)
        {
            auto mem = std::make_shared<std::vector<z80cpu::U8>>(65536 * 2);
            z80cpu::Z80 myCPU(mem, mem->begin() + 65536);
        }

		TEST_METHOD(z80_run)
		{
			z80cpu::Z80 myCPU;
			int64_t cycles = myCPU.run(false, false);
			Assert::IsTrue(cycles > 0, L"run() must not return 0 cycles");
			Assert::IsTrue(cycles % 4 == 0, L"run() must return a multiple of 4 cycles");
		}

	};

	TEST_CLASS(Test_Registers)
	{
	public:
		TEST_METHOD(register_byte_access) {
			z80cpu::Registers regs{};
			regs.af = 0x00FF;
			Assert::IsTrue(regs.f == 0xFF, L"Register union order is backwards");
			regs.s_af = 0x00FF;
			Assert::IsTrue(regs.s_f == 0xFF, L"Register union order is backwards");
			regs.bc = 0x00FF;
			Assert::IsTrue(regs.c == 0xFF, L"Register union order is backwards");
			regs.s_bc = 0x00FF;
			Assert::IsTrue(regs.s_c == 0xFF, L"Register union order is backwards");
			regs.de = 0x00FF;
			Assert::IsTrue(regs.e == 0xFF, L"Register union order is backwards");
			regs.s_de = 0x00FF;
			Assert::IsTrue(regs.s_e == 0xFF, L"Register union order is backwards");
			regs.hl = 0x00FF;
			Assert::IsTrue(regs.l == 0xFF, L"Register union order is backwards");
			regs.s_hl = 0x00FF;
			Assert::IsTrue(regs.s_l == 0xFF, L"Register union order is backwards");
		}
	};

	TEST_CLASS(Test_Instructions)
	{
	public:
		TEST_METHOD(op_00) { // nop
			z80cpu::Z80 z80;
			z80.writeMem(0x0000, 0x00);
			z80.run(false, false);

			z80cpu::Registers regs = z80.getRegisters();
			Assert::IsTrue(regs.pc == 0x0001);
			Assert::IsTrue(z80.getClockCycles() == 4);
		}
		TEST_METHOD(op_01) { // ld bc, $1234
			z80cpu::Z80 z80;
			z80.writeMem(0x0000, 0x01);
			z80.writeMem(0x0001, 0x34);
			z80.writeMem(0x0002, 0x12);
			z80.run(false, false);

			z80cpu::Registers regs = z80.getRegisters();
			Assert::IsTrue(regs.pc == 0x0003);
			Assert::IsTrue(regs.bc == 0x1234);
			Assert::IsTrue(z80.getClockCycles() == 10);
		}
		TEST_METHOD(op_02) { // ld (bc), a
			z80cpu::Z80 z80;
			z80cpu::Registers& regs = z80.getRegisters();
			regs.a = 0x88;
			regs.bc = 0x1234;
			z80.writeMem(0x0000, 0x02);
			z80.run(false, false);

			Assert::IsTrue(regs.pc == 0x0001);
			Assert::IsTrue(regs.bc == 0x1234);
			Assert::IsTrue(regs.a == 0x88);
			Assert::IsTrue(z80.readMem(0x1234) == 0x88);
			Assert::IsTrue(z80.getClockCycles() == 7);
		}
		TEST_METHOD(op_03) { // inc bc
			z80cpu::Z80 z80;
			z80cpu::Registers& regs = z80.getRegisters();
			regs.bc = 0xFFFF;
			z80.writeMem(0x0000, 0x03);
			z80.run(false, false);

			Assert::IsTrue(regs.pc == 0x0001);
			Assert::IsTrue(regs.bc == 0x0000);
			Assert::IsTrue(z80.getClockCycles() == 6);
		}
		TEST_METHOD(op_04) { // inc b
			z80cpu::Z80 z80;
			z80cpu::Registers& regs = z80.getRegisters();

			regs.b = 0x0F;
			z80.writeMem(0x0000, 0x04);
			z80.run(false, false);
			Assert::IsTrue(regs.pc == 0x0001);
			Assert::IsTrue(regs.b == 0x10);
			Assert::IsTrue(regs.nf == 0);
			Assert::IsTrue(regs.pf == 0);
			Assert::IsTrue(regs.xf == 0);
			Assert::IsTrue(regs.hf == 1);
			Assert::IsTrue(regs.yf == 0);
			Assert::IsTrue(regs.zf == 0);
			Assert::IsTrue(regs.sf == 0);
			Assert::IsTrue(z80.getClockCycles() == 4);
			
			regs.b = 0x7F; // 127
			z80.writeMem(0x0001, 0x04);
			z80.run(false, false);
			Assert::IsTrue(regs.pc == 0x0002);
			Assert::IsTrue(regs.b == 0x80); // 128 (-128)
			Assert::IsTrue(regs.nf == 0);
			Assert::IsTrue(regs.pf == 1); // 2c overflow
			Assert::IsTrue(regs.xf == 0);
			Assert::IsTrue(regs.hf == 1);
			Assert::IsTrue(regs.yf == 0);
			Assert::IsTrue(regs.zf == 0);
			Assert::IsTrue(regs.sf == 1);
			Assert::IsTrue(z80.getClockCycles() == 8);
		}
		TEST_METHOD(op_05) { // dec b
			z80cpu::Z80 z80;
			z80cpu::Registers& regs = z80.getRegisters();

			regs.b = 0x80; // -128
			z80.writeMem(0x0000, 0x05);
			z80.run(false, false);
			Assert::IsTrue(regs.pc == 0x0001);
			Assert::IsTrue(regs.b == 0x7F); // 127
			Assert::IsTrue(regs.nf == 1); // op is subtraction
			Assert::IsTrue(regs.pf == 1); // underflow
			Assert::IsTrue(regs.xf == 1); // bit 3 set
			Assert::IsTrue(regs.hf == 0); // no half carry
			Assert::IsTrue(regs.yf == 1); // bit 5 set
			Assert::IsTrue(regs.zf == 0); // not zero
			Assert::IsTrue(regs.sf == 0); // sign bit not set
			Assert::IsTrue(z80.getClockCycles() == 4);
			
			regs.b = 0xFF; // -1
			z80.writeMem(0x0001, 0x05);
			z80.run(false, false);
			Assert::IsTrue(regs.pc == 0x0002);
			Assert::IsTrue(regs.b == 0xFE); // -2
			Assert::IsTrue(regs.nf == 1);
			Assert::IsTrue(regs.pf == 0); // no underflow
			Assert::IsTrue(regs.xf == 1); // bit 3 set
			Assert::IsTrue(regs.hf == 1); // half carry
			Assert::IsTrue(regs.yf == 1); // bit 5 set
			Assert::IsTrue(regs.zf == 0); // not zero
			Assert::IsTrue(regs.sf == 1); // sign bit set
			Assert::IsTrue(z80.getClockCycles() == 8);
		}
		TEST_METHOD(op_06) { // ld b, n
			z80cpu::Z80 z80;
			z80cpu::Registers& regs = z80.getRegisters();

			z80.writeMem(0x0000, 0x06);
			z80.writeMem(0x0001, 0xCD);
			z80.run(false, false);

			Assert::IsTrue(regs.pc == 0x0002);
			Assert::IsTrue(regs.b == 0xCD);
			Assert::IsTrue(z80.getClockCycles() == 7);
		}
		TEST_METHOD(op_07) { // rlca
			z80cpu::Z80 z80;
			z80cpu::Registers& regs = z80.getRegisters();

			regs.a = 0b10101111;
			z80.writeMem(0x0000, 0x07);
			z80.run(false, false);

			Assert::IsTrue(regs.pc == 0x0001);
			Assert::IsTrue(regs.a == 0b01011111);
			Assert::IsTrue(regs.cf == 1);
			Assert::IsTrue(regs.nf == 0);
			Assert::IsTrue(regs.xf == 1);
			Assert::IsTrue(regs.hf == 0);
			Assert::IsTrue(regs.yf == 0);
			Assert::IsTrue(z80.getClockCycles() == 4);
		}
		TEST_METHOD(op_08) { // ex af, af'
			z80cpu::Z80 z80;
			z80cpu::Registers& regs = z80.getRegisters();

			regs.af = 0x1234;
			regs.s_af = 0xCAFE;
			z80.writeMem(0x0000, 0x08);
			z80.run(false, false);

			Assert::IsTrue(regs.pc == 0x0001);
			Assert::IsTrue(regs.a == 0xCA);
			Assert::IsTrue(regs.f == 0xFE);
			Assert::IsTrue(regs.s_a == 0x12);
			Assert::IsTrue(regs.s_f == 0x34);
			Assert::IsTrue(z80.getClockCycles() == 4);
		}
		TEST_METHOD(op_09) { // add hl, bc
			z80cpu::Z80 z80;
			z80cpu::Registers& regs = z80.getRegisters();

			// test half carry

			regs.hl = 0x1234;
			regs.bc = 0xCAFE;
			regs.af = 0x0000; // reset all flags
			z80.writeMem(0x0000, 0x09);
			z80.run(false, false);

			Assert::IsTrue(regs.pc == 0x0001);
			Assert::IsTrue(regs.hl == 0xDD32);
			Assert::IsTrue(regs.bc == 0xCAFE);
			Assert::IsTrue(regs.cf == 0);
			Assert::IsTrue(regs.nf == 0);
			Assert::IsTrue(regs.pf == 0);
			Assert::IsTrue(regs.xf == 1);
			Assert::IsTrue(regs.hf == 0);
			Assert::IsTrue(regs.yf == 0);
			Assert::IsTrue(regs.zf == 0);
			Assert::IsTrue(regs.sf == 0);
			Assert::IsTrue(z80.getClockCycles() == 11);

			regs.hl = 0xCAFE;
			regs.bc = 0xC0DE;
			regs.af = 0x0000; // reset all flags
			z80.writeMem(0x0001, 0x09);
			z80.run(false, false);

			Assert::IsTrue(regs.pc == 0x0002);
			Assert::IsTrue(regs.hl == 0x8BDC);
			Assert::IsTrue(regs.bc == 0xC0DE);
			Assert::IsTrue(regs.cf == 1);
			Assert::IsTrue(regs.nf == 0);
			Assert::IsTrue(regs.pf == 0);
			Assert::IsTrue(regs.xf == 1);
			Assert::IsTrue(regs.hf == 0);
			Assert::IsTrue(regs.yf == 0);
			Assert::IsTrue(regs.zf == 0);
			Assert::IsTrue(regs.sf == 0);
			Assert::IsTrue(z80.getClockCycles() == 22);
		}
		TEST_METHOD(op_0A) { // ld a, (bc)
			z80cpu::Z80 z80;
			z80cpu::Registers& regs = z80.getRegisters();

			regs.bc = 0xFFFF;
			z80.writeMem(0x0000, 0x0A);
			z80.writeMem(0xFFFF, 0xCE);
			z80.run(false, false);

			Assert::IsTrue(regs.pc == 0x0001);
			Assert::IsTrue(regs.a == 0xCE);
			Assert::IsTrue(regs.bc == 0xFFFF);
			Assert::IsTrue(z80.getClockCycles() == 7);
		}
		TEST_METHOD(op_0B) { // dec bc
			z80cpu::Z80 z80;
			z80cpu::Registers& regs = z80.getRegisters();
			regs.bc = 0x0000;
			z80.writeMem(0x0000, 0x0B);
			z80.run(false, false);

			Assert::IsTrue(regs.pc == 0x0001);
			Assert::IsTrue(regs.bc == 0xFFFF);
			Assert::IsTrue(z80.getClockCycles() == 6);
		}
		TEST_METHOD(op_0C) { // inc c
			z80cpu::Z80 z80;
			z80cpu::Registers& regs = z80.getRegisters();

			regs.c = 0x0F;
			z80.writeMem(0x0000, 0x0C);
			z80.run(false, false);
			Assert::IsTrue(regs.pc == 0x0001);
			Assert::IsTrue(regs.c == 0x10);
			Assert::IsTrue(regs.nf == 0);
			Assert::IsTrue(regs.pf == 0);
			Assert::IsTrue(regs.xf == 0);
			Assert::IsTrue(regs.hf == 1);
			Assert::IsTrue(regs.yf == 0);
			Assert::IsTrue(regs.zf == 0);
			Assert::IsTrue(regs.sf == 0);
			Assert::IsTrue(z80.getClockCycles() == 4);
			
			regs.c = 0x7F; // 127
			z80.writeMem(0x0001, 0x0C);
			z80.run(false, false);
			Assert::IsTrue(regs.pc == 0x0002);
			Assert::IsTrue(regs.c == 0x80); // 128 (-128)
			Assert::IsTrue(regs.nf == 0);
			Assert::IsTrue(regs.pf == 1); // 2c overflow
			Assert::IsTrue(regs.xf == 0);
			Assert::IsTrue(regs.hf == 1);
			Assert::IsTrue(regs.yf == 0);
			Assert::IsTrue(regs.zf == 0);
			Assert::IsTrue(regs.sf == 1);
			Assert::IsTrue(z80.getClockCycles() == 8);
		}
		TEST_METHOD(op_0D) { // dec c
			z80cpu::Z80 z80;
			z80cpu::Registers& regs = z80.getRegisters();

			regs.c = 0x80; // -128
			z80.writeMem(0x0000, 0x0D);
			z80.run(false, false);
			Assert::IsTrue(regs.pc == 0x0001);
			Assert::IsTrue(regs.c == 0x7F); // 127
			Assert::IsTrue(regs.nf == 1); // op is subtraction
			Assert::IsTrue(regs.pf == 1); // underflow
			Assert::IsTrue(regs.xf == 1); // bit 3 set
			Assert::IsTrue(regs.hf == 0); // no half carry
			Assert::IsTrue(regs.yf == 1); // bit 5 set
			Assert::IsTrue(regs.zf == 0); // not zero
			Assert::IsTrue(regs.sf == 0); // sign bit not set
			Assert::IsTrue(z80.getClockCycles() == 4);
			
			regs.c = 0xFF; // -1
			z80.writeMem(0x0001, 0x0D);
			z80.run(false, false);
			Assert::IsTrue(regs.pc == 0x0002);
			Assert::IsTrue(regs.c == 0xFE); // -2
			Assert::IsTrue(regs.nf == 1);
			Assert::IsTrue(regs.pf == 0); // no underflow
			Assert::IsTrue(regs.xf == 1); // bit 3 set
			Assert::IsTrue(regs.hf == 1); // half carry
			Assert::IsTrue(regs.yf == 1); // bit 5 set
			Assert::IsTrue(regs.zf == 0); // not zero
			Assert::IsTrue(regs.sf == 1); // sign bit set
			Assert::IsTrue(z80.getClockCycles() == 8);
		}
		TEST_METHOD(op_0E) { // ld c, n
			z80cpu::Z80 z80;
			z80cpu::Registers& regs = z80.getRegisters();

			z80.writeMem(0x0000, 0x0E);
			z80.writeMem(0x0001, 0xCD);
			z80.run(false, false);

			Assert::IsTrue(regs.pc == 0x0002);
			Assert::IsTrue(regs.c == 0xCD);
			Assert::IsTrue(z80.getClockCycles() == 7);
		}
		TEST_METHOD(op_0F) { // rrca
			z80cpu::Z80 z80;
			z80cpu::Registers& regs = z80.getRegisters();

			regs.a = 0b10101111;
			z80.writeMem(0x0000, 0x0F);
			z80.run(false, false);

			Assert::IsTrue(regs.pc == 0x0001);
			Assert::IsTrue(regs.a == 0b11010111);
			Assert::IsTrue(regs.cf == 1);
			Assert::IsTrue(regs.nf == 0);
			Assert::IsTrue(regs.xf == 0);
			Assert::IsTrue(regs.hf == 0);
			Assert::IsTrue(regs.yf == 0);
			Assert::IsTrue(z80.getClockCycles() == 4);
		}
		TEST_METHOD(op_10) { // djnz d
			z80cpu::Z80 z80;
			z80cpu::Registers& regs = z80.getRegisters();

			// first test when b = 1
			regs.b = 1;
			z80.writeMem(0x0000, 0x10); // djnz $20
			z80.writeMem(0x0001, 0x20 - 2);
			// inc pc by 0x20 if b != 0
			z80.run(false, false);

			Assert::IsTrue(regs.pc == 0x0002); // check it didn't jump
			Assert::IsTrue(regs.b == 0); // b is decremented
			Assert::IsTrue(z80.getClockCycles() == 8);

			// now test when b = 0, it will jump this time
			z80.writeMem(0x0002, 0x10);
			z80.writeMem(0x0003, 0x20 - 2);
			z80.run(false, false);

			Assert::IsTrue(regs.pc == 0x0022); // check it did jump
			Assert::IsTrue(regs.b == 0xFF); // b is decremented
			Assert::IsTrue(z80.getClockCycles() == 21);
		}
		TEST_METHOD(op_11) { // ld de, nn
			z80cpu::Z80 z80;
			z80cpu::Registers& regs = z80.getRegisters();

			// first test when b = 1
			regs.de = 0xFFFF;
			z80.writeMem(0x0000, 0x11); // ld de, 12345
			const z80cpu::U16 nn = 12345;
			z80.writeMem(0x0001, nn & 0xFF);
			z80.writeMem(0x0002, (nn >> 8) & 0xFF);
			z80.run(false, false);

			Assert::IsTrue(regs.pc == 0x0003);
			Assert::IsTrue(regs.de == 12345);
			Assert::IsTrue(z80.getClockCycles() == 10);
		}
		TEST_METHOD(op_12) { // ld (de), a
			z80cpu::Z80 z80;
			z80cpu::Registers& regs = z80.getRegisters();
			regs.a = 0x88;
			regs.de = 0x1234;
			z80.writeMem(0x0000, 0x12);
			z80.run(false, false);

			Assert::IsTrue(regs.pc == 0x0001);
			Assert::IsTrue(regs.de == 0x1234);
			Assert::IsTrue(regs.a == 0x88);
			Assert::IsTrue(z80.readMem(0x1234) == 0x88);
			Assert::IsTrue(z80.getClockCycles() == 7);
		}
		TEST_METHOD(op_13) { // inc de
			z80cpu::Z80 z80;
			z80cpu::Registers& regs = z80.getRegisters();
			regs.de = 0xFFFF;
			z80.writeMem(0x0000, 0x13);
			z80.run(false, false);

			Assert::IsTrue(regs.pc == 0x0001);
			Assert::IsTrue(regs.de == 0x0000);
			Assert::IsTrue(z80.getClockCycles() == 6);
		}
		TEST_METHOD(op_14) { // inc d
			z80cpu::Z80 z80;
			z80cpu::Registers& regs = z80.getRegisters();

			regs.d = 0x0F;
			z80.writeMem(0x0000, 0x14);
			z80.run(false, false);
			Assert::IsTrue(regs.pc == 0x0001);
			Assert::IsTrue(regs.d == 0x10);
			Assert::IsTrue(regs.nf == 0);
			Assert::IsTrue(regs.pf == 0);
			Assert::IsTrue(regs.xf == 0);
			Assert::IsTrue(regs.hf == 1);
			Assert::IsTrue(regs.yf == 0);
			Assert::IsTrue(regs.zf == 0);
			Assert::IsTrue(regs.sf == 0);
			Assert::IsTrue(z80.getClockCycles() == 4);
			
			regs.d = 0x7F; // 127
			z80.writeMem(0x0001, 0x14);
			z80.run(false, false);
			Assert::IsTrue(regs.pc == 0x0002);
			Assert::IsTrue(regs.d == 0x80); // 128 (-128)
			Assert::IsTrue(regs.nf == 0);
			Assert::IsTrue(regs.pf == 1); // 2c overflow
			Assert::IsTrue(regs.xf == 0);
			Assert::IsTrue(regs.hf == 1);
			Assert::IsTrue(regs.yf == 0);
			Assert::IsTrue(regs.zf == 0);
			Assert::IsTrue(regs.sf == 1);
			Assert::IsTrue(z80.getClockCycles() == 8);
		}
		TEST_METHOD(op_15) { // dec d
			z80cpu::Z80 z80;
			z80cpu::Registers& regs = z80.getRegisters();

			regs.d = 0x80; // -128
			z80.writeMem(0x0000, 0x15);
			z80.run(false, false);
			Assert::IsTrue(regs.pc == 0x0001);
			Assert::IsTrue(regs.d == 0x7F); // 127
			Assert::IsTrue(regs.nf == 1); // op is subtraction
			Assert::IsTrue(regs.pf == 1); // underflow
			Assert::IsTrue(regs.xf == 1); // bit 3 set
			Assert::IsTrue(regs.hf == 0); // no half carry
			Assert::IsTrue(regs.yf == 1); // bit 5 set
			Assert::IsTrue(regs.zf == 0); // not zero
			Assert::IsTrue(regs.sf == 0); // sign bit not set
			Assert::IsTrue(z80.getClockCycles() == 4);
			
			regs.d = 0xFF; // -1
			z80.writeMem(0x0001, 0x15);
			z80.run(false, false);
			Assert::IsTrue(regs.pc == 0x0002);
			Assert::IsTrue(regs.d == 0xFE); // -2
			Assert::IsTrue(regs.nf == 1);
			Assert::IsTrue(regs.pf == 0); // no underflow
			Assert::IsTrue(regs.xf == 1); // bit 3 set
			Assert::IsTrue(regs.hf == 1); // half carry
			Assert::IsTrue(regs.yf == 1); // bit 5 set
			Assert::IsTrue(regs.zf == 0); // not zero
			Assert::IsTrue(regs.sf == 1); // sign bit set
			Assert::IsTrue(z80.getClockCycles() == 8);
		}
		TEST_METHOD(op_16) { // ld d, n
			z80cpu::Z80 z80;
			z80cpu::Registers& regs = z80.getRegisters();

			z80.writeMem(0x0000, 0x16);
			z80.writeMem(0x0001, 0xCD);
			z80.run(false, false);

			Assert::IsTrue(regs.pc == 0x0002);
			Assert::IsTrue(regs.d == 0xCD);
			Assert::IsTrue(z80.getClockCycles() == 7);
		}
		TEST_METHOD(op_17) { // rla
			z80cpu::Z80 z80;
			z80cpu::Registers& regs = z80.getRegisters();

			regs.cf = 0;
			regs.a = 0b10101111;
			z80.writeMem(0x0000, 0x17);
			z80.run(false, false);

			Assert::IsTrue(regs.pc == 0x0001);
			Assert::IsTrue(regs.a == 0b01011110);
			Assert::IsTrue(regs.cf == 1);
			Assert::IsTrue(regs.nf == 0);
			Assert::IsTrue(regs.xf == 1);
			Assert::IsTrue(regs.hf == 0);
			Assert::IsTrue(regs.yf == 0);
			Assert::IsTrue(z80.getClockCycles() == 4);

			z80.writeMem(0x0001, 0x17);
			z80.run(false, false);
			Assert::IsTrue(regs.pc == 0x0002);
			Assert::IsTrue(regs.a == 0b10111101);
			Assert::IsTrue(regs.cf == 0);
			Assert::IsTrue(regs.nf == 0);
			Assert::IsTrue(regs.xf == 1);
			Assert::IsTrue(regs.hf == 0);
			Assert::IsTrue(regs.yf == 1);
			Assert::IsTrue(z80.getClockCycles() == 8);
		}
		TEST_METHOD(op_18) { // jr d
			z80cpu::Z80 z80;
			z80cpu::Registers& regs = z80.getRegisters();

			z80.writeMem(0x0000, 0x18); // jr $20
			z80.writeMem(0x0001, 0x20 - 2);
			z80.run(false, false);

			Assert::IsTrue(regs.pc == 0x0020); // check it jumped
			Assert::IsTrue(z80.getClockCycles() == 12);
		}
		TEST_METHOD(op_19) { // add hl, de
			z80cpu::Z80 z80;
			z80cpu::Registers& regs = z80.getRegisters();

			// test half carry

			regs.hl = 0x1234;
			regs.de = 0xCAFE;
			regs.af = 0x0000; // reset all flags
			z80.writeMem(0x0000, 0x19);
			z80.run(false, false);

			Assert::IsTrue(regs.pc == 0x0001);
			Assert::IsTrue(regs.hl == 0xDD32);
			Assert::IsTrue(regs.de == 0xCAFE);
			Assert::IsTrue(regs.cf == 0);
			Assert::IsTrue(regs.nf == 0);
			Assert::IsTrue(regs.pf == 0);
			Assert::IsTrue(regs.xf == 1);
			Assert::IsTrue(regs.hf == 0);
			Assert::IsTrue(regs.yf == 0);
			Assert::IsTrue(regs.zf == 0);
			Assert::IsTrue(regs.sf == 0);
			Assert::IsTrue(z80.getClockCycles() == 11);

			regs.hl = 0xCAFE;
			regs.de = 0xC0DE;
			regs.af = 0x0000; // reset all flags
			z80.writeMem(0x0001, 0x19);
			z80.run(false, false);

			Assert::IsTrue(regs.pc == 0x0002);
			Assert::IsTrue(regs.hl == 0x8BDC);
			Assert::IsTrue(regs.de == 0xC0DE);
			Assert::IsTrue(regs.cf == 1);
			Assert::IsTrue(regs.nf == 0);
			Assert::IsTrue(regs.pf == 0);
			Assert::IsTrue(regs.xf == 1);
			Assert::IsTrue(regs.hf == 0);
			Assert::IsTrue(regs.yf == 0);
			Assert::IsTrue(regs.zf == 0);
			Assert::IsTrue(regs.sf == 0);
			Assert::IsTrue(z80.getClockCycles() == 22);
		}
		TEST_METHOD(op_1A) { // ld a, (de)
			z80cpu::Z80 z80;
			z80cpu::Registers& regs = z80.getRegisters();

			regs.de = 0xFFFF;
			z80.writeMem(0x0000, 0x1A);
			z80.writeMem(0xFFFF, 0xCE);
			z80.run(false, false);

			Assert::IsTrue(regs.pc == 0x0001);
			Assert::IsTrue(regs.a == 0xCE);
			Assert::IsTrue(regs.de == 0xFFFF);
			Assert::IsTrue(z80.getClockCycles() == 7);
		}
		TEST_METHOD(op_1B) { // dec de
			z80cpu::Z80 z80;
			z80cpu::Registers& regs = z80.getRegisters();
			regs.de = 0x0000;
			z80.writeMem(0x0000, 0x1B);
			z80.run(false, false);

			Assert::IsTrue(regs.pc == 0x0001);
			Assert::IsTrue(regs.de == 0xFFFF);
			Assert::IsTrue(z80.getClockCycles() == 6);
		}
		TEST_METHOD(op_1C) { // inc e
			z80cpu::Z80 z80;
			z80cpu::Registers& regs = z80.getRegisters();

			regs.e = 0x0F;
			z80.writeMem(0x0000, 0x1C);
			z80.run(false, false);
			Assert::IsTrue(regs.pc == 0x0001);
			Assert::IsTrue(regs.e == 0x10);
			Assert::IsTrue(regs.nf == 0);
			Assert::IsTrue(regs.pf == 0);
			Assert::IsTrue(regs.xf == 0);
			Assert::IsTrue(regs.hf == 1);
			Assert::IsTrue(regs.yf == 0);
			Assert::IsTrue(regs.zf == 0);
			Assert::IsTrue(regs.sf == 0);
			Assert::IsTrue(z80.getClockCycles() == 4);
			
			regs.e = 0x7F; // 127
			z80.writeMem(0x0001, 0x1C);
			z80.run(false, false);
			Assert::IsTrue(regs.pc == 0x0002);
			Assert::IsTrue(regs.e == 0x80); // 128 (-128)
			Assert::IsTrue(regs.nf == 0);
			Assert::IsTrue(regs.pf == 1); // 2c overflow
			Assert::IsTrue(regs.xf == 0);
			Assert::IsTrue(regs.hf == 1);
			Assert::IsTrue(regs.yf == 0);
			Assert::IsTrue(regs.zf == 0);
			Assert::IsTrue(regs.sf == 1);
			Assert::IsTrue(z80.getClockCycles() == 8);
		}
		TEST_METHOD(op_1D) { // dec e
			z80cpu::Z80 z80;
			z80cpu::Registers& regs = z80.getRegisters();

			regs.e = 0x80; // -128
			z80.writeMem(0x0000, 0x1D);
			z80.run(false, false);
			Assert::IsTrue(regs.pc == 0x0001);
			Assert::IsTrue(regs.e == 0x7F); // 127
			Assert::IsTrue(regs.nf == 1); // op is subtraction
			Assert::IsTrue(regs.pf == 1); // underflow
			Assert::IsTrue(regs.xf == 1); // bit 3 set
			Assert::IsTrue(regs.hf == 0); // no half carry
			Assert::IsTrue(regs.yf == 1); // bit 5 set
			Assert::IsTrue(regs.zf == 0); // not zero
			Assert::IsTrue(regs.sf == 0); // sign bit not set
			Assert::IsTrue(z80.getClockCycles() == 4);
			
			regs.e = 0xFF; // -1
			z80.writeMem(0x0001, 0x1D);
			z80.run(false, false);
			Assert::IsTrue(regs.pc == 0x0002);
			Assert::IsTrue(regs.e == 0xFE); // -2
			Assert::IsTrue(regs.nf == 1);
			Assert::IsTrue(regs.pf == 0); // no underflow
			Assert::IsTrue(regs.xf == 1); // bit 3 set
			Assert::IsTrue(regs.hf == 1); // half carry
			Assert::IsTrue(regs.yf == 1); // bit 5 set
			Assert::IsTrue(regs.zf == 0); // not zero
			Assert::IsTrue(regs.sf == 1); // sign bit set
			Assert::IsTrue(z80.getClockCycles() == 8);
		}
		TEST_METHOD(op_1E) { // ld e, n
			z80cpu::Z80 z80;
			z80cpu::Registers& regs = z80.getRegisters();

			z80.writeMem(0x0000, 0x1E);
			z80.writeMem(0x0001, 0xCD);
			z80.run(false, false);

			Assert::IsTrue(regs.pc == 0x0002);
			Assert::IsTrue(regs.e == 0xCD);
			Assert::IsTrue(z80.getClockCycles() == 7);
		}
		TEST_METHOD(op_1F) { // rra
			z80cpu::Z80 z80;
			z80cpu::Registers& regs = z80.getRegisters();

			regs.cf = 0;
			regs.a = 0b10111101;
			z80.writeMem(0x0000, 0x1F);
			z80.run(false, false);

			Assert::IsTrue(regs.pc == 0x0001);
			Assert::IsTrue(regs.a == 0b01011110);
			Assert::IsTrue(regs.cf == 1);
			Assert::IsTrue(regs.nf == 0);
			Assert::IsTrue(regs.xf == 1);
			Assert::IsTrue(regs.hf == 0);
			Assert::IsTrue(regs.yf == 0);
			Assert::IsTrue(z80.getClockCycles() == 4);

			z80.writeMem(0x0001, 0x1F);
			z80.run(false, false);
			Assert::IsTrue(regs.pc == 0x0002);
			Assert::IsTrue(regs.a == 0b10101111);
			Assert::IsTrue(regs.cf == 0);
			Assert::IsTrue(regs.nf == 0);
			Assert::IsTrue(regs.xf == 1);
			Assert::IsTrue(regs.hf == 0);
			Assert::IsTrue(regs.yf == 1);
			Assert::IsTrue(z80.getClockCycles() == 8);
		}
		TEST_METHOD(op_20) { // jr nz, d
			z80cpu::Z80 z80;
			z80cpu::Registers& regs = z80.getRegisters();

			// first test when ZF=0 (not zero)
			regs.zf = 0;
			z80.writeMem(0x0000, 0x20);
			z80.writeMem(0x0001, 0x20 - 2);
			// inc pc by 0x20
			z80.run(false, false);

			Assert::IsTrue(regs.pc == 0x0020); // check it did jump
			Assert::IsTrue(z80.getClockCycles() == 12);

			// test when ZF=1 (is zero)
			regs.zf = 1;
			z80.writeMem(0x0020, 0x20);
			z80.writeMem(0x0021, 0x20 - 2);
			z80.run(false, false);

			Assert::IsTrue(regs.pc == 0x0022); // check it didn't jump
			Assert::IsTrue(z80.getClockCycles() == 19);

			// test backwards jump
			regs.zf = 0;
			z80.writeMem(0x0022, 0x20);
			z80.writeMem(0x0023, static_cast<z80cpu::U8>(-0x22 - 2));
			z80.run(false, false);

			Assert::IsTrue(regs.pc == 0x0000);
			Assert::IsTrue(z80.getClockCycles() == 31);
		}
		TEST_METHOD(op_21) { // ld hl, nn
			z80cpu::Z80 z80;
			z80cpu::Registers& regs = z80.getRegisters();

			regs.hl = 0xFFFF;
			z80.writeMem(0x0000, 0x21);
			const z80cpu::U16 nn = 12345;
			z80.writeMem(0x0001, nn & 0xFF);
			z80.writeMem(0x0002, (nn >> 8) & 0xFF);
			z80.run(false, false);

			Assert::IsTrue(regs.pc == 0x0003);
			Assert::IsTrue(regs.hl == 12345);
			Assert::IsTrue(z80.getClockCycles() == 10);
		}
		TEST_METHOD(op_22) { // ld (nn), hl
			z80cpu::Z80 z80;
			z80cpu::Registers& regs = z80.getRegisters();

			regs.hl = 0xCAFE;
			z80.writeMem(0x0000, 0x22);
			const z80cpu::U16 nn = 12345;
			z80.writeMem(0x0001, nn & 0xFF);
			z80.writeMem(0x0002, (nn >> 8) & 0xFF);
			z80.run(false, false);

			Assert::IsTrue(regs.pc == 0x0003);
			Assert::IsTrue(regs.hl == 0xCAFE);
			Assert::IsTrue(z80.readMem(12345) == 0xFE);
			Assert::IsTrue(z80.readMem(12345 + 1) == 0xCA);
			Assert::IsTrue(z80.getClockCycles() == 16);
		}
		TEST_METHOD(op_23) { // inc hl
			z80cpu::Z80 z80;
			z80cpu::Registers& regs = z80.getRegisters();
			regs.hl = 0xFFFF;
			z80.writeMem(0x0000, 0x23);
			z80.run(false, false);

			Assert::IsTrue(regs.pc == 0x0001);
			Assert::IsTrue(regs.hl == 0x0000);
			Assert::IsTrue(z80.getClockCycles() == 6);
		}
		TEST_METHOD(op_24) { // inc h
			z80cpu::Z80 z80;
			z80cpu::Registers& regs = z80.getRegisters();

			regs.h = 0x0F;
			z80.writeMem(0x0000, 0x24);
			z80.run(false, false);
			Assert::IsTrue(regs.pc == 0x0001);
			Assert::IsTrue(regs.h == 0x10);
			Assert::IsTrue(regs.nf == 0);
			Assert::IsTrue(regs.pf == 0);
			Assert::IsTrue(regs.xf == 0);
			Assert::IsTrue(regs.hf == 1);
			Assert::IsTrue(regs.yf == 0);
			Assert::IsTrue(regs.zf == 0);
			Assert::IsTrue(regs.sf == 0);
			Assert::IsTrue(z80.getClockCycles() == 4);
			
			regs.h = 0x7F; // 127
			z80.writeMem(0x0001, 0x24);
			z80.run(false, false);
			Assert::IsTrue(regs.pc == 0x0002);
			Assert::IsTrue(regs.h == 0x80); // 128 (-128)
			Assert::IsTrue(regs.nf == 0);
			Assert::IsTrue(regs.pf == 1); // 2c overflow
			Assert::IsTrue(regs.xf == 0);
			Assert::IsTrue(regs.hf == 1);
			Assert::IsTrue(regs.yf == 0);
			Assert::IsTrue(regs.zf == 0);
			Assert::IsTrue(regs.sf == 1);
			Assert::IsTrue(z80.getClockCycles() == 8);
		}
	};
}
