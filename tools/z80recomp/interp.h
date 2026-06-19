/* interp.h - single-step Z80 interpreter for the pacrecomp runtime.
 *
 * Two roles:
 *   1. pac_dispatch_fallback: when pac_run reaches a pc with no recompiled block,
 *      this interprets the instruction there so execution can continue.
 *   2. verification oracle: the recompiled output is diffed against the state
 *      this interpreter produces, instruction by instruction.
 *
 * Semantics are byte-for-byte identical to the emitter's contract: every ALU /
 * flag effect is routed through the pac_* helpers in cpu.c, memory through
 * pac_mem_*, ports through pac_port_*, and the stack through pac_push16/pac_pop16.
 * Decoding uses z80_decode over live memory (read through pac_mem_read), so the
 * interpreter sees self-modified code exactly as the CPU would.
 */
#ifndef Z80_INTERP_H
#define Z80_INTERP_H

#include <stdint.h>

/* Execute exactly one Z80 instruction located at pac_cpu.pc.w (== addr),
 * reading opcode bytes via pac_mem_read, performing its effect on
 * pac_cpu / memory / ports, and advancing pac_cpu.pc.w (to the next
 * instruction, or a branch/call/ret target). Returns the instruction length
 * in bytes. */
int z80_interp_step(uint16_t addr);

/* Convenience: install z80_interp_step as pac_dispatch_fallback. */
void z80_interp_install(void);

#endif /* Z80_INTERP_H */
