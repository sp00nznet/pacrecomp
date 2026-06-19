/* mem.h - the Namco Pac-Man arcade memory map for recompiled Z80 code.
 *
 * Unlike a home computer, an arcade board has no OS and no snapshot: the Z80
 * boots from the reset vector ($0000) and the program ROM *is* the program. The
 * Pac-Man board decodes a small, fixed address map:
 *
 *   $0000-$3FFF  16K program ROM      (read/execute only)
 *   $4000-$43FF  video RAM            (tile codes, one byte per 8x8 cell)
 *   $4400-$47FF  colour RAM           (attribute / colour code per cell)
 *   $4800-$4FEF  work RAM             (includes the Z80 stack)
 *   $4FF0-$4FFF  sprite RAM           (8 sprites: tile code + colour)
 *   $5000-$5FFF  memory-mapped I/O    (inputs, latches, sprite coords, sound)
 *
 * Reads below $4000 hit ROM; $4000-$4FFF is plain RAM that the video hardware
 * scans directly (exactly like the Apple II hi-res scan or the Spectrum ULA);
 * $5000-$5FFF is dispatched to io.c. There is no paging. */
#ifndef PACRECOMP_MEM_H
#define PACRECOMP_MEM_H

#include <stdint.h>

#define PAC_MEM_SIZE   0x10000   /* full 64K backing store                  */
#define PAC_ROM_SIZE   0x4000    /* 16K program ROM at $0000-$3FFF          */
#define PAC_RAM_START  0x4000    /* first writable address                  */
#define PAC_IO_START   0x5000    /* memory-mapped I/O region                */
#define PAC_IO_END     0x6000

/* Flat backing store: ROM at $0000-$3FFF, RAM at $4000-$4FFF. The video
 * readout reads the $4000-$4FFF window straight out of this array. */
extern uint8_t pac_mem[PAC_MEM_SIZE];

void pac_mem_init(void);                  /* zero RAM (ROM is loaded separately) */
void pac_mem_load_rom(const uint8_t *rom16k);  /* copy 16K program into $0000   */

uint8_t  pac_mem_read (uint16_t addr);
void     pac_mem_write(uint16_t addr, uint8_t val);

/* Little-endian 16-bit helpers (the Z80 stores words low byte first). */
uint16_t pac_mem_read16 (uint16_t addr);
void     pac_mem_write16(uint16_t addr, uint16_t val);

#endif /* PACRECOMP_MEM_H */
