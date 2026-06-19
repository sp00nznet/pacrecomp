/* mem.c - Namco Pac-Man memory map. See mem.h.
 *
 * The $0000-$4FFF range is a flat array: ROM is write-protected, $4000-$4FFF is
 * plain RAM (video / colour / work / sprite). The $5000-$5FFF window is the
 * board's memory-mapped I/O and is dispatched to io.c, which holds the input
 * latches, the interrupt-enable / flip-screen flags, the sprite coordinates and
 * the sound registers. Anything at or above $6000 is undecoded on the real
 * board; reads return open-bus 0xFF and writes are dropped. */
#include "pacrecomp/mem.h"
#include "pacrecomp/io.h"

#include <string.h>

uint8_t pac_mem[PAC_MEM_SIZE];

void pac_mem_init(void) {
    /* Clear RAM + I/O shadow but leave ROM (loaded by pac_mem_load_rom). */
    memset(pac_mem + PAC_RAM_START, 0, PAC_MEM_SIZE - PAC_RAM_START);
}

void pac_mem_load_rom(const uint8_t *rom16k) {
    memcpy(pac_mem, rom16k, PAC_ROM_SIZE);
}

uint8_t pac_mem_read(uint16_t addr) {
    if (addr < PAC_RAM_START) return pac_mem[addr];          /* ROM            */
    if (addr < PAC_IO_START)  return pac_mem[addr];          /* RAM $4000-$4FFF */
    if (addr < PAC_IO_END)    return pac_io_read(addr);      /* MMIO $5000-$5FFF */
    return 0xFF;                                             /* undecoded       */
}

void pac_mem_write(uint16_t addr, uint8_t val) {
    if (addr < PAC_RAM_START) return;                        /* ROM: read-only  */
    if (addr < PAC_IO_START)  { pac_mem[addr] = val; return; } /* RAM           */
    if (addr < PAC_IO_END)    { pac_io_write(addr, val); return; } /* MMIO       */
    /* undecoded: drop */
}

uint16_t pac_mem_read16(uint16_t addr) {
    return (uint16_t)(pac_mem_read(addr) |
                      (pac_mem_read((uint16_t)(addr + 1)) << 8));
}

void pac_mem_write16(uint16_t addr, uint16_t val) {
    pac_mem_write(addr, (uint8_t)(val & 0xFF));
    pac_mem_write((uint16_t)(addr + 1), (uint8_t)(val >> 8));
}
