/* romset.c - read a Pac-Man "puckman" ROM set off disk. See romset.h. */
#include "pacrecomp/romset.h"

#include <stdio.h>
#include <string.h>

/* One chip: where it lands in its region, and the file name(s) to try. */
typedef struct { int off; int size; const char *names[3]; } chip_t;

/* Read `size` bytes of the first existing candidate file into buf+off. */
static int load_chip(const char *dir, const chip_t *c, uint8_t *buf)
{
    char path[1024];
    for (int i = 0; i < 3 && c->names[i]; i++) {
        snprintf(path, sizeof path, "%s/%s", dir, c->names[i]);
        FILE *f = fopen(path, "rb");
        if (!f) continue;
        size_t n = fread(buf + c->off, 1, (size_t)c->size, f);
        fclose(f);
        if (n == (size_t)c->size) return 0;
        fprintf(stderr, "romset: %s wrong size (%zu, want %d)\n", path, n, c->size);
        return -2;
    }
    fprintf(stderr, "romset: missing %s in %s\n", c->names[0], dir);
    return -1;
}

static int load_region(const char *dir, const chip_t *chips, int n, uint8_t *buf)
{
    for (int i = 0; i < n; i++)
        if (load_chip(dir, &chips[i], buf) != 0) return -1;
    return 0;
}

/* The eight 2K program chips, in address order. */
static const chip_t PROGRAM[8] = {
    { 0x0000, 0x800, { "pm1_prg1.6e", "pacman.6e", 0 } },
    { 0x0800, 0x800, { "pm1_prg2.6k", 0, 0 } },
    { 0x1000, 0x800, { "pm1_prg3.6f", "pacman.6f", 0 } },
    { 0x1800, 0x800, { "pm1_prg4.6m", 0, 0 } },
    { 0x2000, 0x800, { "pm1_prg5.6h", "pacman.6h", 0 } },
    { 0x2800, 0x800, { "pm1_prg6.6n", 0, 0 } },
    { 0x3000, 0x800, { "pm1_prg7.6j", "pacman.6j", 0 } },
    { 0x3800, 0x800, { "pm1_prg8.6p", 0, 0 } },
};
static const chip_t TILES[2] = {
    { 0x0000, 0x800, { "pm1_chg1.5e", "pacman.5e", 0 } },
    { 0x0800, 0x800, { "pm1_chg2.5h", 0, 0 } },
};
static const chip_t SPRITES[2] = {
    { 0x0000, 0x800, { "pm1_chg3.5f", "pacman.5f", 0 } },
    { 0x0800, 0x800, { "pm1_chg4.5j", 0, 0 } },
};
static const chip_t PAL[1]  = { { 0x00, 0x20, { "pm1-1.7f", "82s123.7f", 0 } } };
static const chip_t CLUT[1] = { { 0x00, 0x100, { "pm1-4.4a", "82s126.4a", 0 } } };

int pac_romset_load_program(const char *dir, uint8_t program[0x4000])
{
    return load_region(dir, PROGRAM, 8, program);
}

int pac_romset_load(const char *dir, pac_romset_t *out)
{
    memset(out, 0, sizeof *out);
    if (load_region(dir, PROGRAM, 8, out->program))   return -1;
    if (load_region(dir, TILES,   2, out->tiles))     return -1;
    if (load_region(dir, SPRITES, 2, out->sprites))   return -1;
    if (load_region(dir, PAL,     1, out->pal_prom))  return -1;
    if (load_region(dir, CLUT,    1, out->clut_prom)) return -1;
    return 0;
}
