/* io.c - Pac-Man memory-mapped I/O + Z80 ports. See io.h.
 *
 * The board only partially decodes the $5000 page, so we key off the low byte:
 *   read region (b>>6):  0 -> IN0, 1 -> IN1, 2 -> DSW1, 3 -> open bus
 *   write region 0 ($5000-$503F): a bank of one-bit latches, sub-addr (b&7):
 *       0 IRQ-enable  1 sound-enable  2 aux  3 flip-screen
 *       4/5 start lamps  6 coin lockout  7 coin counter
 *   write region 1 ($5040-$507F): sound registers, except $5060-$506F which are
 *       the 8 sprite (x,y) coordinate pairs.
 *   write $50C0 watchdog: ignored (we don't model the watchdog reset).
 *
 * Inputs are active-low: the host clears a bit to press it; the default 0xFF
 * means "nothing pressed", which is exactly what attract mode wants. */
#include "pacrecomp/io.h"

uint8_t pac_irq_enable;
uint8_t pac_sound_enable;
uint8_t pac_flip_screen;
uint8_t pac_int_vector;
uint8_t pac_sprite_coord[16];

uint8_t pac_in0 = 0xFF;
uint8_t pac_in1 = 0xFF;
uint8_t pac_dsw1 = 0xC9;   /* 1 coin/credit, 3 lives, bonus @10000, normal */

void pac_io_init(void) {
    pac_irq_enable = pac_sound_enable = pac_flip_screen = 0;
    pac_int_vector = 0;
    for (int i = 0; i < 16; i++) pac_sprite_coord[i] = 0;
}

uint8_t pac_io_read(uint16_t addr) {
    switch ((addr >> 6) & 3) {
        case 0:  return pac_in0;     /* $5000-$503F */
        case 1:  return pac_in1;     /* $5040-$507F */
        case 2:  return pac_dsw1;    /* $5080-$50BF */
        default: return 0xFF;        /* $50C0-$50FF */
    }
}

void pac_io_write(uint16_t addr, uint8_t val) {
    uint8_t b = (uint8_t)(addr & 0xFF);
    if (b < 0x40) {                         /* $5000-$503F: latch bank */
        switch (b & 7) {
            case 0: pac_irq_enable   = (uint8_t)(val & 1); break;
            case 1: pac_sound_enable = (uint8_t)(val & 1); break;
            case 3: pac_flip_screen  = (uint8_t)(val & 1); break;
            default: break;                 /* lamps / coin counters: ignore */
        }
        return;
    }
    if (b >= 0x60 && b <= 0x6F) {           /* $5060-$506F: sprite coords */
        pac_sprite_coord[b - 0x60] = val;
        return;
    }
    /* $5040-$505F sound, $5070-$50BF, $50C0 watchdog: ignored for now. */
}

uint8_t pac_port_in(uint16_t port) {
    (void)port;
    return 0xFF;
}

void pac_port_out(uint16_t port, uint8_t val) {
    if ((port & 0xFF) == 0x00)              /* OUT ($00),A: IM 2 vector latch */
        pac_int_vector = val;
}
