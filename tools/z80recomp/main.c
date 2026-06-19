/* main.c - pacrecomp CLI: decode/analyze/emit the Z80 program ROM of a Namco
 * Pac-Man board.
 *
 *   pacrecomp info    <romdir>
 *   pacrecomp dis     <romdir> [addr=0]
 *   pacrecomp analyze <romdir> [seed ...]
 *   pacrecomp emit    <romdir> <outdir> [name] [seed ...]
 *
 * Unlike a home-computer snapshot, the arcade board has no saved PC: the Z80
 * boots from the reset vector $0000, so that is the default seed. Code reached
 * only through the IM 2 interrupt vector (a ROM pointer table) is not found by
 * descent from $0000 alone - pass its address as an extra seed, or rely on the
 * host's interpreter fallback. */
#include "pacrecomp/romset.h"
#include "decode.h"
#include "analyze.h"
#include "emit.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define ROM_BASE 0x0000
#define ROM_SIZE 0x4000

static int usage(void)
{
    fputs(
        "pacrecomp - Namco Pac-Man (Z80) static-recompiler CLI\n\n"
        "  info    <romdir>                     program ROM summary\n"
        "  dis     <romdir> [addr=0]            disassemble from an address\n"
        "  analyze <romdir> [seed ...]          discover blocks (seeds default $0000)\n"
        "  emit    <romdir> <outdir> [name] [seed ...]   recompile to C\n",
        stderr);
    return 2;
}

static int load_prog(const char *dir, uint8_t *rom)
{
    if (pac_romset_load_program(dir, rom) != 0) {
        fprintf(stderr, "error: cannot load Pac-Man program ROM from '%s'\n", dir);
        return -1;
    }
    return 0;
}

static int cmd_info(const char *dir)
{
    static uint8_t rom[ROM_SIZE];
    if (load_prog(dir, rom)) return 1;
    printf("romdir:  %s\n", dir);
    printf("program: 16K Z80 ROM at $0000-$3FFF (boots from reset vector $0000)\n");
    printf("reset:   %02X %02X %02X %02X ...\n", rom[0], rom[1], rom[2], rom[3]);
    return 0;
}

static void disassemble(const uint8_t *code, int len, uint16_t base)
{
    int off = 0;
    char buf[48];
    while (off < len) {
        uint16_t pc = (uint16_t)(base + off);
        z80_insn_t in;
        int n = z80_decode(code + off, len - off, pc, &in);
        if (n <= 0) break;
        z80_format(&in, buf, sizeof buf);
        printf("%04X: ", pc);
        for (int i = 0; i < 4; i++) printf(i < n ? "%02X " : "   ", in.bytes[i]);
        printf(" %s\n", buf);
        off += n;
    }
}

static int cmd_dis(const char *dir, int have_addr, uint16_t addr)
{
    static uint8_t rom[ROM_SIZE];
    if (load_prog(dir, rom)) return 1;
    uint16_t a = have_addr ? addr : 0;
    printf("; %s  from $%04X\n", dir, a);
    disassemble(rom + a, ROM_SIZE - a, a);
    return 0;
}

/* Collect seed addresses from argv[from..argc); default to {$0000}. */
static int collect_seeds(int argc, char **argv, int from, uint16_t *seeds, int max)
{
    int n = 0;
    for (int i = from; i < argc && n < max; i++)
        seeds[n++] = (uint16_t)strtoul(argv[i], NULL, 0);
    if (n == 0) seeds[n++] = 0x0000;
    return n;
}

static int cmd_analyze(const char *dir, int argc, char **argv, int seedfrom)
{
    static uint8_t rom[ROM_SIZE];
    if (load_prog(dir, rom)) return 1;
    uint16_t seeds[16];
    int nseeds = collect_seeds(argc, argv, seedfrom, seeds, 16);
    z80_prog_t prog;
    if (z80_analyze(rom, ROM_SIZE, ROM_BASE, seeds, nseeds, &prog)) {
        fprintf(stderr, "error: analyze failed\n"); return 1;
    }
    printf("; %s  %d seed(s), first=$%04X  16K ROM ($0000-$3FFF)\n", dir, nseeds, seeds[0]);
    printf("blocks:        %d\n", prog.nblocks);
    printf("instructions:  %d\n", prog.ninsns);
    printf("external refs: %d (targets outside ROM)\n", prog.next_ext);
    int covered = 0;
    for (int i = 0; i < ROM_SIZE; i++) covered += prog.seen[i] ? 1 : 0;
    printf("coverage:      %d/%d ROM bytes reached by recursive descent\n", covered, ROM_SIZE);
    z80_prog_free(&prog);
    return 0;
}

static int cmd_emit(const char *dir, const char *outdir, const char *name,
                    int argc, char **argv, int seedfrom)
{
    static uint8_t rom[ROM_SIZE];
    if (load_prog(dir, rom)) return 1;
    if (!name) name = "pacman";
    uint16_t seeds[16];
    int nseeds = collect_seeds(argc, argv, seedfrom, seeds, 16);
    z80_prog_t prog;
    if (z80_analyze(rom, ROM_SIZE, ROM_BASE, seeds, nseeds, &prog)) {
        fprintf(stderr, "error: analyze failed\n"); return 1;
    }
    int nf = z80_emit(rom, ROM_SIZE, ROM_BASE, prog.blocks, prog.nblocks, outdir, name, prog.smc);
    if (nf < 0) { fprintf(stderr, "error: emit failed (%d)\n", nf); z80_prog_free(&prog); return 1; }
    printf("emitted %d functions (%d blocks, %d insns) from %d seed(s) -> %s/recomp_funcs.c  [%s_register_funcs]\n",
           nf, prog.nblocks, prog.ninsns, nseeds, outdir, name);
    z80_prog_free(&prog);
    return 0;
}

int main(int argc, char **argv)
{
    if (argc < 3) return usage();
    const char *cmd = argv[1], *dir = argv[2];

    if (!strcmp(cmd, "info"))    return cmd_info(dir);
    if (!strcmp(cmd, "dis"))     return cmd_dis(dir, argc > 3, argc > 3 ? (uint16_t)strtoul(argv[3], NULL, 0) : 0);
    if (!strcmp(cmd, "analyze")) return cmd_analyze(dir, argc, argv, 3);
    if (!strcmp(cmd, "emit")) {
        if (argc < 4) return usage();
        /* emit <romdir> <outdir> [name] [seed ...]; a numeric 4th arg is a seed. */
        const char *name = NULL; int seedfrom = 4;
        if (argc > 4) {
            char *end; strtoul(argv[4], &end, 0);
            if (*end != '\0') { name = argv[4]; seedfrom = 5; }  /* non-numeric: it's the name */
        }
        return cmd_emit(dir, argv[3], name, argc, argv, seedfrom);
    }
    return usage();
}
