/* recomp_rt.h - dispatch runtime + Z80 stack helpers for recompiled code.
 *
 * Static CALL/JP targets are emitted as direct C calls, but the Z80's control
 * flow (RET, computed JP, RST, interrupt vectors) only knows its destination at
 * run time. Each recompiled block registers its entry address here; a transfer
 * to a runtime address sets pac_cpu.pc and returns to the host driver, which
 * looks up and dispatches the next block. The driver loop (pac_run) is
 * iterative - C never recurses across recompiled blocks, so deep Z80 call
 * chains can't blow the host stack.
 *
 * The Z80 stack itself lives in guest memory: pac_push16/pac_pop16 move SP and
 * read/write through pac_mem so recompiled PUSH/POP/CALL/RET/RST keep SP exactly
 * consistent with real execution (code that reads SP, or RETs to a pushed
 * address, then works). */
#ifndef PACRECOMP_RECOMP_RT_H
#define PACRECOMP_RECOMP_RT_H

#include <stdint.h>
#include "cpu.h"
#include "mem.h"

typedef void (*pac_func_t)(void);

/* --- addr -> recompiled-function table --- */
void      pac_register_func(uint16_t addr, pac_func_t fn);
pac_func_t pac_lookup_func(uint16_t addr);
void      pac_dispatch_reset(void);

/* Fallback for an address with no registered function (a discovery gap): a host
 * can install an interpreter to bridge recompiled and interpreted execution. */
extern void (*pac_dispatch_fallback)(uint16_t addr);

/* --- Z80 stack helpers (SP in guest RAM, little-endian, pre-decrement) --- */
void     pac_push16(uint16_t val);
uint16_t pac_pop16(void);

/* --- cooperative time --- */
extern uint64_t pac_cycles;
extern void (*pac_frame_hook)(void);   /* called once per dispatch step */

/* --- execution driver ---
 * Run recompiled code starting at `entry`: dispatch the function registered at
 * pac_cpu.pc, then dispatch whatever pc the block left behind, and so on until
 * pc has no registered function (control left the image) or the CPU halts. */
void pac_run(uint16_t entry);

#endif /* PACRECOMP_RECOMP_RT_H */
