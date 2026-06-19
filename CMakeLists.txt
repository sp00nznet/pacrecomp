# pacrecomp - static-recompilation toolkit for the Namco Pac-Man arcade board.
#
# Builds two things:
#   * pacrecomp  - the runtime library recompiled game code links against
#                  (Z80 CPU + flag ALU, the board memory map + memory-mapped I/O,
#                   the tile/sprite/colour-PROM video readout). No SDL here.
#   * z80recomp  - the recompiler CLI (load a Pac-Man ROM set, decode Z80,
#                  analyze from the reset vector, emit C).
#
# A game repo consumes this via `add_subdirectory(pacrecomp)` (git submodule)
# and links `pacrecomp`. See README.md.
cmake_minimum_required(VERSION 3.16)
project(pacrecomp C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

# --- runtime library -------------------------------------------------------
add_library(pacrecomp STATIC
    src/cpu.c
    src/mem.c
    src/io.c
    src/video.c
    src/romset.c
    src/recomp_rt.c
)
target_include_directories(pacrecomp PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

# --- recompiler CLI --------------------------------------------------------
add_subdirectory(tools/z80recomp)

# --- tests (only when pacrecomp is the top-level project, not a submodule) --
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    enable_testing()
    add_subdirectory(tests)
endif()
