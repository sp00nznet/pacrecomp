/* cpu.c - Z80 state + ALU/flag helpers. See cpu.h.
 *
 * Flag conventions implemented here follow "The Undocumented Z80 Documented":
 *  - H is the carry/borrow out of bit 3 (bit 11 for 16-bit ops).
 *  - P/V holds signed overflow for arithmetic and even-parity for logic/rotate.
 *  - N records whether the last op was a subtract (used by DAA).
 *  - X (bit 3) and Y (bit 5) are undocumented copies of result bits 3 and 5,
 *    except CP and BIT take them from the operand, and 16-bit ops take them
 *    from the high byte of the result. */
#include "pacrecomp/cpu.h"

pac_cpu_t pac_cpu;

void pac_cpu_reset(void) {
    /* Z80 reset: PC and the special regs clear; the rest is nominally
     * undefined but we zero it for determinism. SP is conventionally left as
     * the firmware sets it; the TI boot code loads it, so 0 is a safe start. */
    pac_cpu.af.w = pac_cpu.bc.w = pac_cpu.de.w = pac_cpu.hl.w = 0;
    pac_cpu.ix.w = pac_cpu.iy.w = pac_cpu.sp.w = pac_cpu.pc.w = 0;
    pac_cpu.af_.w = pac_cpu.bc_.w = pac_cpu.de_.w = pac_cpu.hl_.w = 0;
    pac_cpu.i = pac_cpu.r = 0;
    pac_cpu.iff1 = pac_cpu.iff2 = 0;
    pac_cpu.im = 0;
    pac_cpu.halted = 0;
}

/* Even parity: 1 when the number of set bits in v is even. */
static int pac_parity(uint8_t v) {
    v ^= (uint8_t)(v >> 4);
    v ^= (uint8_t)(v >> 2);
    v ^= (uint8_t)(v >> 1);
    return (~v) & 1;
}

/* --- 8-bit add/subtract --- */

uint8_t pac_add8(uint8_t a, uint8_t v) {
    unsigned r = (unsigned)a + v;
    uint8_t res = (uint8_t)r;
    uint8_t f = 0;
    f |= res & PAC_FLAG_S;
    if (res == 0)                                    f |= PAC_FLAG_Z;
    if (((a & 0x0F) + (v & 0x0F)) & 0x10)            f |= PAC_FLAG_H;
    if ((~(a ^ v) & (a ^ res)) & 0x80)               f |= PAC_FLAG_PV;
    if (r & 0x100)                                   f |= PAC_FLAG_C;
    f |= res & (PAC_FLAG_X | PAC_FLAG_Y);              /* N = 0 */
    pac_f = f;
    return res;
}

uint8_t pac_adc8(uint8_t a, uint8_t v) {
    unsigned c = (pac_f & PAC_FLAG_C) ? 1u : 0u;
    unsigned r = (unsigned)a + v + c;
    uint8_t res = (uint8_t)r;
    uint8_t f = 0;
    f |= res & PAC_FLAG_S;
    if (res == 0)                                    f |= PAC_FLAG_Z;
    if (((a & 0x0F) + (v & 0x0F) + c) & 0x10)        f |= PAC_FLAG_H;
    if ((~(a ^ v) & (a ^ res)) & 0x80)               f |= PAC_FLAG_PV;
    if (r & 0x100)                                   f |= PAC_FLAG_C;
    f |= res & (PAC_FLAG_X | PAC_FLAG_Y);              /* N = 0 */
    pac_f = f;
    return res;
}

uint8_t pac_sub8(uint8_t a, uint8_t v) {
    unsigned r = (unsigned)a - v;
    uint8_t res = (uint8_t)r;
    uint8_t f = PAC_FLAG_N;
    f |= res & PAC_FLAG_S;
    if (res == 0)                                    f |= PAC_FLAG_Z;
    if (((a & 0x0F) - (v & 0x0F)) & 0x10)            f |= PAC_FLAG_H;
    if (((a ^ v) & (a ^ res)) & 0x80)                f |= PAC_FLAG_PV;
    if (r & 0x100)                                   f |= PAC_FLAG_C;
    f |= res & (PAC_FLAG_X | PAC_FLAG_Y);
    pac_f = f;
    return res;
}

