/* test_decode - spot-check Z80 instruction lengths, control flow and operands
 * across the main table and the CB/ED/DD prefixes. */
#include "decode.h"
#include <stdio.h>

static int fails = 0;
#define CHECK(c) do { if (!(c)) { printf("FAIL: %s (line %d)\n", #c, __LINE__); fails++; } } while (0)

static z80_insn_t dec(const uint8_t *b, int n, uint16_t pc)
{
    z80_insn_t in;
    z80_decode(b, n, pc, &in);
    return in;
}

int main(void)
{
    /* LD HL,$9D95 */
    { uint8_t b[] = {0x21,0x95,0x9D}; z80_insn_t in = dec(b,3,0x9D95);
      CHECK(in.len == 3); CHECK(in.imm == 0x9D95); }

    /* JR $ (18 FE): target = pc + 2 + (-2) = pc */
    { uint8_t b[] = {0x18,0xFE}; z80_insn_t in = dec(b,2,0x4000);
      CHECK(in.len == 2); CHECK(in.cflow == CF_JMP); CHECK(in.target == 0x4000); }

    /* JR NZ,$+4 (20 02): conditional branch */
    { uint8_t b[] = {0x20,0x02}; z80_insn_t in = dec(b,2,0x4000);
      CHECK(in.len == 2); CHECK(in.cflow == CF_BRANCH); CHECK(in.target == 0x4004); }

    /* CALL $1234 */
    { uint8_t b[] = {0xCD,0x34,0x12}; z80_insn_t in = dec(b,3,0x4000);
      CHECK(in.len == 3); CHECK(in.cflow == CF_CALL); CHECK(in.target == 0x1234); }

    /* RET */
    { uint8_t b[] = {0xC9}; z80_insn_t in = dec(b,1,0x4000);
      CHECK(in.len == 1); CHECK(in.cflow == CF_RET); }

    /* RST 38h (FF) - a real 1-byte restart */
    { uint8_t b[] = {0xFF}; z80_insn_t in = dec(b,1,0x4000);
      CHECK(in.len == 1); CHECK(in.cflow == CF_RST); }

    /* RST 28h (EF) - a real restart on the Spectrum */
    { uint8_t b[] = {0xEF}; z80_insn_t in = dec(b,1,0x4000);
      CHECK(in.len == 1); CHECK(in.cflow == CF_RST); }

    /* HALT (76) */
    { uint8_t b[] = {0x76}; z80_insn_t in = dec(b,1,0x4000);
      CHECK(in.len == 1); CHECK(in.cflow == CF_STOP); }

    /* OUT ($10),A (D3 10) */
    { uint8_t b[] = {0xD3,0x10}; z80_insn_t in = dec(b,2,0x4000);
      CHECK(in.len == 2); CHECK(in.operand_kind == Z_PORT); CHECK(in.imm == 0x10); }

    /* BIT 7,(HL) (CB 7E) */
    { uint8_t b[] = {0xCB,0x7E}; z80_insn_t in = dec(b,2,0x4000);
      CHECK(in.len == 2); CHECK(in.prefix == ZP_CB); }

    /* LD A,(IX+4) (DD 7E 04) */
    { uint8_t b[] = {0xDD,0x7E,0x04}; z80_insn_t in = dec(b,3,0x4000);
      CHECK(in.len == 3); CHECK(in.prefix == ZP_DD); CHECK(in.disp == 4); }

    /* LDIR (ED B0) */
    { uint8_t b[] = {0xED,0xB0}; z80_insn_t in = dec(b,2,0x4000);
      CHECK(in.len == 2); CHECK(in.prefix == ZP_ED); }

    /* JP (HL) (E9): computed */
    { uint8_t b[] = {0xE9}; z80_insn_t in = dec(b,1,0x4000);
      CHECK(in.len == 1); CHECK(in.cflow == CF_JPHL); }

    /* BIT 0,(IX+1) (DD CB 01 46): double prefix, 4 bytes */
    { uint8_t b[] = {0xDD,0xCB,0x01,0x46}; z80_insn_t in = dec(b,4,0x4000);
      CHECK(in.len == 4); CHECK(in.prefix == ZP_DDCB); }

    printf(fails ? "test_decode: %d FAILED\n" : "test_decode: OK\n", fails);
    return fails ? 1 : 0;
}
