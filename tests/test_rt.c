/* test_rt - link the pacrecomp runtime and check the load-bearing Z80 flag
 * rules plus the guest-stack helpers. */
#include "pacrecomp/cpu.h"
#include "pacrecomp/mem.h"
#include "pacrecomp/recomp_rt.h"
#include <stdio.h>

static int fails = 0;
#define CHECK(c) do { if (!(c)) { printf("FAIL: %s (line %d)\n", #c, __LINE__); fails++; } } while (0)

int main(void)
{
    pac_cpu_reset();

    /* ADD A: half-carry out of bit 3 (0x0F + 0x01 = 0x10). */
    uint8_t r = pac_add8(0x0F, 0x01);
    CHECK(r == 0x10);
    CHECK(pac_f & PAC_FLAG_H);
    CHECK(!(pac_f & PAC_FLAG_N));

    /* ADD A: carry + zero (0xFF + 0x01 = 0x00). */
    r = pac_add8(0xFF, 0x01);
    CHECK(r == 0x00);
    CHECK(pac_f & PAC_FLAG_C);
    CHECK(pac_f & PAC_FLAG_Z);

    /* ADD A: signed overflow (0x7F + 0x01 = 0x80). */
    r = pac_add8(0x7F, 0x01);
    CHECK(r == 0x80);
    CHECK(pac_f & PAC_FLAG_PV);
    CHECK(pac_f & PAC_FLAG_S);

    /* AND: P/V is parity. 0x03 & 0x01 = 0x01 -> one bit set -> odd -> P=0. */
    pac_and8(0x03, 0x01);
    CHECK(!(pac_f & PAC_FLAG_PV));
    /* 0x03 & 0x03 = 0x03 -> two bits -> even -> P=1. */
    pac_and8(0x03, 0x03);
    CHECK(pac_f & PAC_FLAG_PV);

    /* INC must leave carry untouched: set C, then INC. */
    pac_cpu.af.b.lo = PAC_FLAG_C;
    pac_inc8(0x10);
    CHECK(pac_f & PAC_FLAG_C);

    /* SUB sets N. */
    pac_sub8(0x10, 0x01);
    CHECK(pac_f & PAC_FLAG_N);

    /* Guest stack round-trip through pac_mem (Pac-Man work RAM $4C00). */
    pac_cpu.sp.w = 0x4C00;
    pac_push16(0xBEEF);
    CHECK(pac_cpu.sp.w == 0x4BFE);
    CHECK(pac_pop16() == 0xBEEF);
    CHECK(pac_cpu.sp.w == 0x4C00);

    printf(fails ? "test_rt: %d FAILED\n" : "test_rt: OK\n", fails);
    return fails ? 1 : 0;
}
