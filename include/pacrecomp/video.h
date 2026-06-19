/* video.h - the Namco Pac-Man video hardware as a RAM readout.
 *
 * Like the Apple II hi-res scan and the Spectrum ULA, Pac-Man's picture is not a
 * frame the program "draws" - it's a region of RAM the hardware continuously
 * scans. The readout below reconstructs one frame from that RAM plus the
 * graphics ROMs and colour PROMs, with no per-pixel program involvement:
 *
 *   - the 28x36 tile grid is a scrambled map of video RAM ($4000) for tile codes
 *     and colour RAM ($4400) for the per-cell colour code;
 *   - each 8x8 tile is 2 bits/pixel, fetched from the tile ROM in Namco's
 *     planar/interleaved byte order;
 *   - the colour code + pixel value index a colour-lookup PROM, whose output
 *     indexes the 16-colour hardware palette decoded from the palette PROM;
 *   - 8 hardware sprites (16x16, 2bpp) are composited on top.
 *
 * The native screen is portrait 224x288. We render an upright landscape frame
 * and rotate it 90 degrees, so the tiles and the layout rotate together. */
#ifndef PACRECOMP_VIDEO_H
#define PACRECOMP_VIDEO_H

#include <stdint.h>

#define PAC_SCREEN_W 224
#define PAC_SCREEN_H 288

/* Bind the graphics ROMs + colour PROMs and decode the palette. Sizes:
 *   tile_rom 4096 (256 tiles), sprite_rom 4096 (64 sprites),
 *   pal_prom 32 (16 colours used), clut_prom 256 (64 colour codes x 4 pixels). */
void pac_video_init(const uint8_t *tile_rom, const uint8_t *sprite_rom,
                    const uint8_t *pal_prom, const uint8_t *clut_prom);

/* Scan one frame: fill `out` with palette indices (0..15). */
void pac_video_readout(uint8_t out[PAC_SCREEN_H][PAC_SCREEN_W]);

/* The 16-colour hardware palette, 0x00RRGGBB, decoded from the palette PROM. */
extern uint32_t pac_palette[16];

#endif /* PACRECOMP_VIDEO_H */
