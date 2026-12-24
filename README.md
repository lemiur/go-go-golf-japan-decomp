# Magical Sports Go Go Golf (Japan) decompilation

A byte-matching decompilation of **Magical Sports Go Go Golf (Japan)**, PlayStation 2, SLPS-20037, August 2000.
The game came out in Europe two years later as Go Go Golf (SLES-51055).

**Progress:** all 1,448 functions of the game's own code compile to the original's bytes (643,996 bytes).
The disc shipped unoptimised and with its debug info, so types, names and source files are the originals.

NOTES.md says how the game differs from the European one, what its code revealed, and what is still open.

No executable, picture, sound or other file from a disc is in this repository, and neither is a compiler. You need your own copy of the
game. This is an unofficial project, not connected with the game's developer or publishers.

## Setup

1. Put your disc's `SLPS_200.37` in `orig/`. SHA-1: `aba412c4ac9f22902ddbc32eb6e123a62b543d12`
2. Get `ee-gcc2.9-991111-01` from [decompme/compilers](https://github.com/decompme/compilers), in a folder of that name
   under `~/ps2-compilers`. For another place, change `config/toolchain.json` or set `HH_COMPILERS`.
   They are Linux programs. On Windows the scripts run them through WSL, so the folder is in WSL, too.
3. Run `python tools/extract.py`, then `python tools/compare.py`.
4. Build the C tools with the host `gcc`: `make -C tools`, on Windows `wsl.exe -e make -C tools`. They go to `build/bin/`.

You need Python 3.9 or later. `pip install capstone` adds instruction text to the listings.

## Commands

Run them from the top of the repository. On Windows, put `wsl.exe -e` in front of the C tools (those in `build/bin/`).

```
python tools/compare.py              the check: build what changed and compare every function; exit code 0 if all are the same
python tools/build.py --types        the size and layout of every type
python tools/show.py NAME            the original's lines, locals and instructions
build/bin/match NAME                 what differs, by statement. FILE.c gives one line for each function
build/bin/draft NAME                 a machine-made draft from the executable's code and debug info
build/bin/near NAME                  similar functions
build/bin/rules                      check src/ against the source rules
```

## Compiler

| | |
|---|---|
| Compiler | Sony EE GCC 2.9 (`2.9-991111-01`), C, with three workarounds |
| Assembler | its own |
| Compiler flags | `-O0 -g -G8 -fno-common` |
| Assembler flags | `-g -G8` |
| Source encoding | UTF-8 here, converted to Shift-JIS for the compiler |

The game was built with a slightly older release, from between July and November 1999, that isn't available. 76 functions show it. Three settings in
`config/toolchain.json` make up for the difference: each build changes a temporary copy of the compiler and leaves yours alone. NOTES.md, "The compiler", has
the evidence, and `tools/cc.sh` the places.

This compiler keeps every jump, test and unreachable statement, so the comparison proves those, too. docs/idioms.md, "GCC 2.9", says which C gives which
instructions.

## Layout

| Path | |
|---|---|
| `src/` | the decompiled C, in the original's folders. `opening/` was a program of its own: the menus, the tournaments and the memory card. `kernelRW/` was next to the game's folder |
| `include/types.h`, `constants.h`, `functions.h`, `globals.h`, `opening.h` | generated from the debug info; don't edit |
| `include/library.h` | the library functions the game calls, written by hand from their public interfaces, and the macros |
| `config/` | the compiler settings, and generated lists of every function, variable and symbol |
| `tools/` | the build, the comparison and the drafting tools, from the Hard Hitter projects. [Hard Hitter Tennis](https://github.com/lemiur/hard-hitter-tennis-decomp) has their self-tests |
| `docs/idioms.md` | which C gives which instructions with these compilers |
| `AGENTS.md` | the source rules |

## Open

- The constants have their recorded names, but the bytes can't show whether a name is the right one at each place (NOTES.md, "Open").
- The game was never run for this project. What the comments say about screens, sounds and bugs comes from reading the code.
- There is no link step: functions are compared one by one, and no complete executable is built.
- RenderWare, Sony's libraries and the C library are not part of the functions counted here.

## Related projects

Hard Hitter is a tennis series by the same studio. It shares modules, such as memory, sprites and textures, and most of these tools.

| Release | Repository |
|---|---|
| Hard Hitter, Japan (SLPS-20098), the closest one in time | [hard-hitter-japan-decomp](https://github.com/lemiur/hard-hitter-japan-decomp) |
| Hard Hitter Tennis, USA (SLUS-20568) | [hard-hitter-tennis-decomp](https://github.com/lemiur/hard-hitter-tennis-decomp) |