uint8_t pac_sbc8(uint8_t a, uint8_t v) {
    unsigned c = (pac_f & PAC_FLAG_C) ? 1u : 0u;
    unsigned r = (unsigned)a - v - c;
    uint8_t res = (uint8_t)r;
    uint8_t f = PAC_FLAG_N;
    f |= res & PAC_FLAG_S;
    if (res == 0)                                    f |= PAC_FLAG_Z;
    if (((a & 0x0F) - (v & 0x0F) - c) & 0x10)        f |= PAC_FLAG_H;
    if (((a ^ v) & (a ^ res)) & 0x80)                f |= PAC_FLAG_PV;
    if (r & 0x100)                                   f |= PAC_FLAG_C;
    f |= res & (PAC_FLAG_X | PAC_FLAG_Y);
    pac_f = f;
    return res;
}

void pac_cp8(uint8_t a, uint8_t v) {
    /* CP is SUB without storing the result; X/Y come from the operand v. */
    unsigned r = (unsigned)a - v;
    uint8_t res = (uint8_t)r;
    uint8_t f = PAC_FLAG_N;
    f |= res & PAC_FLAG_S;
    if (res == 0)                                    f |= PAC_FLAG_Z;
    if (((a & 0x0F) - (v & 0x0F)) & 0x10)            f |= PAC_FLAG_H;
    if (((a ^ v) & (a ^ res)) & 0x80)                f |= PAC_FLAG_PV;
    if (r & 0x100)                                   f |= PAC_FLAG_C;
    f |= v & (PAC_FLAG_X | PAC_FLAG_Y);
    pac_f = f;
}

/* --- 8-bit logic --- */

uint8_t pac_and8(uint8_t a, uint8_t v) {
    uint8_t res = a & v;
    uint8_t f = PAC_FLAG_H;                           /* AND sets H, clears C/N */
    f |= res & PAC_FLAG_S;
    if (res == 0)            f |= PAC_FLAG_Z;
    if (pac_parity(res))      f |= PAC_FLAG_PV;
    f |= res & (PAC_FLAG_X | PAC_FLAG_Y);
    pac_f = f;
    return res;
}

uint8_t pac_or8(uint8_t a, uint8_t v) {
    uint8_t res = a | v;
    uint8_t f = 0;                                   /* OR clears H/C/N */
    f |= res & PAC_FLAG_S;
    if (res == 0)            f |= PAC_FLAG_Z;
    if (pac_parity(res))      f |= PAC_FLAG_PV;
    f |= res & (PAC_FLAG_X | PAC_FLAG_Y);
    pac_f = f;
    return res;
}

uint8_t pac_xor8(uint8_t a, uint8_t v) {
    uint8_t res = a ^ v;
    uint8_t f = 0;                                   /* XOR clears H/C/N */
    f |= res & PAC_FLAG_S;
    if (res == 0)            f |= PAC_FLAG_Z;
    if (pac_parity(res))      f |= PAC_FLAG_PV;
    f |= res & (PAC_FLAG_X | PAC_FLAG_Y);
    pac_f = f;
    return res;
}

/* --- INC/DEC: carry is preserved --- */

uint8_t pac_inc8(uint8_t v) {
    uint8_t res = (uint8_t)(v + 1);
    uint8_t f = pac_f & PAC_FLAG_C;                    /* C untouched, N = 0 */
    f |= res & PAC_FLAG_S;
    if (res == 0)            f |= PAC_FLAG_Z;
    if ((v & 0x0F) == 0x0F)  f |= PAC_FLAG_H;
    if (v == 0x7F)           f |= PAC_FLAG_PV;        /* overflow 0x7F->0x80 */
    f |= res & (PAC_FLAG_X | PAC_FLAG_Y);
    pac_f = f;
    return res;
}

uint8_t pac_dec8(uint8_t v) {
    uint8_t res = (uint8_t)(v - 1);
    uint8_t f = (pac_f & PAC_FLAG_C) | PAC_FLAG_N;      /* C untouched, N = 1 */
    f |= res & PAC_FLAG_S;
    if (res == 0)            f |= PAC_FLAG_Z;
    if ((v & 0x0F) == 0x00)  f |= PAC_FLAG_H;
    if (v == 0x80)           f |= PAC_FLAG_PV;        /* overflow 0x80->0x7F */
    f |= res & (PAC_FLAG_X | PAC_FLAG_Y);
    pac_f = f;
    return res;
}

