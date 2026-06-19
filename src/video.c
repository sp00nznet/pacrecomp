/* video.c - Pac-Man tile + sprite + colour-PROM readout. See video.h. */
#include "pacrecomp/video.h"
#include "pacrecomp/mem.h"
#include "pacrecomp/io.h"

#include <string.h>

uint32_t pac_palette[16];

static const uint8_t *g_tile;     /* 4K char ROM   */
static const uint8_t *g_sprite;   /* 4K sprite ROM */
static const uint8_t *g_clut;     /* 256B colour-lookup PROM */

/* Decode the 16-colour hardware palette from the 32-byte palette PROM. Each
 * byte drives a resistor DAC: R/G are 3 bits (1k/470/220 ohm), B is 2 bits
 * (470/220 ohm). */
static void decode_palette(const uint8_t *pal_prom)
{
    for (int i = 0; i < 16; i++) {
        uint8_t b = pal_prom[i];
        int r = 0x21*((b>>0)&1) + 0x47*((b>>1)&1) + 0x97*((b>>2)&1);
        int g = 0x21*((b>>3)&1) + 0x47*((b>>4)&1) + 0x97*((b>>5)&1);
        int bl= 0x51*((b>>6)&1) + 0xAE*((b>>7)&1);
        pac_palette[i] = (uint32_t)((r<<16) | (g<<8) | bl);
    }
}

void pac_video_init(const uint8_t *tile_rom, const uint8_t *sprite_rom,
                    const uint8_t *pal_prom, const uint8_t *clut_prom)
{
    g_tile = tile_rom; g_sprite = sprite_rom; g_clut = clut_prom;
    decode_palette(pal_prom);
}

/* 2bpp pixel of an 8x8 tile, Namco planar/interleaved byte order:
 *   xoffset = {64,65,66,67, 0,1,2,3}, yoffset = 8*y, planeoffset = {0,4}. */
static int tile_pixel(int code, int tx, int ty)
{
    const uint8_t *p = g_tile + code * 16;
    int xo = (tx < 4) ? (64 + tx) : (tx - 4);
    int b0 = xo + 8*ty;          /* plane 0 bit */
    int b1 = xo + 8*ty + 4;      /* plane 1 bit */
    int p0 = (p[b0 >> 3] >> (7 - (b0 & 7))) & 1;
    int p1 = (p[b1 >> 3] >> (7 - (b1 & 7))) & 1;
    return p0 | (p1 << 1);
}

/* 2bpp pixel of a 16x16 sprite (four-quadrant Namco layout, 64 bytes/sprite). */
static int sprite_pixel(int code, int sx, int sy)
{
    static const int xoff[16] = { 64,65,66,67, 128,129,130,131,
                                  192,193,194,195, 0,1,2,3 };
    static const int yoff[16] = { 0,8,16,24,32,40,48,56,
                                  256,264,272,280,288,296,304,312 };
    const uint8_t *p = g_sprite + code * 64;
    int b0 = xoff[sx] + yoff[sy];
    int b1 = b0 + 4;
    int p0 = (p[b0 >> 3] >> (7 - (b0 & 7))) & 1;
    int p1 = (p[b1 >> 3] >> (7 - (b1 & 7))) & 1;
    return p0 | (p1 << 1);
}

/* Map a tile-grid cell (raw col 0..35, row 0..27) to a video-RAM offset. This is
 * Pac-Man's famous screen scramble: the middle 28x32 playfield is column-major,
 * while the 2-row score (top) and 2-row credit (bottom) strips wrap around. */
static unsigned cell_to_offs(unsigned col, unsigned row)
{
    unsigned rr = row + 2;
    unsigned cc = col - 2;       /* deliberately wraps for col < 2 */
    unsigned offs;
    if (cc & 0x20) offs = rr + ((cc & 0x1f) << 5);
    else           offs = cc + (rr << 5);
    return offs & 0x3FF;
}

void pac_video_readout(uint8_t out[PAC_SCREEN_H][PAC_SCREEN_W])
{
    /* Upright landscape frame: 288 wide (36 cols) x 224 tall (28 rows). */
    static uint8_t raw[PAC_SCREEN_W][PAC_SCREEN_H];   /* raw[224][288] */
    memset(raw, 0, sizeof raw);

    /* --- tile layer --- */
    for (unsigned col = 0; col < 36; col++) {
        for (unsigned row = 0; row < 28; row++) {
            unsigned offs = cell_to_offs(col, row);
            int code  = pac_mem[0x4000 + offs];
            int color = pac_mem[0x4400 + offs] & 0x3F;
            for (int ty = 0; ty < 8; ty++) {
                for (int tx = 0; tx < 8; tx++) {
                    int pix = tile_pixel(code, tx, ty);
                    int idx = g_clut[(color << 2) | pix] & 0x0F;
                    raw[row*8 + ty][col*8 + tx] = (uint8_t)idx;
                }
            }
        }
    }

    /* --- sprite layer (8 sprites, drawn 7..0 so sprite 0 wins) --- */
    for (int s = 7; s >= 0; s--) {
        int attr  = pac_mem[0x4FF0 + s*2];
        int color = pac_mem[0x4FF1 + s*2] & 0x3F;
        int code  = attr >> 2;
        int flipx = attr & 1;
        int flipy = attr & 2;
        int rx = 272 - pac_sprite_coord[s*2 + 1];   /* along 288 axis */
        int ry = pac_sprite_coord[s*2]     - 31;    /* along 224 axis */
        for (int sy = 0; sy < 16; sy++) {
            for (int sx = 0; sx < 16; sx++) {
                int px = flipx ? 15 - sx : sx;
                int py = flipy ? 15 - sy : sy;
                int pix = sprite_pixel(code, px, py);
                if (!pix) continue;                 /* transparent pen */
                int X = rx + sx, Y = ry + sy;
                if (X < 0 || X >= PAC_SCREEN_H || Y < 0 || Y >= PAC_SCREEN_W) continue;
                int idx = g_clut[(color << 2) | pix] & 0x0F;
                raw[Y][X] = (uint8_t)idx;
            }
        }
    }

    /* --- rotate the landscape frame 90 degrees CW into the portrait screen ---
     * raw is 224 tall x 288 wide; out is 288 tall x 224 wide. */
    for (int Y = 0; Y < PAC_SCREEN_W; Y++)            /* raw row, 0..223 */
        for (int X = 0; X < PAC_SCREEN_H; X++)        /* raw col, 0..287 */
            out[X][PAC_SCREEN_W - 1 - Y] = raw[Y][X];
}
