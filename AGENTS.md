# Source rules

The rules are those of the [Hard Hitter Tennis project](https://github.com/lemiur/hard-hitter-tennis-decomp/blob/main/AGENTS.md). The most important ones, and what is different here:

- **What counts:** every instruction, every address and every constant is the original's (`python tools/compare.py`, exit code 0), and `build/bin/rules` has no [match] finding.
  Don't leave a function in `src/` that differs.
- **Names** are the recorded ones, odd spellings included.
- **Constants:** a set of numbers whose names the game has as text has an enum in `include/library.h`: ATTR_ (kinds of ground), MEM_TYPE_ (memory types), CLUB_, SHOT_, SS_ (sound effects, not
  in opening/), CALG_NO_ (cameras) and FOCUS_ (steps of the memory card). Use a name only where the code shows that the number has that meaning: the bytes don't check it. Other numbers
  stay numbers for now, though the debug info names many of them (NOTES.md, "Open").
- **Generated files:** `include/types.h`, `functions.h`, `globals.h`, `opening.h` and the lists in `config/`. Change `tools/extract.py`, not the files.
- **opening/ (R1):** it was a program of its own, with other versions of PlayerData, Option_Data and `common`. `include/opening.h` has these, and its files include it in place of common.h.
- **Macros of our own** are in `include/library.h`, marked as ours, and used only where compiling confirms them.
- **The compiler's workarounds:** `"ints"`, `"loops"` and `"varargs"` in `config/toolchain.json` stand in for a release that isn't available. Don't work around them in the source: write the
  plain `(int) x`, never `fptosi(x)`, and the plain loop. Compile only through `tools/build.py`, `tools/compare.py` or `match`.
- **Empty tests (R17).** This compiler keeps an empty `if`, an empty `else` and code that can't be reached, so the instructions prove them. `rules` accepts them where
  the function matches, and only asks for a comment in the braces that says there is nothing under the test.
- **A call without a prototype (R25):** where the original had none in scope, the header's prototype gets another name around the include, with a `RULE-EXCEPTION: R25` and the evidence.
- **RenderWare** is older here than in Hard Hitter: `RpClumpGetFrame`, `RpAtomicGetFrame` and `RpAtomicGetGeometry` are functions, not macros, and animation goes through RpAnim, RpBone and RpMorph.
- **Layout:** four spaces, the function's brace on its own line, other braces on the same line, always braced. The original's layout is unknown.
- **C dialect:** gnu89, declarations at the top of a block. Japanese strings are written in UTF-8.
- **Tools:** new ones in C. `tools/` comes from the Hard Hitter projects, so parts of it speak of those games, or of `HH_GAME`, which isn't needed here. The self-tests
  (`plant`, `rules --test`) are only there.