/* --- 16-bit add/subtract --- */

uint16_t pac_add16(uint16_t a, uint16_t v) {
    unsigned r = (unsigned)a + v;
    uint16_t res = (uint16_t)r;
    /* ADD HL,rr preserves S, Z, P/V. */
    uint8_t f = pac_f & (PAC_FLAG_S | PAC_FLAG_Z | PAC_FLAG_PV);
    if (((a & 0x0FFF) + (v & 0x0FFF)) & 0x1000)      f |= PAC_FLAG_H;
    if (r & 0x10000)                                 f |= PAC_FLAG_C;
    f |= (res >> 8) & (PAC_FLAG_X | PAC_FLAG_Y);       /* from high byte, N = 0 */
    pac_f = f;
    return res;
}

uint16_t pac_adc16(uint16_t a, uint16_t v) {
    unsigned c = (pac_f & PAC_FLAG_C) ? 1u : 0u;
    unsigned r = (unsigned)a + v + c;
    uint16_t res = (uint16_t)r;
    uint8_t f = 0;
    f |= (res >> 8) & PAC_FLAG_S;
    if (res == 0)                                       f |= PAC_FLAG_Z;
    if (((a & 0x0FFF) + (v & 0x0FFF) + c) & 0x1000)     f |= PAC_FLAG_H;
    if ((~(a ^ v) & (a ^ res)) & 0x8000)                f |= PAC_FLAG_PV;
    if (r & 0x10000)                                    f |= PAC_FLAG_C;
    f |= (res >> 8) & (PAC_FLAG_X | PAC_FLAG_Y);          /* N = 0 */
    pac_f = f;
    return res;
}

uint16_t pac_sbc16(uint16_t a, uint16_t v) {
    unsigned c = (pac_f & PAC_FLAG_C) ? 1u : 0u;
    unsigned r = (unsigned)a - v - c;
    uint16_t res = (uint16_t)r;
    uint8_t f = PAC_FLAG_N;
    f |= (res >> 8) & PAC_FLAG_S;
    if (res == 0)                                       f |= PAC_FLAG_Z;
    if (((a & 0x0FFF) - (v & 0x0FFF) - c) & 0x1000)     f |= PAC_FLAG_H;
    if (((a ^ v) & (a ^ res)) & 0x8000)                 f |= PAC_FLAG_PV;
    if (r & 0x10000)                                    f |= PAC_FLAG_C;
    f |= (res >> 8) & (PAC_FLAG_X | PAC_FLAG_Y);
    pac_f = f;
    return res;
}

/* --- CB-prefixed rotates/shifts: full S/Z/P flags, H=N=0, X/Y from result --- */

static void rot_flags(uint8_t res, unsigned carry) {
    uint8_t f = 0;
    f |= res & PAC_FLAG_S;
    if (res == 0)        f |= PAC_FLAG_Z;
    if (pac_parity(res))  f |= PAC_FLAG_PV;
    if (carry)           f |= PAC_FLAG_C;
    f |= res & (PAC_FLAG_X | PAC_FLAG_Y);
    pac_f = f;
}

uint8_t pac_rlc(uint8_t v) {
    unsigned c = (v >> 7) & 1;
    uint8_t res = (uint8_t)((v << 1) | c);
    rot_flags(res, c);
    return res;
}
uint8_t pac_rrc(uint8_t v) {
    unsigned c = v & 1;
    uint8_t res = (uint8_t)((v >> 1) | (c << 7));
    rot_flags(res, c);
    return res;
}
uint8_t pac_rl(uint8_t v) {
    unsigned c = (v >> 7) & 1;
    unsigned old = (pac_f & PAC_FLAG_C) ? 1u : 0u;
    uint8_t res = (uint8_t)((v << 1) | old);
    rot_flags(res, c);
    return res;
}
uint8_t pac_rr(uint8_t v) {
    unsigned c = v & 1;
    unsigned old = (pac_f & PAC_FLAG_C) ? 1u : 0u;
    uint8_t res = (uint8_t)((v >> 1) | (old << 7));
    rot_flags(res, c);
    return res;
}
uint8_t pac_sla(uint8_t v) {
    unsigned c = (v >> 7) & 1;
    uint8_t res = (uint8_t)(v << 1);
    rot_flags(res, c);
    return res;
}
uint8_t pac_sra(uint8_t v) {
    unsigned c = v & 1;
    uint8_t res = (uint8_t)((v >> 1) | (v & 0x80));   /* keep sign bit */
    rot_flags(res, c);
    return res;
}
uint8_t pac_sll(uint8_t v) {
    /* Undocumented SLL/SLS: shift left, force bit 0 to 1. */
    unsigned c = (v >> 7) & 1;
    uint8_t res = (uint8_t)((v << 1) | 1);
    rot_flags(res, c);
    return res;
}
uint8_t pac_srl(uint8_t v) {
    unsigned c = v & 1;
    uint8_t res = (uint8_t)(v >> 1);
    rot_flags(res, c);
    return res;
}

