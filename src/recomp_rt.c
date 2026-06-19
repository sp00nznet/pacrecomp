/* recomp_rt.c - dispatch table, Z80 stack, and the iterative run loop. See
 * recomp_rt.h. The arithmetic/flag helpers live in cpu.c; this file holds the
 * stateful runtime that ties recompiled blocks together. */
#include "pacrecomp/recomp_rt.h"

/* --- function dispatch table (addr -> recompiled fn) --- */
static pac_func_t g_dispatch[0x10000];

void (*pac_dispatch_fallback)(uint16_t) = 0;

void pac_dispatch_reset(void) {
    for (unsigned i = 0; i < 0x10000; i++) g_dispatch[i] = 0;
}
void pac_register_func(uint16_t addr, pac_func_t fn) { g_dispatch[addr] = fn; }
pac_func_t pac_lookup_func(uint16_t addr)            { return g_dispatch[addr]; }

/* --- Z80 stack: SP pre-decrements on push, post-increments on pop, storing
 * the word little-endian (low byte at the lower address) --- */
void pac_push16(uint16_t val) {
    pac_cpu.sp.w = (uint16_t)(pac_cpu.sp.w - 1);
    pac_mem_write(pac_cpu.sp.w, (uint8_t)(val >> 8));    /* high byte first   */
    pac_cpu.sp.w = (uint16_t)(pac_cpu.sp.w - 1);
    pac_mem_write(pac_cpu.sp.w, (uint8_t)(val & 0xFF));  /* low byte, lower addr */
}

uint16_t pac_pop16(void) {
    uint8_t lo = pac_mem_read(pac_cpu.sp.w);
    pac_cpu.sp.w = (uint16_t)(pac_cpu.sp.w + 1);
    uint8_t hi = pac_mem_read(pac_cpu.sp.w);
    pac_cpu.sp.w = (uint16_t)(pac_cpu.sp.w + 1);
    return (uint16_t)(lo | (hi << 8));
}

/* --- cooperative time --- */
uint64_t pac_cycles = 0;
void (*pac_frame_hook)(void) = 0;

/* --- iterative driver ---
 * Dispatch the block at pc; each block runs to a control-transfer boundary,
 * updates pac_cpu.pc, and returns here. We then dispatch the new pc. The loop
 * ends when no function is registered for pc (control left the recompiled
 * image, unless a fallback interpreter is installed) or the CPU is halted. */
void pac_run(uint16_t entry) {
    pac_cpu.pc.w = entry;
    for (;;) {
        if (pac_cpu.halted) break;

        pac_func_t fn = g_dispatch[pac_cpu.pc.w];
        if (fn) {
            uint16_t prev = pac_cpu.pc.w;
            fn();
            pac_cycles++;
            if (pac_frame_hook) pac_frame_hook();
            /* A block that neither halted nor moved pc would spin forever;
             * treat an unchanged pc as control leaving the image. */
            if (pac_cpu.pc.w == prev) break;
        } else if (pac_dispatch_fallback) {
            pac_dispatch_fallback(pac_cpu.pc.w);
            pac_cycles++;
            if (pac_frame_hook) pac_frame_hook();
        } else {
            break;   /* no function and no interpreter: control left the image */
        }
    }
}
