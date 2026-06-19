/* romset.h - load a Namco Pac-Man ("puckman") ROM set from a directory.
 *
 * A Pac-Man board is its ROMs: eight 2K program chips ($0000-$3FFF), two pairs
 * of 2K graphics chips (8x8 tiles and 16x16 sprites), and two small colour
 * PROMs (the 16-colour palette and the 64x4 colour-lookup table). This loader
 * reads the MAME "puckman" file names out of a directory. No ROM data ships
 * with the project - point it at a set you legally own. */
#ifndef PACRECOMP_ROMSET_H
#define PACRECOMP_ROMSET_H

#include <stdint.h>

typedef struct {
    uint8_t program[0x4000];   /* 16K Z80 program          */
    uint8_t tiles[0x1000];     /* 4K 8x8 tile graphics     */
    uint8_t sprites[0x1000];   /* 4K 16x16 sprite graphics */
    uint8_t pal_prom[0x20];    /* 32B palette PROM (7f)    */
    uint8_t clut_prom[0x100];  /* 256B colour-lookup (4a)  */
} pac_romset_t;

/* Load everything from `dir`. Returns 0 on success; on failure prints which
 * file is missing/wrong-sized to stderr and returns non-zero. */
int pac_romset_load(const char *dir, pac_romset_t *out);

/* Load just the 16K program (enough for analyze/emit). Returns 0 on success. */
int pac_romset_load_program(const char *dir, uint8_t program[0x4000]);

#endif /* PACRECOMP_ROMSET_H */