/* --- accumulator rotates (RLCA/RRCA/RLA/RRA): preserve S/Z/P, clear H/N,
 * set C and X/Y from the result --- */

static void acc_rot_flags(uint8_t res, unsigned carry) {
    uint8_t f = pac_f & (PAC_FLAG_S | PAC_FLAG_Z | PAC_FLAG_PV);
    if (carry) f |= PAC_FLAG_C;
    f |= res & (PAC_FLAG_X | PAC_FLAG_Y);              /* H = 0, N = 0 */
    pac_f = f;
}

uint8_t pac_rlca(uint8_t a) {
    unsigned c = (a >> 7) & 1;
    uint8_t res = (uint8_t)((a << 1) | c);
    acc_rot_flags(res, c);
    return res;
}
uint8_t pac_rrca(uint8_t a) {
    unsigned c = a & 1;
    uint8_t res = (uint8_t)((a >> 1) | (c << 7));
    acc_rot_flags(res, c);
    return res;
}
uint8_t pac_rla(uint8_t a) {
    unsigned c = (a >> 7) & 1;
    unsigned old = (pac_f & PAC_FLAG_C) ? 1u : 0u;
    uint8_t res = (uint8_t)((a << 1) | old);
    acc_rot_flags(res, c);
    return res;
}
uint8_t pac_rra(uint8_t a) {
    unsigned c = a & 1;
    unsigned old = (pac_f & PAC_FLAG_C) ? 1u : 0u;
    uint8_t res = (uint8_t)((a >> 1) | (old << 7));
    acc_rot_flags(res, c);
    return res;
}

/* --- DAA: correct the accumulator to packed BCD after an add/sub --- */

uint8_t pac_daa(uint8_t a) {
    int n = (pac_f & PAC_FLAG_N) != 0;
    int h = (pac_f & PAC_FLAG_H) != 0;
    int c = (pac_f & PAC_FLAG_C) != 0;
    uint8_t corr = 0;
    int newc = 0;
    if (h || (a & 0x0F) > 9) corr |= 0x06;
    if (c || a > 0x99)       { corr |= 0x60; newc = 1; }

    uint8_t res;
    int newh;
    if (n) {
        res  = (uint8_t)(a - corr);
        newh = h && ((a & 0x0F) < 6);               /* half-borrow */
    } else {
        res  = (uint8_t)(a + corr);
        newh = ((a & 0x0F) + (corr & 0x0F)) > 0x0F; /* half-carry */
    }

    uint8_t f = 0;
    f |= res & PAC_FLAG_S;
    if (res == 0)        f |= PAC_FLAG_Z;
    if (newh)            f |= PAC_FLAG_H;
    if (pac_parity(res))  f |= PAC_FLAG_PV;
    if (n)               f |= PAC_FLAG_N;             /* N preserved */
    if (newc)            f |= PAC_FLAG_C;
    f |= res & (PAC_FLAG_X | PAC_FLAG_Y);
    pac_f = f;
    return res;
}

/* --- BIT b,r: test a bit; Z reflects the bit, X/Y come from the operand --- */

void pac_bit(uint8_t bit, uint8_t v) {
    uint8_t isset = v & (uint8_t)(1u << bit);
    uint8_t f = (pac_f & PAC_FLAG_C) | PAC_FLAG_H;      /* C preserved, H set, N=0 */
    if (!isset) f |= PAC_FLAG_Z | PAC_FLAG_PV;         /* Z and parity together */
    if (bit == 7 && isset) f |= PAC_FLAG_S;           /* S only meaningful for b7 */
    f |= v & (PAC_FLAG_X | PAC_FLAG_Y);
    pac_f = f;
}
