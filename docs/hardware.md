# Namco Pac-Man board — the bits the recompiler cares about

A terse field guide to the hardware `pacrecomp` models. Everything here is
public, exhaustively-documented arcade history.

## CPU & boot

- **Zilog Z80** @ 3.072 MHz. No second CPU on the main board (sound is a custom
  Namco wavetable chip, the WSG, driven by memory-mapped registers).
- **Reset** jumps to `$0000`. Pac-Man's reset is `DI; LD A,$3F; LD I,A; JP $230B`
  — so the IM 2 vector high byte is `I = $3F`.
- **Interrupt** is **IM 2**, fired by vblank at ~60 Hz. The low byte of the
  vector is whatever the program last wrote with `OUT ($00),A`; the CPU then
  reads the ISR pointer from `(I<<8) | vector`. Pac-Man alternates the latched
  byte (`$FA`, `$FC`, …) between frames to select different ISR entry points —
  the host forms the address dynamically, so this just works.

## Memory map

```
$0000-$3FFF  16K program ROM (read/execute only)
$4000-$43FF  video RAM   - 8x8 tile codes, one byte per cell
$4400-$47FF  colour RAM  - colour code per cell
$4800-$4FEF  work RAM    - includes the Z80 stack
$4FF0-$4FFF  sprite RAM  - 8 sprites x (tile/flip byte, colour byte)
$5000-$5FFF  memory-mapped I/O (the "$5000 page")
```

### The $5000 page

```
read   $5000 IN0   (P1 joystick + coins + service, active-low)
       $5040 IN1   (P2 joystick + start + cabinet, active-low)
       $5080 DSW1  (dip switches: coinage / lives / bonus / difficulty / names)
write  $5000 bit0  interrupt-enable     $5003 bit0  flip screen
       $5001 bit0  sound-enable         $5004/5 start lamps  $5006/7 coin
       $5040-$505F sound registers (WSG)
       $5060-$506F sprite (x,y) coordinate pairs
       $50C0       watchdog reset
```

Inputs are active-low: a `0` bit means pressed, so `0xFF` is "nothing pressed"
— exactly what attract mode wants.

## Video

The picture is RAM the hardware scans; there is no framebuffer the program
draws into pixel by pixel.

- **Screen**: portrait **224×288** (28 tiles wide, 36 tall). The board renders a
  landscape frame and the monitor is rotated 90°; the runtime renders upright
  and rotates, so tiles and layout rotate together.
- **Tile scramble**: video/colour RAM is *not* a simple row-major grid. The
  middle 28×32 playfield is column-major; the two-row score strip (top) and
  two-row fruit/credit strip (bottom) wrap around. The exact mapping lives in
  `cell_to_offs()` in `src/video.c`.
- **Tile pixels**: each 8×8 tile is 2 bits/pixel, 16 bytes, in Namco's
  planar/interleaved byte order (columns 0–3 come from the second 8 bytes,
  planes are 4 bits apart within a byte).
- **Sprites**: 8 hardware sprites, 16×16, 2bpp, four-quadrant byte order; tile/
  flip/colour from `$4FF0`, (x,y) from `$5060`. Drawn over the tiles; sprite
  pen 0 is transparent.
- **Colour**: a colour code + a 2-bit pixel index a 256-byte colour-lookup PROM
  (`4a`); its output indexes the 16-colour hardware palette decoded from the
  32-byte palette PROM (`7f`) via a resistor DAC (R/G 3 bits, B 2 bits).
