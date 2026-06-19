/* io.h - Namco Pac-Man memory-mapped I/O + Z80 port I/O.
 *
 * Everything the program does to the outside world lands here:
 *   reads   $5000 IN0   $5040 IN1   $5080 DSW1     (all active-low)
 *   writes  $5000 interrupt-enable   $5003 flip-screen   $5040-$505F sound
 *           $5060-$506F sprite (x,y) coords          $50C0 watchdog
 * Plus one Z80 OUT instruction: OUT ($00),A latches the IM 2 interrupt vector
 * byte the board places on the data bus at interrupt-acknowledge time. */
#ifndef PACRECOMP_IO_H
#define PACRECOMP_IO_H

#include <stdint.h>

/* --- memory-mapped I/O, called from mem.c for $5000-$5FFF --- */
uint8_t pac_io_read (uint16_t addr);
void    pac_io_write(uint16_t addr, uint8_t val);

/* --- Z80 IN/OUT port instructions (emitted as pac_port_in/out) --- */
uint8_t pac_port_in (uint16_t port);
void    pac_port_out(uint16_t port, uint8_t val);

void pac_io_init(void);

/* --- board state the host + video read --- */
extern uint8_t pac_irq_enable;       /* $5000 bit0: vblank IRQ armed         */
extern uint8_t pac_sound_enable;     /* $5001 bit0                           */
extern uint8_t pac_flip_screen;      /* $5003 bit0: cocktail flip            */
extern uint8_t pac_int_vector;       /* latched by OUT ($00),A               */
extern uint8_t pac_sprite_coord[16]; /* $5060-$506F: 8 sprites x (x,y)       */

/* --- inputs (active-low; a 0 bit = pressed). Host pokes these. --- */
extern uint8_t pac_in0;              /* P1 stick + coins + service           */
extern uint8_t pac_in1;              /* P2 stick + start + cabinet           */
extern uint8_t pac_dsw1;             /* dip switches                         */

#endif /* PACRECOMP_IO_H */
