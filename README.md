# pacrecomp

**A static-recompilation toolkit for the Namco Pac-Man arcade board — turning
its Z80 ROM into native C.**

An arcade board from 1980 is, in some ways, the *cleanest* recompilation target
there is. There's no operating system and no snapshot to capture: the Z80 powers
on, jumps to the reset vector, and the program ROM **is** the entire program.
And the picture isn't a chip you reverse-engineer — like the Apple II hi-res
scan and the ZX Spectrum ULA, Pac-Man's display is a *region of RAM the hardware
scans*. If you've recompiled a TI-83 (Z80) and a Spectrum (a CPU writing a
RAM-scanned screen), the Pac-Man board is where those ideas meet the arcade.

`pacrecomp` is the reusable toolkit that recompiles a Pac-Man board. The games
brought up on it live in separate repos that consume this one as a submodule.

- [`pacman-arcade-recomp`](https://github.com/sp00nznet/pacman-arcade-recomp) —
  *Pac-Man* (Namco / Midway, 1980). The flagship: the most famous arcade game
  ever made, recompiled to native C, **rendering its maze in full colour**.

> **No ROM data here.** Pac-Man ROMs and the colour PROMs are `.gitignore`d.
> This repo is the recompiler, the runtime and docs — bring your own ROM set
> that you legally own.

## Why the Pac-Man board is a great target

- **One famously documented CPU.** A Zilog Z80 at 3.072 MHz — and this toolkit's
  decoder, the flag-correct ALU, the analyzer, the C emitter and the
  verification interpreter are **shared, battle-tested code** (the same Z80
  front-end that recompiled TI-83 and ZX Spectrum games). The arcade branch just
  swaps the hardware around it.
- **The ROM is the program.** No OS, no loader, no snapshot — the Z80 boots from
  the reset vector `$0000`. The recompiler discovers code by recursive descent
  from there (plus the IM 2 interrupt handler).
- **No graphics chip.** The screen is RAM the hardware scans: `$4000` holds a
  28×36 grid of 8×8 tile codes (in Pac-Man's famous scrambled layout), `$4400`
  the per-cell colour code; 8 hardware sprites sit on top. The colour comes from
  two small PROMs (a 16-colour palette and a 64×4 colour-lookup table). The
  runtime models all of it as a **readout that reads RAM**.
- **Memory-mapped everything.** Inputs, the interrupt-enable latch, flip-screen,
  the sprite coordinates and the sound registers are all just addresses in the
  `$5000` page — a small, fully-documented map.

## How it works

```
  ROM set ──► z80recomp ──► 16K Z80 program image ($0000-$3FFF)   assemble the
            (puckman dir)                                          8 program chips
                  │
                  ▼
          ┌────────────────────┐  decode Z80, discover blocks by recursive
          │  z80recomp         │  descent from the reset vector $0000 (+ the
          │  decode·analyze·   │  IM 2 handler), follow CALL/JP/JR/DJNZ/RST,
          │  emit              │  emit one C function per block: pac_func_<addr>
          └────────────────────┘
                  │  generated/recomp_funcs.c
                  ▼
          ┌────────────────────┐  the runtime the generated C links against:
          │  pacrecomp (lib)   │  Z80 state + flag ALU · the board memory map +
          │  src/, include/    │  memory-mapped I/O · the tile/sprite/colour-PROM
          └────────────────────┘  video readout
                  │
                  ▼   (+ a per-game host: load ROMs, run, present)
          native executable — the recompiled board runs
```

## Status — it renders, mostly recompiled

The Z80 front-end (decoder, analyzer, C emitter, interpreter oracle,
self-modifying-code handling) is the same mature code that brought up TI-83 and
Spectrum games; this repo wires it to Pac-Man hardware.

- ✅ **ROM-set loader** — assembles the 8 program chips, the tile/sprite ROMs
  and the colour PROMs from a MAME `puckman` directory.
- ✅ **Z80 decoder / analyzer / emitter / interpreter** — shared, reused.
- ✅ **Board runtime** — the `$0000-$5FFF` memory map, the `$5000`-page I/O
  (inputs, interrupt-enable, flip-screen, sprite coords), and the IM 2 vblank
  interrupt.
- ✅ **Video readout** — the 28×36 scrambled tile grid, 8×8 tiles in Namco's
  planar byte order, 16×16 sprites, and the two-PROM colour pipeline, rotated to
  the portrait screen.
- ✅ **Pac-Man renders** — boots from `$0000`, runs **~99% as recompiled native
  code** (the rest, its table-driven dispatch, via the interpreter) and draws
  its attract maze in full colour. See
  [`pacman-arcade-recomp`](https://github.com/sp00nznet/pacman-arcade-recomp).
- 🚧 **Jump-table discovery** — follow Pac-Man's task tables to recompile the
  last few percent that currently falls back to the interpreter.
- 🚧 **Playable + SDL frontend** — wire the joystick/coin inputs and the Namco
  WSG sound, then a window.

## Building

```powershell
cmake -S . -B build
cmake --build build --config Release
z80recomp info    <romdir>                 # program ROM summary
z80recomp dis     <romdir> 0x230B          # disassemble from an address
z80recomp analyze <romdir> 0x0000 0x3000   # discover blocks (reset + ISR)
z80recomp emit    <romdir> generated pacman 0x0000 0x3000   # recompile to C
```

## Repository layout

```
include/pacrecomp/  runtime API (cpu, mem, io, video, romset, recomp_rt)
src/                runtime: Z80 flag ALU, the board memory map + I/O, the
                    tile/sprite/colour-PROM video readout, addr->fn dispatch
tools/z80recomp/    recompiler: ROM-set loader, decode · analyze · emit, CLI
docs/               hardware + recompiler notes
```

## Credits & references

All code is original. With thanks to the Z80 community's opcode/flag
documentation and the exhaustively-documented Pac-Man hardware (the screen
scramble, the tile/sprite byte order, the colour-PROM resistor weights, the
`$5000` I/O map). **No ROM data ships here** — *Pac-Man* is © 1980 Namco /
Bandai Namco; supply your own set.

## License

MIT — see [`LICENSE`](LICENSE). Independent, non-commercial preservation work;
not affiliated with Namco / Bandai Namco.
