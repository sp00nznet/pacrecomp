/* cpu.h - Zilog Z80 CPU state + ALU/flag helpers for recompiled TI-83/84+ code.
 *
 * The TI-83/84 Plus calculators run a Z80 at ~6/15 MHz. Recompiled routines
 * manipulate this state directly (register pairs, the shadow set, the flag
 * byte) and call pac_mem_read/pac_mem_write for memory and pac_port_in/out for
 * I/O. This is the standard Z80 programmer's model.
 *
 * The flag math in the pac_* ALU helpers is the load-bearing part of this
 * runtime: the Z80's half-carry, parity/overflow, add/subtract (N) flag, and
 * the undocumented X/Y bits (copies of result bits 3/5) must all be correct or
 * recompiled programs that branch on flags misbehave. See cpu.c. */
#ifndef PACRECOMP_CPU_H
#define PACRECOMP_CPU_H

#include <stdint.h>

/* A 16-bit register pair, addressable as the pair or as its two halves.
 * The Z80 is little-endian; in a pair like HL the "low" half is L and the
 * "high" half is H. We overlap a uint16_t with a {lo,hi} struct so the C
 * struct layout matches: byte 0 = low half, byte 1 = high half. This relies on
 * the common little-endian host layout for the overlap to read back as a
 * native uint16_t; the halves are always individually correct regardless. */
typedef union {
    uint16_t w;                     /* whole pair (e.g. HL)            */
    struct { uint8_t lo, hi; } b;   /* halves: lo=L/E/C/F, hi=H/D/B/A  */
} pac_reg16_t;

typedef struct {
    /* Main register set. The .b.hi / .b.lo halves give the named 8-bit regs:
     *   af: hi=A,  lo=F      bc: hi=B, lo=C
     *   de: hi=D,  lo=E      hl: hi=H, lo=L                         */
    pac_reg16_t af, bc, de, hl;
    pac_reg16_t ix, iy;              /* index registers                 */
    pac_reg16_t sp, pc;              /* stack pointer, program counter  */

    /* Shadow register set (EX AF,AF' and EXX swap these in).          */
    pac_reg16_t af_, bc_, de_, hl_;

    uint8_t i;                      /* interrupt vector base register  */
    uint8_t r;                      /* memory refresh counter          */
    uint8_t iff1, iff2;             /* interrupt enable flip-flops     */
    uint8_t im;                     /* interrupt mode (0,1,2)          */
    uint8_t halted;                 /* set by HALT, cleared by INT     */
} pac_cpu_t;

extern pac_cpu_t pac_cpu;

/* Convenience accessors for the live flag byte (F = low half of AF). */
#define pac_a (pac_cpu.af.b.hi)
#define pac_f (pac_cpu.af.b.lo)

/* Z80 flag bits in F. S/Z/H/P-V/N/C are documented; X and Y are the
 * undocumented bits 3 and 5, set to copies of result bits 3 and 5. */
#define PAC_FLAG_C  0x01   /* carry                                  */
#define PAC_FLAG_N  0x02   /* add/subtract (1 after a subtract)      */
#define PAC_FLAG_PV 0x04   /* parity (logic) / overflow (arithmetic) */
#define PAC_FLAG_X  0x08   /* undocumented: copy of result bit 3     */
#define PAC_FLAG_H  0x10   /* half carry (carry out of bit 3)        */
#define PAC_FLAG_Y  0x20   /* undocumented: copy of result bit 5     */
#define PAC_FLAG_Z  0x40   /* zero                                   */
#define PAC_FLAG_S  0x80   /* sign (copy of result bit 7)            */

void pac_cpu_reset(void);

/* --- 8-bit ALU (operate on pac_cpu.f; A is passed/returned by the caller) ---
 * The *8 add/sub helpers take the current accumulator value `a` and operand
 * `v`, return the 8-bit result, and set every flag the real opcode would. */
uint8_t pac_add8(uint8_t a, uint8_t v);
uint8_t pac_adc8(uint8_t a, uint8_t v);
uint8_t pac_sub8(uint8_t a, uint8_t v);
uint8_t pac_sbc8(uint8_t a, uint8_t v);
uint8_t pac_and8(uint8_t a, uint8_t v);
uint8_t pac_or8 (uint8_t a, uint8_t v);
uint8_t pac_xor8(uint8_t a, uint8_t v);
void    pac_cp8 (uint8_t a, uint8_t v);   /* compare: flags only, no result   */
uint8_t pac_inc8(uint8_t v);              /* INC r: leaves C untouched        */
uint8_t pac_dec8(uint8_t v);              /* DEC r: leaves C untouched        */

/* --- 16-bit ALU --- */
uint16_t pac_add16(uint16_t a, uint16_t v);  /* ADD HL,rr  (H,N,C,X,Y)        */
uint16_t pac_adc16(uint16_t a, uint16_t v);  /* ADC HL,rr  (full flags)       */
uint16_t pac_sbc16(uint16_t a, uint16_t v);  /* SBC HL,rr  (full flags)       */

/* --- rotates / shifts (CB-prefixed forms: full S,Z,P,H=0,N=0,C,X,Y) --- */
uint8_t pac_rlc(uint8_t v);
uint8_t pac_rrc(uint8_t v);
uint8_t pac_rl (uint8_t v);
uint8_t pac_rr (uint8_t v);
uint8_t pac_sla(uint8_t v);
uint8_t pac_sra(uint8_t v);
uint8_t pac_sll(uint8_t v);   /* undocumented: shift left, bit0 := 1          */
uint8_t pac_srl(uint8_t v);

/* --- accumulator rotate variants (RLCA/RRCA/RLA/RRA): these clear H and N,
 * leave S/Z/P-V untouched, and set X/Y from the result. Distinct from the CB
 * forms above, which set S/Z/P. --- */
uint8_t pac_rlca(uint8_t a);
uint8_t pac_rrca(uint8_t a);
uint8_t pac_rla (uint8_t a);
uint8_t pac_rra (uint8_t a);

/* --- misc --- */
uint8_t pac_daa(uint8_t a);               /* decimal adjust accumulator       */
void    pac_bit(uint8_t bit, uint8_t v);  /* BIT b,r: tests, sets Z/H/N/S/P    */

#endif /* PACRECOMP_CPU_H */
