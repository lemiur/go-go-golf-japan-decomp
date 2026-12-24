# Magical Sports Go Go Golf, Japan (SLPS-20037, August 2000)

The first version of the game, two years older than the European one. All 1,448 functions have the original's bytes, and so has every table and constant. `rules` has no [match] finding.

## Compared with the European release

1,344 function names are in both, 269 of these functions at the same size; the older compiler makes other code. By name, 93 are only here and 130 only there.

- **Sound:** `snd/` in place of `sound/`: other files and other functions.
- **Animation:** `anm/anm_mrph.c` morphs models with RenderWare's RpMorph, and key frames are set by hand (RpAnimSequence).
- **PNG files:** read by RenderWare (`RwImageReadPNG`); the later game has its own kernelRW/mtpng.c for it.
- **Frame rate:** 30 pictures a second in place of 25.

## Revealed

The comments mark more than 100 places with `BUG:`, where the code can't do what was meant. They come from reading, not from playing. Some of them:

- `plyr->ball.gy = -10000.0f` stands in two tests of game/game.c where `==` was meant, so what is behind them always happens.
- Six of the sound functions in game/game_se.c test and move the pointer `cTrig` in place of the counter behind it. It is never NULL, so these sounds are never played.
- MAGSYS_Fopen repeats the disc's read command while it could be started; its sister function magsys_LoadFileStart, while it couldn't.
- `upDownTotal` has no first value in match play, so the lead is compared with a number from the stack (game/game.c).
- The lengths of the third course don't belong to its holes: they don't fit the pars, nor the shot points (dat/dat_cors.c).
- All players share the club bonuses of player 4: main/main.c sets `PlayerType` to 4 always, not only when it is wrong.

Ten files call a function without a prototype, so a float travels as a double, or an int whole. They have an exception to rule R25 with the evidence.

## Open

- **The names of constants** are recorded with their values and the files that had them (`include/constants.h`). Whether the original wrote the name or a number isn't: both compile to the same code. They were put in
  by what each variable, parameter and table means. Where two enums mean the same (NOWPLAY_ and PLYR_TOUR_, HOLE_ and PLYR_HOLE_), the choice follows from which one the file had, or is a guess.
  - No recorded name: 100 as a kind of ground, PlayerST, tokui_club, motion_type, best_shot, calg->mode, the numbers of the courses, and the steps in opModeSw2 to 8.
  - 491 of the 1,657 names aren't used, some sets not at all: TMD_, PHASE_PL_, SYN_PORT, MIDI_SONG and MIDI_CH.
- **Wording that the bytes don't settle:**
  - `if (0) { }` in game_CamFWFade2 (twice), MEM_Alloc and psDebugMessageHandler: all that is left is a jump to the next instruction. In the first and the last an empty `switch` gives
    the same; MEM_Alloc has the `if (0)` of Hard Hitter Japan's.
  - game_IsBeforeWinning: `upDownTotal - 16 + game->hole` is one of two forms with the same bytes. game_PhaseBackSwingStart compares with 15.0 as a double, probably an expression with 30.
  - glb.c: whether its three variables had `= NULL` or `= 0`. The records are the same either way.
  - opgOpenMovie, lines 283 to 291: probably a comment. magsys_DecordCmpRun: three bytes stored on one line, twice, probably a macro.
- **The 62 `structure:` notes of `match`** are layout: a line break before `else if`, macro arguments on several lines, a brace without a line of its own. cors_InitModel and VAG_InitActive keep an empty arm,
  because the form that the note asks for gives other code (compiled). nGetPat calls Randl, whose prototype probably had another type in that file; the source hides the header's instead (R25).
- **Not checked:** the game wasn't run. What the comments say about screens, sounds and the labelled bugs comes from reading the code, much of it from work on the European release. The sound driver's commands 0x80C0, 0xA0,
  0xA1, 0xB0 and 0xB1 aren't explained.
- **Planted mistakes:** of 1,988 small mistakes planted in the finished source, 5 still match, and all are harmless, such as `while (2)` for `while (1)`.

## The compiler

Sony EE GCC 2.9, a release from between July and November 1999 that isn't available. The closest one is `2.9-ee-991111-01`, with its assembler and `-O0 -g -G8 -fno-common`; three settings in
`config/toolchain.json` stand in for the rest. Hard Hitter Japan (May 2001) was built with 2.9-991111-01 or a later one: it has none of the three traits below.

**The workarounds** change a private copy of cc1 for each build, never the compiler folder; `tools/cc.sh` has the places. Tested over
1,438 functions while they were being written, of which 1,254 matched without them:

| setting | what the original has | what 2.9-991111-01 makes | gained | lost |
|---|---|---|---|---|
| `"ints": "call"` | `(int) x` of a float calls `fptosi`, in all 134 places | `cvt.w.s` | 44 | 0 |
| `"loops": "7"` | an endless empty loop, `for (;;) { }`, has 7 instructions, in all 16 places | 9 | 9 | 0 |
| `"varargs": "floats"` | a function with `...` stores $f12, $f14, $f16 and $f18 | keeps only their room on the stack | 1 | 0 |
| all three | | | 54 | 0 |

- **ints and varargs** are what 2.9-990721 does. The two compilers differ there in one test of the flag for the R5900 each, and the workaround puts July's test back. 37 of the 76 functions with one of the traits
  match with the unchanged 2.9-990721, too.
- **loops** has no release that shows it: 2.9-990721 adds no nops at all. Lengths of 8 and 10 gain nothing.

Other releases, unchanged, on the same functions:

| compiler | functions that match |
|---|---|
| 2.9-991111-01, and 2.9-991111-01-dtls13010 | 1,254 |
| 2.9-991111, and 2.9-991111a | 1,134 |
| 2.9-990721 | 1,073 at least: 4 files of opening/ have a function that doesn't compile with it |
| 2.96, the European release's | 100 of the first drafts, of which 2.9-991111-01 matched 1,195 |

- `-fno-common`: 124 globals without a value stand in the file's own data, not in .bss.
- It keeps every test, jump and unreachable statement: docs/idioms.md, "GCC 2.9". So the comparison itself proves an empty test (R17), and `rules` only asks
  for the comment in the braces.
- An aligned typedef changes the type behind it as well: with `MagVec` (RwV3d, 16) in sight, every constant of type RwV3d is aligned to 16. kernelRW/camera.c has no MagVec in its debug info, and its three axes start
  at a multiple of 8 only, so it defines WITHOUT_MAGVEC in front of the headers.
- It adds the base and the index of a table in another order when it knows the table's size. So `globals.h` declares the 95 tables that were recorded without one as `x[]`.
- MagVec has an alignment of 16, but this compiler doesn't round an array of it up: `scb_cam_tbl`, 1,296 bytes, is `[3][18][2]` with 12 bytes an element,
  where the European one takes 1,728. `lgt_v[3]` has 36 bytes.
- MagMtx has 16 as well: CORS_DrwAttrLayer, CORS_DrwDff and game_DrwPlayerModel match only with it. So has the structure behind it, `_RwMatrix`: five functions of game_drw.c copy one through a pointer with
  `ld` and `sd`. `"aligned"` in `config/game.json` says so (`_RwMatrix`, not `RwMatrix`: that name takes the alignment from MagMtx). `sceMcTblGetDir` has 64, by MemCardCompareFileSize.

## The library header

`include/library.h` is the European one without the 37 functions that this release doesn't call, and with 25 that only this one calls. Those 25 are written from general knowledge of the libraries: the matching functions
confirm how many parameters there are and which are floats, nothing more.
