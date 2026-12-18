# Gurumin (JP, 2006) matching decompilation — notes

Do not publish game files, extracted assets or decompiled code beyond what the project's license allows.

## Targets
Source: `Gurumin\Gurumin JP\` (retail JP install). Pristine copies + SHA-256 in `re\bin\` (never modify).

| Binary | Size | Linker/timestamp | Role |
|---|---|---|---|
| `game.exe` | 692,224 | 7.0 / 2006-05-08 | small launcher |
| `bin\APP.dll` | 2,375,680 | 7.0 / 2006-05-09 | **main game code (first target)**; D3D9 build |
| `bin\APP8.dll` | 2,359,296 | 7.0 / 2006-05-09 | same code, D3D8 build (`.data1` section extra) |
| `Packs/sound3d/Update2/SoundArc/PADDLL.dll` | small | 2004 | helper DLLs, later |

The English Steam `game.exe` (6 MB, linker 12.0 / VS2013 Update 4, 2015) is a rebuild with its own matching
project in `decomp_en/` (cl 18.00.31101, flags `/O2 /Oy- /GS- /EHsc`; read `decomp_en/NOTES.md` and
`decomp_en/HANDOFF.md`). JP compiler habits below do not apply to it.

## Compiler (decoded Rich header)
APP.dll / APP8.dll (product ids per richprint's comp_id.txt, corrected 2026-12-03): 0x1c = C 13.00.9466 (141 objects),
0x1d = C++ 13.00.9466 (32), 0x40 = MASM 7.0 (54), 0x60 = C++ 13.10.4035 (30), 0x5f = C 4035 (1), 0x5d = implib 4035 (2).
The 4035 objects are the statically linked D3DX9 library (.rdata has the D3DX9 Shader Assembler 5.04.00.3900 banner and
D3DX warnings; d3dx9 is not imported). So all game code is cl 13.00.9466 (Visual Studio .NET 2002); all 166 /GS
functions in .text use the 13.00 sequence. A whole-tree rebuild with 13.10.6030 gave 0 new matches and 264 lost: the
compiler question is closed. Any inventory function that turns out to be D3DX code (D3DX math, shader assembler,
allocator) is library code and leaves the game count.
Flags: a per-unit sweep on 8 near-misses (2026-12-03: /O1 /Ox /Oy- /Ob2 /GX- /G5 /G6 /G7 /Op- /Og- /GS- /Gy- /Os /Ot)
never helped: /Ox /Ob2 /G6 /G7 /GS- /Gy- /Ot give identical code, the rest are hundreds of bytes worse. The flags stay
`/O2 /Ob1 /Op /Gy /GS /GX` for every file.
Only 32 C++ objects plus part of the 141 C objects hold game code (we have ~479 files), so original translation units
were large: a callee defined earlier in the same TU changes a caller's register allocation and slot sharing.

## Layout
- `re\` Ghidra project (`run_ghidra_export.bat` → `re\export\`), scripts copied from the TOD/TSH projects.
- `decomp\` source (`src\`), headers (`include\`), `env.bat` (VS2003 environment), build output (`build\`).

## Status
- 2026-10-29: skeleton created. Ghidra analysis of APP.dll done (`re\export\APP.dll\`: `functions.tsv`, `decompiled.c`,
  `data_refs.tsv`, `imports.tsv`, `exports.tsv`). Image base 0x10000000; one export `GuruMain` (0x1013dfb0); entry 0x101b5a8b.
  3,085 functions, ~1.85 MB of code. Imports: kernel32, user32, imm32, gdi32, winmm, shell32, ole32, advapi32,
  **d3d9 (Direct3DCreate9) and dinput8** only — rendering/input go through COM, so hook points for modernisation are few.
  Largest functions: 0x1011d810 (107 KB), 0x100d24a0 (55 KB), 0x10151ba0 (43 KB), 0x10104640 (33 KB), 0x100edea0 (32 KB).
  Next: locate the CRT boundary (entry 0x101b5a8b is late, CRT likely follows ~0x1018xxxx+), test-compile a few small
  functions with VS2003 to gauge 13.00-vs-13.10 divergence, then port the TSH tooling (gen/build/compare_obj).
- 2026-10-29: toolchain proven. `decomp\build.bat <file.cpp>` compiles with VS2003 (`/O2 /Gy`, C++) and byte-compares every
  `FUN_xxxxxxxx` / `M_xxxxxxxx` function with APP.dll (`tools\compare_obj.py`; relocations masked; the compared length includes
  the inter-function alignment padding, which also matches). Helpers: `tools\asm.py <addr>` (original), `tools\objasm.py <obj> <name>`
  (ours), `tools\fn.py <addr>` (Ghidra C). Run via `& .\build.bat` in PowerShell (cmd /c and bash fail to find it). Python:
  `C:\Users\Michael\AppData\Local\Programs\Python\Python313\python.exe` (has capstone).
  First matches in `src\app_0001.cpp`: 0x10001000, 0x10001010 (thiscall method; two separate `if (x == 0) return 0;` — the `&&`/`||`
  forms give a different block layout), 0x10001050. 3/3 trivial functions match with VS2003 `/O2` → 13.10 is viable at least for
  simple code; larger functions will show whether 13.00-vs-13.10 scheduling differs.
  CRT/statics start around 0x101b29e9 (`__security_check_cookie`, stdio, etc.); game code is 0x10001000–~0x101b0000;
  0x101d0000+ is ~1,200 tiny import thunks. `/GS` cookie present (VS2002+).
- Sample so far (6 small functions, `src\app_0001.cpp`, `src\app_0002.cpp`): 6/6 match with VS2003 `/O2 /Gy` (incl. calls, imports, globals).
  Needs `#include <windows.h>` (VS2003 PlatformSDK path in `env.bat` works). Callees' calling conventions come from the original
  (`ret N` = `__stdcall`; no stack cleanup after a call = callee cleans).
  **First divergence: 0x1000da40** (float: `(float)int` stored through an `fstp [esp+8]` / integer reload spill, stores
  of the same float twice). VS2003 `/O2`, `/Op`, `/fp:*` all give different code (`fild`/`fst` kept on the FPU stack). Likely
  13.00-vs-13.10 float codegen; unresolved. Float-heavy functions (math, camera, animation) may be unmatchable without cl 13.00.9466.
  Candidate next steps: (1) look for a VS .NET 2002 compiler (the exact build); (2) match the integer/string/COM-glue functions first
  with VS2003; (3) build a function-triage table (size, float ops, callees) to prioritise.
- Triage: `decomp\tools\triage.py` → `decomp\triage.tsv` (game code 0x10001000–0x101b0000 = 1,212 functions; 513 contain x87 ops;
  356 are ≤120 bytes without FP). Likely a single huge "Game" object (members at +0x3ee694 etc.), thiscall methods named `M_xxxxxxxx`.
- `src\app_0003.cpp`: 0x100022b0, 0x10002300, 0x10008430 match. Lessons: (1) trust the asm, not Ghidra's conditions
  (`-x < 3999 || x == -3999` was really `x = -x; if (x > 3999)`); (2) compare operand order matters (`x > right`, not `right < x`);
  (3) a shared `return 1` block can reveal the original's branch structure. Running tally: 9 of 10 attempted functions match
  (the one failure is the float function 0x1000da40).
- 2026-11-16: 19 functions match (`src\app_0001..0005.cpp`, `build_all.bat` totals them). Shared layout in `include\game.h`
  (hand-written `struct Game`, thiscall methods `M_xxxxxxxx`; slot arrays at +0x8c/+0xa4/+0x110, flag array +0x3ee694).
  Lessons: pointer-to-member needs a *complete* class or cl emits 16-byte MI pointers (`@28` instead of `@16`); `for (i = n-1; i >= 0; i--)`
  reproduces `dec eax; js` guards; a repeated "find slot" loop across four functions is one inlined `FindSlot`; branch order
  (`if (p) {...} else {...}` vs null-first) decides block layout. Still unmatched: 0x1000da40 (float).
- 2026-11-16 compiler finding: **/GS proves cl 13.00 (VS .NET 2002).** The original prologue is `mov eax,cookie; xor eax,[esp+N]`
  (cookie XOR return address) and the epilogue tail-jumps to `__security_check_cookie`. VS2003 SP1 (13.10.6030) emits
  `xor eax,esp` + call; Toolkit 2003 (13.10.3052) emits no xor + call, otherwise the same schedule as the original.
  Consequence: every function with a local array (/GS-protected) is unmatchable with 13.10. Toolkit and SP1 give identical
  results on all other functions so far. Flags now `/O2 /Ob1 /Gy /GS` (`/Ob1` proven: non-`inline` callees are not inlined).
  Status: 113 matched, 10 open (`decomp/open.tsv`: 13.00 codegen/encoder/GS walls). A cl 13.00.9466 would clear most of them.
- Recurring cl 13.00 walls (see decomp/open.tsv): **any [esp] memory operand is encoded with a zero disp8** (`89 44 24 00` vs VS2003 `89 04 24`), so every function that touches a local at `[esp+0]` differs by one byte per access; /GS prologue/epilogue; occasional register/schedule choices. 13.10 cannot fix these from source. Current: ~157 matched, 25 open.
- **Callee register knowledge inside one file** (corrected 2026-11-17): the caller keeps a value in edx across a call
  when the callee is *defined earlier in the same translation unit* and the compiler can see it leaves edx alone.
  This is ordinary cl 13.00 behaviour, not /GL. Place such functions after their callee in one file: the Vec4
  operators next to `Vec4()` in vec4.cpp (0x101ac9e0..0x101acbc0), KeyBank's constructor there too (0x101af420),
  Node::M_1019d6a0 after M_1019d680 and Node::M_101a2370 after M_101944d0 in scene_node.cpp.
  KeyBank::Sample (0x101af4c0) only gets `this` in edx when it is in vec4.cpp after Vec4() and Spline: its Vec4
  temporary's constructor and the Spline calls must both be known to leave edx alone.
- **Header declarations can change unrelated code** (2026-11-22): adding a member function declaration to KeyBank
  (key_track.h) changed cl 13.00's output for FUN_100b4f00 in char_move.cpp, which only includes the header. A
  `#define` in the same header did not. Run build_all + check_matches after every header change, however small.
- **/GX (C++ EH) is on in the original**: destructors with EH state frames match byte for byte with `/GX` and nothing regresses, so flags are now `/O2 /Ob1 /Gy /GS /GX`.
- Functions with an EH frame (`push -1 / push handler / fs:[0]`) must be written with **C++ linkage**: under /GX an `extern \"C\"` function is assumed not to throw and gets no frame. Map the mangled name to the address in `decomp/obj_symbols.tsv`.
- Another recurring 13.00 habit: when 0 is stored several times it is kept in a callee-saved register (`xor ebx,ebx`); VS2003 stores immediates. Seen in the enemy AI updaters 0x100e2080.. (source otherwise identical).
- At least one translation unit around 0x1013e6f0 was compiled **without optimisation** (/Od: ebp frames, every variable in memory, int3 padding between functions). VS2003 /Od lays the locals out differently, so those stay open for now (decomp/src_od/).
- 2026-11-16 status: 240 matched, 4 equivalent, 27 open of 1,212 game functions. All small (<=80 bytes) non-float functions are done; the open list is dominated by cl 13.00 walls (zero-register reuse, [esp] encoding, /GS, IPRA, /Od TU).
- cl 13.00 unrolls simple counted loops by 8 where VS2003 unrolls by 4 (0x101619a0).
- **Shared epilogue vs duplicated tails:** "VS2003 duplicates the return tail" was often a source spelling, not a wall.
  `if (g != 0 && (w = Get()) != 0) { ... } return 0;` gives the original's single epilogue (0x10001a90), and
  `if (g == 0) return 0; w = Get(); if (w != 0) { ...; return x; } return 0;` gives its `xor eax,eax` exit block
  (0x10001ba0, 0x10001bf0). Retry the open "tail duplication" entries with these forms.
- Anti-tamper stat guards decoded and matched (`src/anti_tamper.cpp`; see MODDING_MAP "Anti-cheat"); the checker
  0x1000e870 is 5 bytes off (edi/ebx swap in one loop). Counter 0x104c034c is a `short`, frame counter 0x104bf890 unsigned.
- **"Constant kept in a register" is not always a cl 13.00 habit.** VS2003 also loads the constant once (`mov eax,1` /
  `xor eax,eax`) when it fully unrolls a short constant-count loop or expands `memset`; it stores immediates only for
  separately written assignments. 0x100235e0 matched once its fills were written as `memset` and a `for` loop.
  Retry the open "zero/1.0f in a register" entries with loops.
- EH state stores that the original leaves out before a call (0x101728c0: no state update before `ModelState()`)
  match when that callee is declared `throw()`. The original compiler evidently knew the callee could not throw,
  probably because the callee was defined in the same file (see the callee note above). Use `throw()` on such
  declarations only where the
  original shows the missing state store.
- Callee-saved push placement follows the early exits: a test written as its own `if (x == 0) return 0;` before the rest keeps the push after it (0x1015c9e0). Where the original pushes *before* the first test (0x100014b0, 0x10199be0) no spelling has been found yet.
- A loop-style alignment pad (`lea ebx,[ebx]`, or `jmp` over `lea esp,[esp]`) before a 16-aligned join point with no loop around it is the end label of an inlined helper. Menu_SaveLoad 0x10064630 has two after `if (DAT_104bf8d4 != 1) DAT_104bf8d8 = 0; DAT_104bf8d4 = 2;`, which is MessageWindow_SetTitle(0) (0x1000cb30, `include/message_window.h`) inlined and folded. The same body written by hand has no pads. Look for a small function whose constant-argument fold gives the padded sequence.

## 2026-11-17: the original compiler (VS .NET 2002, cl 13.00.9466)
- The user installed VS .NET 2002 at `E:\Visual StudioNET 2002\`; `cl` reports 13.00.9466 and `link` 7.00.9466, the
  build in the Rich header. `decomp/env.bat` now uses it by default (`GURUMIN_VC` overrides).
- With unchanged sources: 334 matched (VS2003: 325 + 5 EQUIV). Every EQUIV (the `[esp+0]` disp8 encoding) and the /GS
  cookie function (0x1015fe20) match, so **all 190 /GS functions (1.07 MB of the 1.72 MB of code) are now in reach**.
  Two functions regressed because their source had been bent for VS2003; the plain forms match (0x10004650:
  `while (--count >= 0)`; 0x100235e0: seventeen separate `= 1` stores instead of a loop, which 13.00 turns into `rep stosd`).
- **The original used `/Op`** (improve float consistency): with it, three more functions match and none regress
  (0x100114a0's 1.0f kept in a register, KeyTrack::Insert's float parameters copied with integer moves, KeyBank::Clear).
  int-to-float conversions are rounded through the parameter's own stack slot (`fild [esp+8]; fstp [esp+8]`).
  Flags are now `/O2 /Ob1 /Op /Gy /GS /GX`.
- **Revisit every VS2003-era wall with the plainest source.** Workarounds written for 13.10 now hurt: the lazy-create
  getter 0x1017b1c0 and the shared-tail functions 0x10047400 / 0x100158b0 match as a plain `if`/`else` followed by the
  common code. The unroll-by-8 searches (0x100119d0, 0x10011aa0, 0x10148410, 0x100020d0) match as plain `for` loops.
- The remaining `open.tsv` reasons were written against VS2003; read them as "differs", not as a diagnosis.
- Still open under 13.00: the enemy AI updaters (0 kept in ebx, also used as the switch base: `sub eax,ebx`), register
  ties of a few bytes (0x1015cac0, 0x10169e10, 0x101992f0, 0x10034c80), 0x1000da40 (only the reload of the target).
- Tools: `tools/variants.py <file> <n> [flags]` builds `#if V == k` variants; `tools/pick.py <file> <k>` keeps one;
  `tools/sbs.py <obj> <symbol>` prints ours and the original side by side. From Git Bash set `MSYS_NO_PATHCONV=1`,
  or `/Op`-style flags are rewritten into paths.

- Float code now matches routinely under 13.00 + /Op. Patterns: an int-to-float assignment written plainly
  (`global = value;`) and repeated in a branch gives the original's single rounded temporary (0x1000da40 family);
  `if (cond) continue;` reproduces the NaN-aware `test ah,5 / jnp` of a negated float compare (0x100123d0); accessing
  `array[index].field` directly instead of through a local reference or pointer gives `lea reg,[reg+addr]`
  where a local gives `add reg,addr` (0x10016500, 0x1001a390). math.h's inline `acosf`/`atan2f` were emitted
  out of line (0x10001f60, 0x10001f80, symbols `_acosf`/`_atan2f`).
- /GS functions match like any other under 13.00 (0x10169780, 0x1013e0c0, 0x1005cdc0).
- **Functions with an EH frame need C++ linkage.** Under /GX (= /EHsc) a function *defined* `extern "C"` is
  treated as unable to throw, so its EH frame disappears. Name it `FUN_xxxxxxxx` without `extern "C"`
  (compare_obj and build_all accept the mangled `?FUN_xxxxxxxx@@...` names); declare C++ callees the same way.
- GameFile (0x101ad9e0 ctor, 0x101b2570 dtor -> File_Close) is 0x28 bytes: `FILE *handle; char name[0x24];`
  (Save_LoadSlot's frame). Save_LoadSlot builds one and never uses it.
- `strcmp(word, "literal")` is inlined as `repe cmpsb` with the literal's length including the NUL (0x100364a0);
  `memcmp` with the same length becomes dword/word compares instead.
- Pointer loops that end with a signed `jl` against the end address come from index loops (`for (i = 0; i < n; i++)
  a[i] = ...`), not pointer loops (0x1014b1c0).
- Local arrays are laid out in declaration order from the top of the frame down: the one declared first sits higher
  (ItmScramble: `table` declared before `key`).
- Math library (0x101ac000-0x101ae000, src/vec_math.cpp): `sqrt`/`sin`/`cos` are calls under /Op (no fsqrt inlining);
  float arguments of an inline helper are copied to the stack in right-to-left argument order (`LengthSquared(x, y, z)`
  copies z, y, x). Chained assignments store right to left (`a = b = c = 0` stores c first), which explains odd store
  orders (0x101ae770). Stores otherwise keep source order, so write them in the original's order (0x101ae710).
- Vec4 operators that return by value (0x101ac9e0 +, 0x101acb00 *, 0x101acb60 /) keep `this` in edx across the
  `Vec4()` constructor call because `Vec4()` is defined in the same file (vec4.cpp); they all match there.
- An empty `switch` case still counts when the compiler picks the split value if its body is not empty in the source
  (WindowProc's `case WM_KEYDOWN:` with a dead `if`).
- /Od translation units (src_od/) are built with `/Od /Oi`: strcpy expands inline there (0x1013e6f0). build_all includes them.
- Functions called on freshly allocated memory without a null check are plain methods (`node->Init()`), not placement
  `new` (0x1000b9f0).
- **The compiler picks its own operand order for `+` and `*` of equal-weight terms**; source order and parentheses
  inside one expression do not steer it. When the original evaluates the "wrong" term first, the first term was a
  named temporary: `float cosY = cos(a) * y; float ny = cosY + sin(a) * x;` (Vec4::RotateZ/RotateY/RotateX
  0x101ac300/0x101ac3a0/0x101ac440). Plane::Distance (0x101ad240) still resists because a temporary adds a store there.
- **x87 compare forms decide `test ah,1`/`je` versus `test ah,5`/`jp`** (2026-11-22, box_overlap.cpp): `!(a < b && ...)`
  gives the NaN-aware `test ah,5; jp`; the original's `test ah,1; je` / `test ah,0x41; jnp` come from the plain
  complements written out, `a >= b || c <= d || ...` (BoxCylinder_Overlap 0x10192200). An `if (d < r)` whose
  original is `test ah,1; je` was written `if (!(d >= r))` (BoxSphere_Overlap 0x10192520).
- **A float used by only one branch but written as a statement before the branch is hoisted** (cl 13.00 shares
  the `fild` with the other branch): writing it inside the call arguments (`Spline((float)offset / (float)span, ...)`
  four times) keeps one evaluation after the integer setup, as the original does (KeyBank::Sample 0x101af4c0).
- **Statement order before a call schedules zero/constant stores**: in Number_Draw 0x10012990 `y--; advance = 0;`
  before the ten `widths[k] = ...` stores gives the original order; declaring/initialising `advance` first does not.
- **Commutative sums of two pointer fields** (`sphere->y + sphereOffset->y`): the load order is the compiler's,
  whatever the source order; in 0x10192520/0x10192c90 it differs from the original at some sites (open).
- `-z` as a multiplication operand keeps `fld z; fchs; fmulp` when written `(-z)` (RotateY/RotateX).
- A min/max assignment whose value is the variable itself (`x = 1 < x ? x : 1`) is folded away; when the original
  keeps the self-copy, the result went into a new local (`float clamped = ...`, Input::Rumble 0x10142700).
- Two `return f(..., a, ...)` / `return f(..., 0, ...)` calls in an if/else let the compiler share the pushes of the
  common arguments, including a pushed 0 that doubles as the second call's argument (Texture_Load 0x1001e1a0); a
  local or ternary does not.
- `char` padding arrays inside a local struct turn on the /GS cookie; pad local structs with `unsigned long` arrays
  (VideoSurface::CopyTo 0x1015c6a0). `DrawText` is a windows.h macro: do not use it as a method name.
- A float temporary that lands in a dead parameter's stack slot comes from an expression passed straight to a
  `const float &` parameter (`v * (1.0f / frames)`, 0x1000ec70) or from a local assigned after the parameter's
  last use (FrameBlend_Start 0x1013fb10); a named local computed earlier gets its own slot.
- Whether a callee is *defined* in the same translation unit changes stack-slot sharing: with Cross defined in
  vec_math.cpp, PlaneFromTriangle (0x101af360) gave the Cross return temporary its own slot (frame 0x10 too big);
  in vec_ops.cpp, where Cross is only declared, it matches. Use this as evidence of the original file split.
- Same-file knowledge also decides **stack-slot reuse**: when a local vector's address is passed to a function the
  compiler cannot see, the slot is never reused for later temporaries. With Vec3_Dot / Vec3_LengthSquared defined in
  vec4.cpp, the segment-distance functions (0x101acd90, 0x101af260) put their last temporary in the dead direction
  vector and match. A frame that is 0x10 too big is a hint to move the callees in.
- **Inline budget**: within one function cl 13.00 expands an inline method only a few times, then calls the
  out-of-line copy. Game::TestScriptFlag (0x100022b0, now inline in game.h) is expanded 3 times and called once in
  ForEachActiveTrigger (0x100552f0), expanded twice and called twice in RaiseGameOverEvents (0x10054a60). A known
  function called "sometimes" after identical inline code is an inline helper.
- Two short constant loops in a row get **fused** by cl 13.00 (stores interleaved); written-out stores keep the
  original order and let the compiler keep the constant in a register for the earlier loops too (EffectManager::Reset
  0x10184170, effect definitions 0x1016f900: the two five-entry -1 caches).
- A clamp that tests the upper bound twice (cmp 15 / test / cmp 15 again) is the classic `max(min(x, hi), lo)` macro
  pair with double evaluation; write the macros inline in the expression (0x10017fc0). `add reg, -5` instead of
  `sub reg, 5` came from the subtraction inside the macro argument.
- Texture_Load (0x1001e1a0) is also an inline helper: functions that load a fixed texture expand it, including
  three `strlen` loops over the literal (0x10050460). `include/texture_load.h` holds it as `LoadTexture`.
- **Jump threading** of character tests: with `char c = *text;` cl 13.00 knows after `c == '('` that `c != '"'`
  and jumps past the later tests (blocks moved, about 15 bytes longer). Writing `*text == ...` in every test leaves
  the threading out; the loads are still merged into one register later (ListBank::FindCase 0x100558d0,
  ListBank::FindLabel 0x10055aa0).
- **extern "C" means no EH frame**: under /GX cl 13.00 treats an `extern "C"` function as not throwing and drops the
  exception frame for its temporaries. A function whose temporary (a returned Matrix4) gets an fs:[0] frame and
  state stores is a C++ function (Map_SelectMovie 0x1001f270).
- **Float comparison spellings** (fcomp, then the flag test): `a <= b` gives `test ah, 41h / jnp`, `!(a > b)` gives
  `test ah, 41h / jne`; `a >= b` gives `test ah, 1`, while `a < b` used as a skip test gives `test ah, 5 / jnp`. Pick
  the spelling from the flag test (KeyPrompt_DrawAll 0x1000d6b0: `!(x > -100000)` and `if (z < 0.9 || ...) continue`).
- **Element pointer after the first test**: a loop that tests one field of `array[i]` and only then works on the
  entry takes the pointer inside the `if` (`if (strcmp(events[i].name, "TALK") == 0) { GameTrigger *event =
  &events[i]; ... }`). Taking it first biases the loop pointer to another field. This matched RunQueuedEvents,
  IsQueuedEventReady and the Raise*Events family (0x10054970..0x10054c60).
- **Separate early returns**: a chain of float tests that ends with the return-0 block on the fallthrough of the
  last compare (the hit code behind a `jne`) was written as one `if (...) return 0;` per test, not one `||` chain
  (Box_Overlap 0x10191fd0; Cylinder_Overlap 0x10192a00). Stack slots shared between successive temporaries come
  from block-scoped locals: `float r; { float dy = ...; float dx = ...; r = ...; }` (Cylinder_Overlap).
- **Sum of two rounded calls**: `float s = (float)fabs(a) + (float)fabs(b);` rounds the first result into the cast
  temporary and copies it (fld/fstp) to a spill slot before the second call; separate statements keep it in place
  (Ground_HeightAt 0x10016700). Which operand cl 13.00 evaluates first does not follow the source order there.
- **ListBank::ReportError is an inline member**: FindVariable (0x10037090) expands it once (printf, callback,
  FreeAll inline) and calls the out-of-line copy 0x100359c0 for its other error. Units that need the expansion
  declare it inline in their own ListBank view (listbank_vars.cpp); listbank.cpp keeps the out-of-line copy.
- **Prefer repeated element access to a pointer local**: `T *p = &table[i]; p->a ... p->b` changes register and
  load order; writing `table[i].a`, `table[i].b` lets cl make its own address register like the original
  (Node::ApplyMaterialColours 0x1019c560, Npc_WaitFacingAway 0x10045c30, face change 0x1000f360 closer).
  Not universal: Sound_Queue 0x10054550 keeps a pointer in the original.
- **Switch on a value the cases set**: when a switch sets a count (`models = 1` / `2`) that later selects the work,
  `if (models == 1) ... else if (models == 2)` gets jump-threaded into each case; a second `switch (models)` keeps
  the stores and the dec chain of the original, and a `default:` that skips the work is a `goto` past it
  (Char_AttachWeapon 0x1001a990).
- **A slot variable for scaled indexes**: Companion1/2_Update (0x100b0880, 0x100b0f00) index their word, dword,
  state and record arrays through `int slot = index + k;` (`[slot + 2]`, kept in a register) and their byte arrays
  as `[index + 3]` (folded into the displacement). Writing `index + 3` everywhere folds all of them.
- **A zero kept in ebp means too many zero stores**: when ours holds 0 in ebp (`xor ebp,ebp`, `push ebp`, `mov [..],ebp`)
  and the original uses immediates, look for a store repeated before each `return`. Npc_WatchForPlayer (0x100b1520)
  clears `DAT_10210b30[index]` once at the end of an if/else-if chain; the compiler duplicates the epilogue itself.
- **An inline helper the compiler will not expand**: cl 13.00 sometimes emits a call to a small inline helper
  (`Atan2`, math.h `atan2f`) instead of expanding it, for reasons not tied to function size or position in the
  file. Where the original has the expanded code, call the library function directly: Enemy_ShoveAndBlast
  (0x10098be0) matches with `(float)atan2(x, y)`. Npc_RaiseAlarm shows the reverse (the original calls atan2f).
- **Register ties follow the struct's member list**: adding any member (even a pad split) to char_move.cpp's
  CharRecord flips Npc_PopUp (0x100b4f00) from matching to an ebx/ebp swap, while extra extern declarations do
  not. A function that needs another field of a shared view can go into its own unit with its own view
  (npc_sleep.cpp for Npc_SleepUntilWoken) instead of changing the view other matches depend on.
- **`dec / je / dec / jne` for "1 or 2"**: a switch whose cases 1 and 2 each carry the same statement
  (Enemy_DropIn 0x10048e90). Shared case labels compile to a range check, `x == 1 || x == 2` to two compares.
- **`sqrtf` and `atan2f` from math.h**: where `(float)sqrt(x)` stores its result after a following compare
  and `Atan2(...)` keeps the result in a temporary, the inline math.h float versions give the original order
  (Npc_RideBehindMarker 0x10047a10, Npc_RideAlarm 0x100b4930).
- **A float argument chosen by a condition**: where the original pushes the value straight from the FPU into one
  shared call, write two calls in if/else (the compiler tail-merges them). A ternary argument, or assigning a
  variable first, goes through a stack temporary (Shaga_Create 0x100425f0, Npc_Held 0x100469d0).
- **Calls cross-jumped from both branches**: when both arms end in the same calls (the pushes merge at a `jmp`)
  and the argument pops of three calls come as one `add esp`, repeat the last call in each arm instead of writing
  it once after the if/else; the shared form pushes the saved registers too early (TextureObject::DrawFrameAlt
  0x1014e940).
- **A walk up a linked list can be tail recursion** (Node::Root 0x101992f0): `if (parent == 0) return this; return parent->Root();` compiles to the original loop with the next pointer in edx; the plain `while (node->parent) node = node->parent;` loop keeps it in ecx. Try the recursive form when a pointer-walking loop matches except for its register.
- **A fallback object written as two calls**: when a node pointer falls back to another (`fire`, else the head) and
  the original loads the fallback into the same register before one shared call whose pops are not merged with the
  next call, write `if (a) Call(a); else if (b) Call(b); else {...}`: the calls are cross-jumped. The `a || (a = b)`
  spelling keeps the fail block inline and shifts registers (Enemy_SpinFire 0x100a7db0).
- **Vertex loops**: the loop pointer starts at the second field the body writes (DrawFrameAlt writes x then y; the
  original pointer is &y).
- **Early returns placed in the middle**: when the `return 0` block sits right after the guard tests (before the body)
  instead of being shared at the end, each test was its own `if (...) return 0;` (ModelBank::DrawLensFlares
  0x10166520, ModelBank::DrawShadows 0x10165e00).
- **Initialised local tables**: the order the compiler writes repeated values depends on the declaration order of the
  tables, which is not simply their stack order; try permutations (DrawLensFlares: sizes, steps, lenses, alphas).

## Source style (2026-11-17)
- Comment generously: a header comment per file, and a comment above every function saying what it does, who calls
  it and what its fields, constants and magic numbers mean. Comments never change the compiled bytes. The user's
  rule: "you can never have too many code comments." `decomp/QUEUE.md` section 7 lists files still missing them;
  `tools/annotate.py <notes.py>` inserts comment blocks above given signatures.
- Prefer readable names over placeholders once a function's role is clear; map non-address names to their address in
  `obj_symbols.tsv`, then run `tools/sync_symbols.py` to copy them into `symbols.tsv`.
- Some engine functions were written in inline assembly (frame pointer plus `or reg,reg` tests a compiler never
  emits): Mmv_DecodeFrameRle 0x10160a20 matches as an `__asm` block. Locals go in declaration order below ebp; label
  placement must follow the original jumps exactly. Do not name variables used inside `__asm` `length`, `size` or
  `type` (MASM operators).
- Two separate early returns (`if (!p) return x; if (!*p) return x;`) and a combined `||` condition give different
  block layouts (Node::Find 0x10191a30 needs the separate form).
- Call arguments that are themselves calls are evaluated before the callee's `this` is loaded only when written
  into a local first (TextureObject::BindStage0 0x1014b670).
- Same object, several names: ListBank (listbank.cpp), ResourceBanks (resource_banks.cpp) and TokenReader
  (type_parse.cpp) are one class (the script parser and its buffer banks); SceneOwner (texture_mgr.cpp) is the
  CharModel inside Character, and its `scene` is the Playback object (model_state.cpp). Merge them into shared headers
  (QUEUE section 8).
- A pointer chosen in an if-chain and used once afterwards (`p = &a[i].f; ... if (*p > 0) (*p)--;`) gives
  `add reg, symbol`; the original's `lea reg, [reg + symbol]` into a shared tail comes from repeating the whole
  statement in every branch and letting the compiler merge the tails (0x1001d7d0).
- Sums of products are reordered by the compiler regardless of source order; only the grouping (parentheses)
  steers the evaluation order (Plane::IntersectRay 0x101ad2c0: y + (x + z)).
- A search loop whose found-branch only `break`s is unrolled by 8; putting the work inside the loop and returning
  from there keeps the simple loop (ModelBank::Add 0x1017c570).
- A function's stack frame size reveals the type of its locals: three floats computed into a 16-byte constructor-less
  local is a `float t[4]` (TransformNormal 0x101ae130), not a Vec3 or separate floats.
- TextureObject +0x08/+0x0c are the texture width and height in pixels (FUN_101616e0 divides pixel UVs by them).
- Exception frames: with /GX (/EHsc) an `extern "C"` function gets no unwind frame for its locals with destructors.
  A function whose original has `push -1 / push handler / fs:[0]` must be a C++ function (Point_Transform 0x1001c510).
- Fully unrolled copies (28 byte stores, 5 dword stores) are written out in the source; cl 13.00 does not unroll a
  loop that long (DemoRecording::PlayFrame/RecordFrame 0x1015cf30/0x1015cd70).
- `x = (a + b) * c` with a store between the add and the multiply was two statements: `x = a + b; x *= c;`
  (Region_IsVisible 0x10021070). A float rounded to memory before fabs/atan2 means an inline float helper
  (AbsFloat in char_leash.cpp, Atan2 in enemy_moves.cpp), whose parameters are spilled.
- An `else` block placed first (right after a test) usually comes from else-if chains with one shared `return` at
  the end rather than early returns (ListBank::Evaluate 0x100caf90).
- A function that never uses `this` but is called with ecx set is a member function (TextureManager::OnLostDevice
  = Render_OnLostDevice); one called without ecx set from a method is a free or static function.
- Pass-through field compares: `0.0f < x ? x : 0` and `1.0f > a ? a : 1.0f` keep the original operand order of the
  compare; the mirrored spelling flips the fcomp operands.
- One helper applied twice to the same expression (`SignedField(code % 10000)` in a test, then again in the use):
  write the expression twice. CSE shares the idiv, the first inline call works on a copy and the second folds the
  dead remainder in place. A named `cost` local gives lea forms instead (Map_RouteLength 0x10049990).
- A pointer local into a table (`RoutePoint *point = &table[i]`) changes the order of the induction increments at
  the loop end; indexing the table directly can restore it (Map_RouteLength).
- A field read twice in a condition (`s[t].DistanceSquaredToLine(a, b) > s[t].w * s[t].w`) was written that way:
  the radius is copied to a stack slot before the call and the array address is computed twice, which keeps
  the triangle offset in a register. A named `float radius = s[t].w;` local CSEs the address and spills the
  induction variables differently (Node::SegmentHitsMesh 0x101a8780).
- A per-vertex index read once into an `int vertex` local and five `vertices[vertex].field` reads give the
  original's single imul per corner with the vertex pointer reloaded each time (Node::SegmentHitsMesh).
- `x = total + f(); return x;` against `total += f(); return total;`: the second rounds through total's own stack
  slot after the register pops.
- Arrays read at `index + 3` with scaled addressing (shorts, ints, 0x188 records) keep `index + 3` in a register only
  when it is a named local; byte arrays fold it into the displacement either way (Char_ClampStatus 0x1001a840).
- Tokenizer loops (ListBank::ReadWord and siblings 0x10035b10-0x10035fa0): test the characters through `*p` every
  time, not through a `char c = *p` local; with the local cl 13.00 threads jumps the original does not. The length
  limit is the loop condition at the bottom (`do { if (error) return 0; ... } while (length < 0x100);`), and each
  exit keeps its own copy of the terminating stores and `return 1`.
- A range test compiled as `fcomp 1.0; test ah,0x41; je skip` then `fcomp 0.9; test ah,5; jnp skip` is the negated
  form `if (!(z > 1.0 || z < 0.9))`; `z <= 1.0 && z >= 0.9` (in either operand order) gives `jp`/`test ah,1`
  (Drops_Update 0x1000c390). A float argument computed into a register and pushed as an int (`mov edx,[tmp]; push
  edx`) was a named local (`float alpha = ...;`) rather than an expression in the call.
- Two branches ending in the same call can be one shared call in the original's code because the compiler merged
  them: write the call in each branch (`if (a) { s = 1; Play(); } else if (b) { s = 0; Play(); }`), not an early
  `return` plus one call at the end; the merged tail schedules `this` differently (Npc_TalkFacing 0x1001c210).
- Several full calls in an if/else chain that differ in one argument compile to shared pushes before the branch,
  one differing push per branch and one call (cross-jumping); a conditional expression in the argument gives a
  select into a register instead (Char_SetHandTool 0x10012510, Screenshot_ReadBackBuffer 0x1013e9d0). A global read
  in several conditions of the chain loaded early into a register was a local (`int level = DAT_10c64ad4;`).
- A mode that is first resolved (`if (mode == -1) { if (...) mode = 0; else mode = 1; }`) and then dispatched lets
  the compiler thread the jumps straight into the attach/remove blocks; a conditional expression gives setcc.
- A /GS cookie (`push ecx` frame, cookie check before every return) in a function without any buffer means the
  original declared a character array it never used; an unused `char unused[8];` reproduces it
  (Helmet_FaceSettings 0x10014d30, commented in the source).
- A search loop whose found-branch's work sits at the end of the function and jumps back to a shared tail, while
  the not-found work falls through after the loop, was written with the whole tail (`...; return slot;`) inside the
  found-branch and again after the loop; the compiler cross-jumps the duplicate tail (Node::Load 0x101ac010).
- A destination computed before a branch that only picks the source (`mov edi,dest; test; je; mov esi,a / lea
  esi,b; rep movsd`) was an if/else with one full assignment per branch; the compiler hoists the common part. The
  conditional-expression form computes the source first (Node::SetupSkins 0x101ab9d0).
- Arguments pushed before a branch that only computes one argument (the sprite alpha in EffectManager::DrawSpriteA
  0x101890f0) come from one full call per if/else branch: the compiler hoists the shared pushes above the branch
  and merges the tails. A conditional expression as the argument is evaluated before all pushes instead.
- Bits 0-7 of a word stored as bytes with `mov al,dl; shr al,n; and al,1` (byte shifts) were read from the low byte:
  `((unsigned char)bits >> n) & 1`; `(bits >> n) & 1` shifts the whole register (InputState::SetButtons 0x1015cae0).
- A `<=`/`>=` test that lets NaN through (`test ah,0x41; jnp` / `test ah,1; je`) is the negation of the opposite
  comparison, written as an early exit `if (a <= b || c >= d) return 0;` (Box_Overlap 0x10191fd0).
- Two Vec4 locals sharing one stack slot (a frame 16 bytes smaller than ours) were in disjoint scopes: the copy
  used only to measure a distance sat in its own block (Char_CanSee 0x10043e20).
- A call with ecx loaded from a global object pointer and no `add esp` afterwards is a method of that object
  (thiscall), even when the pointer was only tested before: `DAT_10255f08->Raycast(...)`.
- Locals that overlap the stack slots of temporaries from an earlier block (Vec4 locals at offsets the original
  also uses for the smoothing temporaries) were declared in their own `{ }` scope after that block; function-scope
  locals declared later still get slots of their own (Sound_UpdateListener 0x10021c80).
- A clamp computed twice (`test; setl; dec; and` before and after the compare) is a `__max` expression repeated
  in a conditional: `__max(0, t - 5) > limit ? limit : __max(0, t - 5)` (Item_DrawCaption 0x1003c370).
  `__max(0, x)` gives `setl`, `__max(x, 0)` gives `setle`.
- `strlen(s) / 2` divides unsigned (`shr`); the original's `cdq; sub; sar` is `(int)strlen(s) / 2`.
- Range checks written as two statements (`if (i < 0) return 0; if (i > max) return 0;`) keep the shared
  `return 0` block inline right after the tests; `if (i < 0 || i > max) return 0;` moves it to the end of the
  function (Bgm_Play 0x1003aef0).
- An if/else whose then-branch is the common path (`if (attacking == 1) {...} else {...}`) puts the else-branch at
  the end; the same logic as early returns lays the blocks out the other way (Kind4a_Update 0x1009ddd0).
- A reloaded-pointer copy `T *p = param;` made before a loop moves the parameter loads above the first test
  (Rle_Decode 0x101612b0); a table indexed `[group * 256 + word]` should be declared `[groups][256]` when the
  original steps a row pointer (Text_Substitute 0x1000c020).
- An `inline` helper with a call and three stores was not inlined at /Ob1 here; duplicated statements matched.
- `cmp eax, ebx` (the zero register) after a call where cl 13.00 gives `test eax, eax`: the result went into a
  local first (`void *opened = file.Open(...); if (opened == 0)`) (MmvPlayer::Open 0x10160a90).
- A zero register (`xor ebx, ebx` in the prologue, `push ebx` for every 0) can lose ebx to a CSE of an address
  used at the top and again deep in the function (`&DAT_10db6ee8[index].matrix`); reaching the second use
  through a local pointer (`AnimModel *model = &DAT_10db6ee8[index]; ... &model->matrix`) stops the CSE and
  brings the zero register (and the original frame size) back. Stores issued before the Vec4 constructor calls
  come from statements written before the Vec4 declarations (Enemy_ChaseAndSlash 0x1009d490).
- cl 13.00 cross-jumps identical tails of sibling if-blocks and canonicalises the order of plain constant
  stores while doing so: swapping two stores in the source does not change which blocks merge.
- A palette built with `movzx reg16` and `and reg, 0xfff8` works on unsigned shorts:
  `(unsigned short)(unsigned char)r & ~7` (MmvPlayer::Open).
- Reads from a buffer with a moving cursor whose position is also counted in an address-taken int (`p += n;
  offset += n;` per field) explain a run of stores to that int between the copies (Save_Load 0x1003b2c0).
- A big sparse `switch` lays out its case blocks in source order; recover that order from the original's block
  addresses (Map_SetEntryFlags 0x10021380).
- cl 13.00 turns plain fill loops into `rep stosd`, packing shorts into dwords (`for (i < 0x44c) a[i] = -11` gives
  `mov eax, 0xfff5fff5; mov ecx, 0x226; rep stosd`), so a fill of a value memset cannot make is still a loop
  (Game_Reset 0x1003e710).
- Ghidra drops `this` for thiscall callees whose ecx is set well before the call (`mov ecx, 0x104687b8` six
  stores earlier): an unexplained early `mov ecx, imm` is the object of the next call.
- Long store-only functions can be generated from the pseudocode (store widths from the asm, `Fill` targets from
  the `mov ecx` before each call) and then fixed by comparing instruction offsets to find the first divergence.
- A local `char table[256][4] = { "..", ... }` compiles to a word load and a byte load from each literal plus a
  zero store for the 4th byte (no block copy); replay the stores against the image to recover the strings
  (Text_ToFullWidth 0x1015d520). Test order matters: `(c >= 0x7f && c < 0xa0) || c >= 0xe0` is not the same layout
  as its negation with the branches swapped.
- `(flags & 0x80) == 0x80` on an unsigned value compiles to `test al, al / jns`; on an `int` it stays
  `and ecx, 0x80 / cmp cl, 0x80` (Ability_GetDescription 0x100144c0, whose parameter is therefore `int`).
- A loop that clears two arrays of the same length (`for (i < 0x42) { a[i] = 0; ...rest... }`) is split by cl:
  the plain clear becomes a `rep stosd` scheduled into the code before the loop, which changes the loop's registers;
  a separate `memset` before the loop does not give the same code (Map_ResetOnEnter 0x10023900).
- Small local char buffers: the declared size changes the frame layout. `char number[8]` (only five bytes used)
  matched WorldRenderer::LoadCharacter where `[5]`/`[6]` put it below another local.
- Structures with many member arrays (WorldRenderer, 0x1410d0 bytes) are easiest to lay out with a generator that
  takes (offset, size, declaration) rows and emits the padding; a constructor that constructs the members in order
  checks the layout (world_ctor.cpp).
- Texture loads by literal name (`FUN_10174ce0(FUN_1013f8a0(name, 0), 0, 0)`) come from a one-line inline helper
  (`LoadIti`, face_anim.cpp / bs003_variant.cpp); the full `LoadTexture` of texture_load.h is not inlined at /Ob1.
  Repeated loads at the end of switch cases are cross-jumped into one call, so write each case in full.
- Locals that live only in one block should be declared in that block: cl reuses their stack slot for later
  spills (SystemSav_ReadRecord 0x101603c0 matched its frame once `zero`/`word` moved into their loops).
- A triangle test whose later Vec4 locals share stack slots with earlier call temporaries (and whose shared
  `return 0` sits at the end) nests the rest inside `if (!(u < 0.0f) && !(u > det)) { ... }` (C0/C3 tests, NaN
  passes); each successive interpolated value got a fresh local (`edgeU`, then `hitU`): reassigning `uB` gives
  the same instructions with the float slots permuted (Node::IntersectTriangle 0x1019dca0).
- `DAT_11affdd8[name[3] * 10 + name[4]]` was `DAT_11afffe8[(name[3] - '0') * 10 + (name[4] - '0')]`: cl folds the
  '0' digits into the displacement (0x11afffe8 - 0x210), so a fake global appears 0x210 below the real table.
- Rule merge trap: reading a global array through a struct that has any union or nested POD struct member (even
  `union { int a; float b; } u;` far from the fields used) changed register allocation in Npc_Greet 0x100b8220
  (an extra `push ebx` and a CSE of `index * 4`); the same offsets in a struct whose members are only scalars,
  arrays, pointers and Matrix4 match. AnimModel has four anonymous unions, so npc_greet.cpp keeps its Character view.
- Three FILETIMEs in ascending address order with an 8-byte gap after the last-write time are an array
  `FILETIME times[4]` used as times[0..2] (SystemSav_WriteRecord 0x1015fea0); separate variables are ordered differently.
- Copying a byte buffer once per loop iteration into an `int c` local gives the original's movsx/xor/add sequence
  in cl's 8x-unrolled checksum loops; two reads of `name[i]` do not.
- Comparison operand order is visible: `count > to` gives `cmp eax(count), reg / jle`, `to < count` gives
  `cmp reg, [count] / jge` (Node::BlendFrames 0x1019b630). Matrices passed by value are copied with `rep movsd`
  onto the stack in argument order.
- Reading the three triangle indices into locals once, and evaluating `MAX(...) + MIN(...)` in that order, matched
  the original's load and compare sequence in Node::BuildCollisionSpheres 0x1019e120 (MIN/MAX macros evaluate twice).
- A setter that loads the stored value before the index (`mov eax, [esp+4]; mov edx, [esp+8]`) when its twin loads
  the index first stores a float: float copies go through integer registers in argument order (0x1015cac0).
- Walls written down as "VS2003 does X" deserve a retry with cl 13.00: statement order of independent stores
  does change the output (0x10034c80 matched with the two stores swapped, 0x10166870 with `m_00b8 = 0` first),
  and a call that keeps `this` in ecx is a method call (MeshInstance::M_10169e10 calls Upload, not a free function).
- `int left = counter; if (left != 0) counter = left - 1;` gives `dec eax / mov [counter], eax` where
  `counter--` copies to another register first (0x1000ed20). A clamp written as two ternaries through a second
  variable (`int c = x > 0 ? x : 0; int slot = c > 3 ? 3 : c;`) gives the branchless low clamp and a
  `mov esi, 3 / cmp / jg / mov esi, eax` high clamp (0x1016b1e0).

## 2026-11-22: one shared Vec4 (include/vec4.h)
- Replacing the per-file Vec4 copies with `include/vec4.h` (out-of-line `Vec4()` at 0x101ac990, so Vec4 is non-POD)
  changed no codegen in 109 files, including the 27 whose copies had no constructor: uninitialised `Vec4` locals,
  Vec4 arrays and extern Vec4 globals do not pull in a constructor call there. Reference vs pointer parameters
  (`DistanceToSegment`) and `const` on `operator*` change only the mangled name.
- Exception: `npc_greet.cpp` Npc_Greet (0x100b8220). With the shared header and no other change the compiler keeps
  `&DAT_10254390[index]` in ebx (extra push, frame +4). The member set or order of the declaration tips register
  allocation, so declaration order can matter even for out-of-line methods (open.tsv).
- A union member cannot have a constructor (C2620): `scene_node.cpp`'s `bounds` union became plain `Vec4 bounds[3]`.
  The int fields that overlaid it were floats (first vertex z); a float-to-float field copy compiles to the same
  `mov` pair as the int copy did.
- `char_slot.h` `ParamVector::operator=` sits at 0x101acc20 (Vec4::Copy), and the implicit copy assignment
  0x100357a0 calls it per member. This suggests Vec4::Copy is really `Vec4 &operator=(const Vec4 &)`. Unconfirmed,
  because no source file uses ParamVector yet.

## 2026-11-22: one shared Matrix4 (include/matrix4.h)
- `include/matrix4.h` replaced every per-file `Matrix4`/`Matrix`/`CharMatrix`/`NodeMatrix` copy (77 files plus
  `world.h`) with no codegen change, including about 45 files whose copies had no constructor or destructor: giving
  them `Matrix4()` (0x101ae770) and `~Matrix4()` (0x1013eda0) changed nothing, because they only use matrices through
  pointers, references and members of records they never construct.
- `SetTranslation` takes the `Vec4` its callers pass by value (16 bytes on the stack, the same as four floats); the
  definer in containers.cpp matches with either spelling. `SetPosition(x, y, z)` at 0x101adec0 in map_view.cpp is
  `Translate`.
- A class with a constructor cannot sit in a union (C2620), so the `Character` position union in world.h (and the
  one in pushing_platform.cpp) became plain `Matrix4 matrix`, and the position is `matrix._41/_42/_43` through the
  D3DMATRIX-style element names the header adds beside `m[16]`. The camera list `DAT_1032d5b8` stores `Vec3 *`, so
  `&matrix._41` is cast there until Vec3 is shared.
- `node_dtor.cpp` `NodeBody::~NodeBody` destroys Matrix4 members with the shared empty destructor; its other member
  type `Element` (float v[4] with an out-of-line destructor) looks like Vec4 with an empty destructor. Unconfirmed.

## 2026-11-22: Vec3, Node and the COM/D3D views shared
- `include/vec3.h` is a plain POD (x, y, z). The `Vec3_Dot`/`Vec3_LengthSquared`/`Vec3_Length` helpers take `Vec4`
  pointers at every call site (vec4.cpp defines them that way), so they are declared once in `vec4.h`. `Matrix4` has
  a third union view of its rows as `Vec3 axisX/axisY/axisZ/translation` (POD, so allowed in the union); the camera
  list `DAT_1032d5b8` takes `&matrix.translation` without a cast.
- `include/node.h` is the one `Node` (0x18a0 bytes); 45 files plus nine aliases (RootNode, HeadNode, PathNode,
  AnimNode, CollisionNode, PlacedNode, ShagaNode, ModelNode, VisNode) use it, and world.h's `m_22fc`/`headNode` are
  `Node *`. Facts the merge settled:
  - `QueueDraw` (0x10199e20) takes the parent matrix first: `DAT_10836ec8` is a Matrix4 (game_reset.cpp sets it to
    identity), not a draw list.
  - `M_101946b0` takes an `unsigned char` (its callers push 0xfe, not -2) and sets `unsigned char m_189a`;
    `m_189a`/`m_189b` must be unsigned or Init's 0xff stores become `or al, 0xff`.
  - `M_10191920` collects up to 8 nodes in state 0x4000 and `M_10191990` stores them in the saved block
    (`NodeSaved::linkedNodes`, Node pointers).
  - `RestartColourPlugs` (0x1019b300) passes the motion name through to the keys (`const char *motion`).
  - Copying the float fields 0x1880/0x1888 with `=` compiles to integer moves, so one typed field set serves both
    Init (float stores) and Clone (copies).
  - `Node::tint` (0x2ac) w is the alpha node_fade.cpp fades; `pathKind` (0x1879) = 2 marks camera paths.
- `include/com_min.h` holds `IUnknownLike` (QueryInterface takes `const _GUID &`), `include/ddraw_min.h` the full
  `SurfaceDesc` and `IDirectDrawSurfaceLike`; `d3d9_min.h` gained `LockedRect`, the texture's typed
  GetSurfaceLevel/LockRect/UnlockRect slots and `IDirect3DSurface9Like` (slots named after the real API).
- `CharRecord` (`DAT_10db6ee8`) is the AnimModel embedded at `Character + 0x10` (`DAT_10db6ed8`): merging it means
  sharing AnimModel (anim_model.cpp, `CharModel` in world.h) as `Character::model` first. A field at CharRecord
  offset o is at Character offset o + 0x10.

## 2026-11-22: node data, mesh, key tracks, AnimModel and DirectInput shared
- New headers: `key_track.h` (KeyTrack 0x14, KeyBank 0xa84), `node_data.h` (NodeExtra, NodeSkin 0x561c, NodeSaved),
  `mesh.h` (Vertex 0x70, VertexPack 0x74, IndexList, Material 0x180, MeshData), `anim_model.h` (AnimModel 0x249c,
  MotionChannels 0xa98, Playback 0x7c84), `dinput_min.h` (DirectInput interfaces, effect structs, Input).
- **AnimModel is 0x249c bytes, the full record stride.** So a Character record cannot hold one at +0x10: the old
  `Character` view (`DAT_10db6ed8`) was the same array seen 0x10 bytes early. Its `id` (0x0) is the previous slot's
  `AnimModel::nextSlotId` (0x248c), and its 0x4-0x10 bytes are the previous model's 0x2490-0x249c. All users now
  index `DAT_10db6ee8` (field offset - 0x10); a record's id is read as `DAT_10db6ee8[i - 1].nextSlotId`.
- Classes with constructors (Vec4, Matrix4, KeyBank, KeyTrack) cannot sit in unions (C2620), so AnimModel's
  multi-use slots are anonymous unions/structs of PODs only. model_params.cpp stores an int mode in the float
  `m_23d8.z` through `*(int *)&m_23d8.z` (the original writes the int bits there).
- Codegen-neutral changes tested: float stores of 0 match int stores; float parameters passed through match int
  parameters (SetPendingPush, M_10161af0); KeyBank needs no destructor.

## 2026-11-22: behaviour state, effects, textures, model bank, script parser shared

- `DAT_1020b430` is one 0x40-byte behaviour state per character slot (`char_state.h` CharState): each behaviour
  reads the same words under its own names, so the header gives each offset a union of the names (with the file
  that uses each). Whole-block users index `words[16]`; char_shove.cpp sees four `Shove` entries.
- **/GS cookie from a struct's char array:** a local of a struct type that contains a `char` array gets a security
  cookie. EffectOptions' locals (npc_frozen.cpp, char_move.cpp) have one in the original, so the type has a char
  array; `settings[8]` at 0x24 is the one consistent with every use. Without it the prologue lacks the cookie.
- **throw() on a constructor changes the callers' EH states:** EffectOptions() is declared `throw()`; without it the
  caller emits an EH state store before the call (anim_channels.cpp ModelInstance constructor).
- An inline member defined in the class body can still be called out of line where the original did:
  Game::TestScriptFlag (0x100022b0) stays inline in game.h and item_caption.cpp, route_follow.cpp, damage_zone.cpp
  and tutorial_page_next.cpp still call (and emit) the out-of-line copy.
- Bank models are AnimModels (0x249c); the bank's `Add` stores the model's root node twice (root, loadedRoot).
- ListBank's 0x440c table holds a constant's value or a pointer to a variable's storage (`ScriptVariableValue`
  union), and 0x2240c is the evaluation result buffer.
- **Allocate-if-missing through a local:** `Playback *playback = motion; if (playback == 0) { motion = alloc(...);
  playback = motion; } playback->Init();` keeps the member in ecx (the `this` of Init) as the original does
  (AnimModel::CloneModel/LoadFile, 0x1017b210/0x1017b9b0); testing the member directly reloads it into eax, and
  `motion = playback = alloc` keeps eax too.
- A 4-element float row zeroed with a `for` loop (`DAT_10255160[index][k] = 0`) is unrolled into stores of a zero
  register shared with the next loop's counter; four separate `= 0` statements use the callee-saved zero instead
  (Enemy_SeekShaga 0x100d2110).
- `static const float` constants are read from memory (`push dword ptr [x]`, `fcomp [0]` relocations to our own
  data); the original's immediates and its .rdata float constants come from `#define` literals (shadow_texture.cpp).
- cl 13.00 unrolls a counted loop over a local table 8 times by itself (`for (m = 0; m < 0x2000; m++) if (count[m])
  {...}` in Node::BuildMesh 0x101a82d0 gives eight bodies and `add eax, 0x20`), and turns zeroing loops over local
  int tables into `rep stosd`; a 0x28000-byte frame of int tables gets the aligned `and esp, -8` prologue.
- **atan2 spellings decide the frame** (enemy_strafe.cpp): `(float)atan2((double)x, (double)y) + 3.1415f` gives the
  aligned `and esp, -8` frame and rounds the result (`fstp`/`fld` of a float slot) right after the call; the float
  `Atan2(float, float)` helper rounds the same way but leaves the frame unaligned (ebp then becomes a fourth register),
  and helpers with double parameters (or `atan2(float, float)` from <math.h>) align the frame but drop the rounding.
- `cond ? "a" : "b"` as a call argument is evaluated before the other arguments; the original's `push` of the common
  arguments followed by a `jne` between two string pushes comes from an if/else with two full calls (Enemy_StrafeAndBurst).
- Look-alike functions match from one source shape: Enemy_StrafeAndLunge 0x10099040 matched at the first build from
  the draft of its twin 0x1009a690 with only the differing lines changed.
- Copying a Vec4 from a pointer next to setting another Vec4's fields: the stores interleave as in the original
  when the other vector is written first (`up.x = 0; up.y = 1; up.z = 0;` then `caster.x = p->x; ...`; Node::
  RenderShadowTexture / DrawShadow).
- Assigning the address of an operator temporary to the pointer
  parameter (`colour = &(*colour * tint);`) compiles (C4238) and gives QueueDraw's frame and parameter reuse (QueueDraw itself is still open).
- Matrix product temporaries of `projection = projection * (if/else ScaleMatrix(...))` share one slot when written
  as an if/else with the product in each arm (two EH states, one tail); a ternary is not needed.
- **Three-term float sums inside call arguments** (WorldRenderer::DrawPictures 0x10167440): with the half size CSE'd, `x - half + offset` and `y + half + offset` came out in the original order, but the right edge (original `fld offset; fadd x; fadd half`) needed the grouping `offset + (x + half)`; the same spelling in another branch may still schedule differently, so try groupings per call. A `Vertex *first = &v[i]` pointer local gives `add esi, edx` where the original keeps the index product and uses `lea` twice: index the array again instead (Node::BuildMesh 0x101a82d0).

## Stack-slot order of same-size locals (2026-11-23)
cl 13.00 does not place same-size locals (two Vec4s, two ints) in declaration order: the variable referenced more
often gets the lower address; declaration order only changes the constructor call order. Two locals with swapped
slots therefore usually mean a reference count is off, often a statement that uses the wrong variable
(Sound_UpdateDopplerLoops 0x1004fbe0 matched once step.Fill(0) became lead.Fill(0), which is also what the code
means). A self-assignment does not count. Char_HikariRide 0x1002cc70 (ints) does not follow the rule yet.
Ints follow the same rule counted after optimisation: memory references that survive (address-takes included,
CSE-merged source repeats not), cold blocks not discounted, ties to the second-declared variable; the fild spill of
an int-to-float conversion counts as a reference of its variable. Block-scoped one-use variables may share a slot
with a later block temporary. Char_HikariRide: eight real &next references would flip next/group; the source the
original had there is not found yet.

- Anonymous unions added to Node (m_1884) or AnimModel (m_0280) changed the code of unrelated matched functions (Node::WeldVertices, FUN_100b4f00 in char_move.cpp): give a reused field one plain typed member (rename it) or split a pad into typed members instead of wrapping it in a union in these classes. Adding an #include to char_equipment.cpp also changes FUN_100615f0 (20 -> 349 diffs), so that file keeps local declarations.
- FUN_100b4f00 (char_move.cpp) is a fragile ebx/ebp register tie: the number of declarations in matrix4.h tips it (one extra member or free declaration loses the match, two restore it). When a new Matrix4 member breaks it, also move a genuinely shared declaration into matrix4.h (batch 344 moved DirectionMatrix and Multiply there), never a dummy or duplicate.

- Effect lights: DAT_118e99f8 has EFFECT_LIGHT_COUNT (0x80) manager lights plus two ribbon lights (0x80, 0x81) that
  EffectManager::DrawRecord builds; Init/Reset clear only the first 0x80 (rep stosd 0x80280 dwords), so they spell the size
  as sizeof(EffectLight) * EFFECT_LIGHT_COUNT. The old globals DAT_11aea3f8/DAT_11aeabfc are light 0x80 fields
  (pointCount, points[RIBBON_JITTER_BASE + i]). Resizing a shared array changes every sizeof() of it in matched code.

## Linkage and EH frames (0x1011d810, batch 373)
An `extern "C"` function built here under /GX got no EH frame (no `push -1 / handler / fs:[0]` prologue and no
`mov [esp+N], state` writes around temporaries with destructors). When the original has that prologue, give the
function C++ linkage and map its mangled name in obj_symbols.tsv (in-game frame: `?FUN_1011d810@@YAHXZ`). Check the
other huge drafts (Bs00x_Update, DrawLit, RunScriptFrames) for the same gap.

## Zero register (cl 13.00, batch 382 experiments)
- cl 13.00 keeps 0 in a callee-saved register (ebx/edi/esi) only when zero is used on both sides of a call, about
  6-7 counted uses: stores of 0, `push 0`, and compares of a memory operand with 0. Ten zero stores in one call-free
  block stay immediates; compares of a value already in a register (`f(x) == 0`) do not count.
- With the register present, `x == 0` becomes `cmp reg,zreg` only when the compared value is live afterwards (a
  named local read later, a parameter, a value used in the else arm or returned); a dead temporary stays `test`.
- So an original `cmp eax,ebx` on a dead value points to a second use we have not reconstructed; ours hoisting a
  zero the original lacks means too many zero uses across a call. Tests: scratchpad w382z (z1..z8.cpp).

## Zero register: `cmp reg,zreg` needs a later use (batch 391)
- Once the zero register exists, `x == 0` on a dead call result is `test eax,eax`. It becomes `cmp eax,zreg` when
  the value is used again on a path after the compare, including uses that fold to a constant: cl knows `x == 0`
  inside the taken arm, so `if (r == 0) { ...; return r; }` compiles `return r` as `xor eax,eax` but still counts r
  as live (cmp); without the return it is test. An `else` arm that reads r counts too.
- RenderTarget_Probe matched this way: `int updated = ...UpdateImage(0); if (updated == 0) { ...; return updated; }`
  (the failure arms return the failed result).
- Do not invent a redundant use (`flag = (found == 0)` inside an arm where it is known true) to get the cmp; that is
  steering. Look for a real use: the result returned, stored or passed on.

## Vec4 is block-copyable; 0x101acc20 belongs to a second type (batch 383)
- Renaming Vec4::Copy (0x101acc20) to a user-declared `void Vec4::operator=(const Vec4 &)` (the original returns w
  in eax, not this) keeps CharSlot::operator= and FUN_1003e710, but every struct holding Vec4 members then copies
  member by member through the operator instead of rep movsd: Node::Clone (`*saved = *source->saved`, NodeSaved
  with Vec4 fields) and MeshData::UploadBones lose their matches.
- So the original Vec4 has no user-declared operator= (trivially copyable), while CharSlot's position has a type
  whose operator= is 0x101acc20: ParamVector in include/char_slot.h is most likely a real second original type.
  Keep it; do not merge it into Vec4. The rename was reverted (script and notes: scratchpad w383v).

## Stack-slot order of locals (cl 13.00, batches 381-384)
- cl 13.00 orders frame slots by reference count; locals with equal counts go later-declared = lower address.
  Many walls whose code matches but whose `[esp+..]` offsets differ are this (tools/sbs.py normalises offsets and
  hides them; scratchpad w381d/strict.py keeps them). Levers that worked: a local of its own instead of reusing one
  (Npc_RideBehindMarker), declaration order when counts are equal. When the original needs a reference-count order
  no plausible source gives, record it and move on.

## SIB base/index order (cl 13.00, batch 391 experiments)
- The source order of base and index is discarded: `p[i]`, `i[p]`, `*(p + i)`, `*(i + p)` and an inline accessor give
  the same `[eax+esi+N]`. Pointer vs array, signed vs unsigned index, local vs global base, member offset, loop
  direction and first use change nothing on their own.
- The order follows the function-wide register allocation: three identical haze loops in Menu_DrawScene come out
  `[eax+esi]`, `[eax+esi]`, `[esi+eax]`; the same block alone in a function gives `[esi+eax]` three times, and cutting
  unrelated earlier code changes the pattern.
- So a diff that is only a swapped SIB pair (same registers, same length) is register/schedule residue. Do not use
  `i[p]`, yoda forms or fake temps for it; only a closer whole-function shape (variables shared or split as in the
  original) can move it. Walls: DrawQuad 0x1014c080, BuildMesh 0x101a82d0, Menu_DrawScene 0x10022830.

## Stack-slot sharing is lifetime based; literal float arguments are temporaries (batch 392)
- Slot groups, not single slots: a dead local's slot is reused by later locals and temporaries with a disjoint
  lifetime (Enemy_StarVolley: dy, the atan2 result temp, the reused turn and motion all sit in one slot in the original).
  Declaration position (function top, block top, inline) of such locals changes nothing (verified: byte-identical
  objects), so "declare later/earlier" is useless for them; only reference counts and lifetimes decide.
- Which group a new local joins: the lowest group whose occupant is dead at the new local's definition. `motion = cond ? 0 : 2`
  stores the 0 before the `fcomp` that reads the compared float, yet cl still shares the compared float's slot
  (AimedShots/StarVolley baseline). Rewriting it `int motion = 0; if (!(x > c)) motion = 2;` changes registers
  (edi as zero) and the frame, so it is not a free spelling.
- Game::MoveCursor (0x10009050) A/B: `float speed; ... speed = 160.0f; ... step.Copy(step * speed);` gives the speed its own slot
  (frame 0x28, 269 diff lines). Writing the literal in each branch, `step.Copy(step * 160.0f);`, makes the float argument a
  compiler temporary: it lands in the slot of the dead `distance`/int-to-float temporaries (frame 0x24 = original), pushes
  and the const store sit in each branch before the jump to the shared tail, as the original. 269 -> 5 diff lines.
  Rule of thumb: an original with `push &tmp` and `mov [tmp], const` inside each branch and a shared call after the
  label is a literal argument per branch, not a named variable. Named block-scope floats compile to the same code.
- /Od (src_od) frame layout is not declaration order either: Names_Expand puts `best` and `matches` low whatever the
  declaration order, and of two scalars (p, found) the later-declared one gets the higher address (-4); the original has
  p lowest although it has fewer references than best, so /Od ordering is not plain reference count.
- The compared `dx`/`dy` pair of an inline atan2 with float parameters comes out mirrored (first-computed in the low slot)
  when written through an `Atan2(float y, float x)` helper versus named locals (first-computed in the high slot, as the
  original AimedShots): named dy then dx matches the original's dy/dx slots; the helper form does not.

## Inline sites, cross-jumped tails, /GS cookies (helper DLLs, batches 399-401)

- **Inline expansion is per call site, by static hotness.** With /O2 /Ob1, cl 13.00 expands an `inline` helper only
  at call sites it rates hot; the rest stay calls. Seven straight-line `GetBit()` calls were all calls, the same seven
  in a loop all expanded. The loop form changes the rating: `for (;;)` rates sites hotter than `while (true)` /
  `while (1)` (Packs DecodeChunk: `while (true)` gives the original's 3 expansions, `for (;;)` gives 4). Caller size
  and definition order (forward declaration, later definition) made no difference. A helper the original never
  expands (PutOneBit) is simply not marked `inline`; marking it changes how its callers schedule around the call.
- **Duplicated tails are cross-jumped.** Writing the same tail in each branch (free + clear + return) lets the
  compiler merge them into one block shared by a later branch (sound3d WaveStream::Close). Writing the tail once
  after an if/else gives a different layout. Which copy survives is not under source control (APP ImeDraw).
- **/GS cookie means a char array of 8 bytes or more.** Arrays of 4 chars or of single-char structs get no cookie.
- **Plain `inline` is not always expanded in big callers;** `__forceinline` is (sound3d MmioFile::Seek). A constructor
  declared `throw()` is not inlined; an in-class definition without it is.
- **Locals live where their scope says.** `for (int y = 0; ...)` instead of a function-scope `int y` changes the
  register choice (APP Screenshot_ReadBackBuffer); declaring a block-local in each block that uses it lets two
  values share one stack slot (Packs MMV3). Dead argument slots are reused last-freed-first (Packs DequantizeBand).
- **A loop the call count proves.** A two-pass `for` stays a loop (one call site) where unrolled calls give two
  (APP Map_Unload: 24 calls vs 25); BMPPack's original even keeps a one-pass loop (`inc; cmp 1; jl`).
- **Macros, not `const float`, for literal operands.** A `const float` object makes cl load the constant first and
  negate at run time; a macro literal gives `fld var; fmul [literal]` and a literal negative (sound3d Update3DPan).
- **Temp registers follow live ranges, so store order matters.** Values stored twice get their register from how long
  they stay live; interleaving the stores as the original did fixed an eax/ecx/edx rotation (APP Render_FillRect).
- **Use the CRT's own inlines.** VC7 math.h `sinf` (an inline over `sin`) gives the original's double store/reload;
  a hand-written `(float)sin(x)` wrapper does not (APP Region_WaveVertex).
- **/Od stack slots follow local names.** In /Od code (sound3d src_od) the slot order comes from the locals'
  names (hash order), not only declaration order; colliding names keep declaration order (first declared = higher
  address). Unused declared locals still take 4 bytes.
- **Write the tail in every branch** (again): Switch_Hold, Text_Substitute, Mp3Stream::Read and OggStream::Read all
  matched once each branch ended with its own copy of the shared statements; an inverted test (`== 0`) also moves
  which arm the compiler places out of line.
- **SIB order across whole loops (D3 study, Menu_DrawScene 0x10022830 / DrawQuad 0x1014c080).** In the originals the operand loaded (defined) last is written first in `[a+b]`: DrawQuad sites `[edx+ebp]`, `[eax+ecx]`, `[ecx+ebx]`, `[edx+ebx]`, `[ecx+eax]` and the three haze loops `[esi+eax]` (esi zeroed after the pointer load) all follow it; ours follows it too except at speculars[i].y and in haze loops 1-2. A/B on the haze loops: dropping any one of the three identical loops gives `[eax+esi]` for the rest, a fourth copy gives `[esi+eax]` for all four, any function-level `int region;` shared by the loops (or declared at the top) gives `[eax+esi]` for all, removing unrelated top-level chunks flips single loops; unreferenced extern declarations and one referenced global before the function change nothing. A standalone loop copy (1-5 loops, struct strides 0x40/0x44, method call with 9 arguments, zero stores, shared or own counters) is always `[esi+eax]`. So the order is register-allocation state of the whole function; there is no spelling at the site.
- **A named local that was a compiler temporary swaps spill slots; so does a function-scope address-taken local** (batch D2, 2026-11-27). (1) Node::ApplyCommandText 0x101a3000: `float degrees = (float)atof(word); limit = degrees * PI / 180` in the six iklim blocks claimed a spill-slot group first and swapped the two slots of every other spilled value (frames / byte-offset induction variable / setanitb mode / the two loop counters: 15 bytes off). Writing `limit = (float)atof(word) * PI / 180` (same `fstp/fld` pair through the cast temporary) matched. A/B: deleting the iklim blocks, or keeping one with the named local, shows the same flip, so a wall of consistently swapped slots may be a named local the original had as an unnamed temporary (cast or call result). (2) Node::ScanChunks 0x101a4a60: `int plugSize;` declared at function top and read through `file->Read(&plugSize, ...)` made cl store `node->plugs[g] = alloc(plugSize, ...)` right after the call (`add esp,8`, store, reload plugSize); declaring `int plugSize;` (and plugCount) in the block that reads it gives the original order (reload, `add esp,8`, pushes, store just before the Read call). Each of the two sites flips alone (30 -> 15 -> 0 diff lines); a small toy did not reproduce it, so treat it as empirical: declare address-taken scratch ints where they are read.

## Turn angle is its own local, not a reused dx/dy (enemy_barrage.cpp, D1 batch)
- Enemy_StarVolley matched once `dy = target - heading; dy = fabs(dy); motion = dy > 1 degree ? 0 : 2` became
  `float turn = target - heading; motion = (float)fabs(turn) > 1 degree ? 0 : 2`. Reusing dx or dy for the turn keeps
  that variable live across the atan2 result, so the compiler temporary lands in the other coordinate's slot and
  motion shares the wrong group. With a separate `turn` the groups come out as the original's: {x-diff, atan2
  temporary, turn} and {y-diff, motion} (AimedShots now has these groups right too; only its two spill slots stay
  swapped).
- The inline `(float)atan2((double)dx, (double)dy)` pattern in the stalk/hover siblings (dash slash, hover call
  strike) stores the y-diff first, then the x-diff, passes both as doubles and puts the result in a float temporary
  that shares the x-diff's slot. A named variable that receives the result (`delta = (float)atan2(..)`) ties the
  result to that variable's slot instead.
- Slot ordering is not plain reference counts: three variables with four references each (int restart, float speed,
  float delta) come out in an order no declaration order changes, and deleting one reference elsewhere can flip two
  spill slots (AimedShots). Treat equal-count slot order as unexplained.

## Early-return clamps and inlined temporaries (Packs DecodeBand, round H11)
- DecodeBand matched with two edits. `dy = blockY + g_blockScanY[i]` was written out at both of its uses instead
  of being a named local; the named local was what swapped the i and blockY slots. The inlined
  ProbabilityFromScale clamp also became `if (p > MAX) return MAX; return p;` instead of `if (p > MAX) p = MAX;`.
  With the assignment form the compiler reloads the spilled scan index after the clamp; with the early return it
  reloads right after the division, as the original does. A ternary in either direction behaves like the
  assignment. Both edits were needed (each alone left 23-24 diffs). The same early-return change did nothing for
  ToRgbBytes' clamp helpers.
- QuantiseBand reuses its dead `scale` parameter for the divisor (`scale *= QUANT_DIVISOR_PER_SCALE`), which
  puts the spill in the argument slot as in the original. That is a partial gain only.
- Round 11's sweep of single-use named cast/call locals over all APP DIFF functions found no further exact
  matches. The rule closes a slot wall only when the named local is the sole cause.

## Single-use ftol values sink past calls (minigame HUDs, round 12)
- cl 13.00 moves a value that is used once (named local, accumulator, inline helper result or plain expression)
  to just before its use, past any call in between. The minigame HUDs compute HalfWidth before the pop draw and keep it
  in ebx, which happens only when the value has a second use: the original writes `RIGHT - halfWidth - width` in both
  the draw and its glow copy. That took DrawHud and DrawHudTwoScores from about 80 diff lines to 8. What is left is
  the eax/ecx choice for the first _itoa call.
- `__forceinline` was needed for CopyString in sound3d _IPlay: plain `inline` expanded it at three queue writers
  but left _IPlay's copy as a call.
- sound3d's inventory had _IPlay (0x10009ad0) merged into _IPlayFadeB, so it is listed in module.json extra_functions.

## Scratch registers: rotation for temporaries, eax first for cross-block values (minigame HUDs, lane C2)
- cl 13.00 hands out eax/ecx/edx to a block's temporaries in turn: each one gets the register after the one allocated
  last, and the turn carries on from the code before (a forced `this` in ecx does not count). Call arguments are
  allocated right to left, so `_itoa(global, buffer, 10)` gets the `lea` of the buffer first and the global's load
  second: buffer in register r, value in r+1, the next temporary in r+2. Toy tests over 120 different lead-ins never
  gave anything else.
- A value that is live across a block boundary is allocated before the block's temporaries and takes eax when it is
  free. The temporaries then skip eax. The minigame HUDs' first `_itoa` has the value in eax and the buffer in the
  next register in turn (eax/ecx/edx in both DrawHud and DrawTimerHud, even though their lead-ins differ). So in the
  original that score is a cross-block value. Proof: `int score = DAT_10c65060; for (int once = 0; once < 1; once++)
  _itoa(score, ...)` makes DrawHud, DrawHudTwoScores and DrawTimerHud byte-identical. DrawHudMinuteTimer needs its
  second score done the same way, which leaves 8 stack-slot lines. That loop is a fakematch and is not used.
- These also create the boundary, but none of them reads as the original: a ternary with identical arms,
  `if (s >= 0 || s < 0)`, an unsigned `if (score >= 0)` around the whole score block, and loops that run once
  (`for`, `while (n--)`). These do not create it: a named local, a local defined further up, `register`/`const`, an
  inline helper (cl substitutes plain arguments), `if (1)`, `do {} while (0)`, `for (;;) {... break;}`, a goto to
  the next line, a struct member, a pointer or a reference to the global.
- The banner half sizes (`halfW, halfH, glowHalfW, glowHalfH`, plus `fade` in the timer HUDs) are declared once at
  the top of the function, C style. As per-branch locals, glowHalfH's spill shared the `step`/`width` slot instead of
  the cast temporaries' slot.

## Two tests of one flag, effect aim callback (lane E2)
- ListBank::LoadText 0x100fb6d0 matched once the line-end test and the blanking were two separate ifs on `inComment`
  (`if (inComment == 1) { if (c == '\r' || c == '\n') inComment = 0; }` then `if (inComment == 1) { blank }`). cl 13.00
  always lays out `if (a || b) A else B` with B first and A (the short block) at the end, whatever the spelling (toys:
  plain, `&&` inverted, switch, do/while(0)+break, continue, return); the original's `je A; jne B; A: ...; jmp join; B:`
  is the layout of `if (a || b) A;` with B as the next statement. The second `cmp edi, 1` disappears because the compiler
  threads the known value of inComment (the same threading makes the comment start jump past the first test).
- The host aim callback 0x10010040 (EffectOptions typed: m_0014 = locked slot, m_0030 = Vec4 out, m_000e = list) and the
  map root's draw callback 0x1000c620 (slots 0x5c..0x7b near the shadow position) matched at the first attempt. A
  `for (slot = 0x3a; slot < 0x7c; ...)` over DAT_1021f3c0[slot] is compiled with a rebased induction variable
  ([esi + 0x1021f3fa], compare on esi + 0x3a): the original really indexes by slot.
- MotionList::InsertByName stays at 41 bytes: the inlined Insert's fail block survives as the *last* copy in the original
  (`jl FAIL; cmp 0x7f; jle OK; FAIL: ...`), the standalone Insert 0x101ad550 only matches with the two separate ifs.

## Stacked case labels vs one body per label (round 15, enemy_voice / char_kind_select)
- When several case labels share one body (`case 3: case 7: ...`), cl 13.00 builds a byte-indexed table and a
  median-pivot tree. Where the original has direct jump tables and cross-jumped tails, it wrote one body per
  label, with the bodies in the original's address order. cl then merges the identical tails itself. This took
  enemy_voice from 32% to 46% and char_kind_select from 44% to 55% fuzzy.

## Sequential tests keep a redundant re-test; which tail copy cl keeps (lane F2)
- Scene_Reset's slot 16 kind (`if (map > 99) { WATCHER or FOLLOWER } else if (kind != FOLLOWER) kind = FOLLOWER`) matched its
  block once written as two statements: `if (map > 99) {...}` then `if (kind != FOLLOWER && map < 100) kind = FOLLOWER;`.
  The original keeps `cmp edx,0x64; jge` after the kind test: cl threads a known-false test (map <= 99 skips the first
  `if`, the follower store jumps to the end) but not a known-true one, so the second test of the map survives on the
  WATCHER and the map < 100 paths. When an original has a re-test no else-if spelling produces, look for two sequential
  ifs whose second condition repeats the first.
- Map_ShowEquipment, Ime_DrawComposition and Enemy_StrafeAndBurst all show the same layout difference: the original
  keeps the *later* copy of a cross-jumped tail (earlier arms jump forward into it), ours keeps the first. Toys: a lone
  if / else-if pair followed by `return 0` (or by nothing) keeps the later copy; the same pair followed by further
  statements, or with a third arm, keeps the first. Neither block-scoped temporaries, a switch, flag locals nor test
  inversion changed which copy survives in the real functions; treat it as not under source control (see also the
  ImeDraw note above).

- F1 sweep (round 16): the median pivot of a switch tree counts every label cl keeps. GameWindow::WindowProc matched once a second
  keyboard label (WM_KEYUP, body `if (wParam == VK_ESCAPE) break; break;` like WM_KEYDOWN) moved the first pivot from 0x10f to 0x10e;
  a label whose body is a plain `break` is dropped by cl and does not count. Char_UpdateByKind shows the same (original pivots at
  0x27 because labels 6 and 9 are kept). Merged identical return blocks: the survivor and the register style (eax movzx / ecx / edx
  rotation) of each block decide what cl merges (Keyboard_IsButtonDown). `ImmGetDefaultIMEWnd(window)` as a local before
  SendMessageA reproduces the original call-before-push order. All remaining switch-structure mismatches are in drafts that miss
  20-45% of their bytes (one body per label is exactly the missing code there).

## Table-element pointer locals force extra stores (Char_Drifter, lane G3)
- Char_Drifter matched once the swing phase was written as `DAT_10255160[index][1]` everywhere and the wrap as
  `while (DAT_10255160[index][1] > LIMIT) DAT_10255160[index][1] -= LIMIT;`. With `float *phase = &DAT[index][1]` and
  `if (*phase > LIMIT) do *phase -= LIMIT; while (...)` cl 13.00 stores the new value through a temporary on every
  pass (fstp/mov/fld/mov) and computes the pointer as mov/shl/add; with the table element written out it keeps the value
  in st0 in the loop, stores once, and folds the address into `lea esi,[edi+table+4]`. Try dropping a pointer local
  that points into a global table before reaching for other levers, and prefer `while` to `if + do/while`.
- Not closed (rotation or layout, see open.tsv): Route_FollowGates (declaring `result` right after `x` moves its zero
  store as in the original but rotates route/point/parameter into other registers), CompileStatement (the original keeps
  two DeclareFromText copies, a shared funcdef block and the call block last; if/else-if and early-return spellings all
  put the call block after the string test), Npc_StandOnGround (the original keeps a separate `lea eax` state address).
- J1 sweep (all APP.dll functions at 70-99.9 % with a table-element pointer local, and the reverse spelling): the lever
  applies only where the pointer changes what cl keeps in st0 across a loop store (Char_Drifter). Everywhere else
  dropping or adding the pointer gave byte-identical or worse code: record loops (`MessageText *m = &T[i]`, `CharLink *link`,
  `EffectLight *light`, `MapRegion` per-loop pointers, route-point and route-row pointers) fold to the same
  `[base+index+offset]` addressing whichever way they are spelled, and a pointer that is original (Regions_Update, the
  MarkKilled event walk, DrawQuad-style record loops) costs 100-500 bytes of diff when removed or generalised.
  Do not retry it on those walls; their residue is register choice or stack-slot order.

## Callee-saved register choice: priority, block weights, pre-cleanup CFG (lane K1)
Toys in the scratchpad `k1/t/` (harness `k1/tc.py`; note: Python's subprocess finds `cl` on the *parent's* PATH, which
here is VC6's `E:\Microsoft Visual Studio\VC98\bin\cl.exe`; call `...\Vc7\bin\cl.exe` by full path. VC6 gave the same
answers for every toy below, so its allocator is the same family).
- **Assignment.** Each live range (web, not variable: a local reused for two jobs is two webs; CSE temporaries and
  strength-reduced induction pointers are webs of their own) gets a priority; webs are coloured in priority order and
  take the first register no interfering, already-coloured web holds, in the order **esi, edi, ebx, ebp** (scratch
  registers first when the web crosses no call: InsertByName keeps i in ecx). The push order is always ebx, ebp, esi,
  edi whatever the roles. So "ebx/ebp swapped" means the third and fourth webs swapped places in the priority list,
  "esi/edi swapped" the first two; a swap can also skip a register (raising index in Npc_RideAlarm by three uses moved it
  from ebp straight to edi, past the ebx web).
- **Priority** = weighted count of the web's references after CSE (repeated source expressions that CSE merges count
  once; a parameter's incoming load does not count, a local's definition does). Declaration order, names and live-range
  length inside one block do not matter. **Ties** go to the web that appears first in the IL (a local at its definition,
  a parameter at its first use).
- **Block weights** (one reference in the entry block = 1; measured with a reference variable, `k1/t/wmeasure.py`):
  then-arm of an `if` 1/3 (1/2 when the arm makes no call), else-arm 1/3, nested then 1/4, `&&`/`||` body 1/4, switch
  case 1/4; the code *after* an if/else or a loop is not back at 1: 2/3 after one if (1/2 after two or three, 0.4 after a
  `for`); loop bodies about 1.4 (`while`/`do`), 1.6-1.7 for two nested loops. A web that is live but not referenced in
  more blocks loses a little too (a short entry-only web beats a long one with the same weighted count).
- **The weights are taken on the flow graph before the post-allocation clean-ups.** cl duplicates return tails,
  cross-jumps identical tails (if/else arms ending in the same call, repeated `point++`, copies of a block ending in
  `return`), and threads the jumps of an inlined function's returns *after* allocating. So two sources with
  byte-identical final code can allocate differently, and a register swap in otherwise identical code is often a
  source-shape difference the final code no longer shows. Toy: an `if/else if` chain whose k arms each end in `f(a)`
  (cross-jumped into one `push edi; call f`) gives a its esi once k reaches 6, i.e. each arm's copy counts.
- Levers that matched (look for these first when only callee-saved roles differ):
  - **A redundant early return that repeats the function's tail.** Npc_RideAlarm 0x100b4930: `...; DAT_10210b30[index] = 0;
    return 0;` inside the alarm block repeated the final two lines; dropping it (the else-if chain falls through to the same
    tail) gives index ebx and the loop counter ebp; cl still emits two epilogues, as the original.
  - **An inline function with several returns vs. its body written out.** MotionList::InsertByName 0x101ad5c0: the
    __forceinline Insert call left i and the name pointer swapped (and the fail block in the wrong place); Insert's body
    written out in InsertByName (same statements, the standalone Insert stays) is byte-identical.
  - **Operand order of `||`/`&&`** moves a test into a block with a different weight: Npc_GreetWhenNear 0x100b5550 gets the
    original's index/offset registers with `index < 0x3a || cameraSquared < ...` (but then the compare order differs from
    the original, so it is not the answer; the margin there is under one 1/3-weight use).
- Limits: the exact weights depend on the block shape in ways not fully measured (a then-arm storing 0 vs 1 measured
  differently once), so predict only the direction, then test spellings. Things that did nothing in these walls: helper
  bodies made single-exit or turned into macros (QuantiseBand), switch instead of an else-if chain (changes the code),
  splitting `&&` into nested ifs, inverting `if (x) a; else b;`, local vs inline expression, ternary vs if/else call.
  The per-function probe (`if (global) { call(var); }` repeated n times at the top, compiled as a scratch copy) measures
  how far a web is from flipping; use it to tell a near tie (look for a shape difference) from a large gap (look for
  missing or extra references).

## Per-branch tails, macro clamps, MFC AtlThrow (sound3d, round H16)
- The out-of-line MmioFile::Seek copy matched once each branch added the offset to its own base
  (`mmioSeek(h, base + offset, 0)` and `mmioSeek(h, base + size + offset, 2)`). cl merges the common tail and the
  target lands in edx. A shared `target` assigned per branch is a cross-block value and always took eax.
- Update3DPan matched with the clamp as one expression, `(LONG)min(max(-FULL, pan * SCALE), FULL)`. The named
  scaled and clamped locals let cl fold the second evaluation of max() that the original keeps.
- AtlThrow in sound3d is MFC's version (it throws the MFC memory and OLE exceptions). Including <afx.h> before
  <atlbase.h> produces it.

## Register-rule levers found in round 20 (L1, H17)
- A named local holding a call result can outrank an induction web. AntiTamper_Check matched when
  `int noise = rand(); table[rand() % 16] = noise;` became `table[rand() % 16] = rand();`. Both compile to the same
  call order. The named local counts a definition plus a use; the expression is a lower-priority CSE temp.
- sound3d _GetParam matched once the `slot` local became the expression written at each use (a macro); the local
  had outranked `kind`. Its switch defaults lost their `return 0`: an unknown pair now leaves the control id at
  its 'none' value and one check after the switch returns 0. With a return in every default, cl kept the last
  copy of the return-0 epilogue.
- _SetParam: a `||` guard split into two `if (...) return 0;` tests (271 to 13 bytes), then one store moved.

## Running pointers vs index expressions (round 21)

cl 13.00 merges a user-written running pointer (`p++` walking a row) with the loop induction variable and rebases it, giving biased displacements the original does not have. Writing the access as an int offset or index expression (`src + rowOffset`, `words[wordIndex++]`, `rowStart + x`) reproduces the original's unbiased code (Packs EncodeJpegRgb, SaveJpeg, BMPUnpack matched; BandStatistics 1186 -> 711 diffs).

Related (ListBank::FindVariable): when a count is spilled only after a loop in the original, keep the loop index in its own variable and assign `count = i` after the loop; a count used as the loop variable is spilled at its initialisation too.

Operand order of `fmul` between two plain locals is not under source control: cl loads the plain local defined first (FieldHud_Draw residue). A value loaded into eax vs ecx before a `this` call: cl prefers ecx for a pointer later passed as this (Event_RunTrigger residue).

## Inline bodies a unit never saw (round 22)

Game::TestScriptFlag (0x100022b0) is expanded inline by about 30 units but called out of line at every site by Bs004, Bs005 and Enemy_UpdateFighter: their original units never saw the body. With the body visible, cl 13.00 expands constant-argument sites and calls only non-constant ones. The body now lives in `game_script_flag.h` (out-of-class `inline`), included only by the units that expand it; `game.h` keeps the plain declaration. Check per-unit call counts of small accessors before assuming an inline set.

Vec4 passed by value from a returned temporary (`GetTranslation()`): where the original's argument copy reads a temp slot, a named block-local Vec4 reproduces it (Bs005 ending burst, fighter defeat block).

## Engine math library counted (round 23)

triage.py still stopped at 0x101b0000 while gimg.py's inventory (and build_all, gen_queue, todo) run to 0x101b2000, so the engine's own matrix/vector library at 0x101b0240-0x101b1fxx (IdentityMatrix, Perspective, Rotation X/Y/Z, DecomposeMatrix, DirectionMatrix, Matrix4::operator*, ...) was never in the report. triage.py now takes GAME_START/GAME_END from gimg; the report grows from 1462 to 1487 functions. 17 of them match (decomp/src/matrix_build.cpp, vec_math.cpp). Open there: Vec3 Normalized (frame 4 bytes larger), RotationMatrix, InverseMatrix, LookAt, KeyTrack::Sample, heading methods.

## Inventory audit: game code ends at 0x101b28e0 (round 23)

Game code of APP.dll runs to 0x101b28df; the CRT starts at 0x101b28e0 (a sin/cos wrapper Ghidra missed), correcting the older 0x101b0000/0x101b2000 boundary above. gimg.GAME_END is the single source; build_all, gen_queue, todo and triage read it. The audit (inventory vs Ghidra vs call/pointer targets) also found two pointer-only functions hidden inside a neighbour's Ghidra extent: the qsort item comparator 10017a60 and the event hook 10091e10 (DAT_11b044fc), which shrinks DrillClaws_Update 1008fea0 to its real 8040 bytes. sound3d gained three jump thunks (10001270, 10001380, 1000a390). The sound3d block 0x1000a8a0-0x10018fe0 is a statically linked /Od MP3 decoder (third party, not counted); 136 compiler init/exit stubs and 1203 unwind funclets at the end of APP's .text are not counted either. Report 1487 -> 1514 functions.

GameFile::Open returns int (1/0), not FILE*. The engine library 0x101b2000-0x101b28df (allocator, engine init, file buffers, movie wrappers, Packs_Load, GameFile methods, UnusedSlot) is in engine_library.cpp and game_file.cpp.

Vec3_Normalized: an early `return *v` in the zero branch gives the original frame. InverseMatrix/LookAt: the original keeps a pointer in edx across `call IdentityMatrix` (cl knew the callee leaves edx alone); no source lever found yet.

## The math library is one unit: edx across IdentityMatrix, call-result temporaries (lane P3)

The engine math library (Vec4/KeyBank/Matrix4 code from 0x101ac200 to the builders at 0x101b1fxx) was one translation unit. Two codegen facts that looked like walls come from callee bodies the compiler saw earlier in that unit:
- InverseMatrix/LookAt keep the hidden result pointer in edx across `call IdentityMatrix` because IdentityMatrix calls the Matrix4 constructor (0x101ae770, an eax/ecx leaf) and cl knew its body; with only a declaration it assumes the usual clobber and picks esi. Defining the constructor (and operator*) ahead of the builders reproduced the edx.
- MatrixBlend (frame 0x20 bigger) and LookAt (frame 0x20 bigger) get separate stack slots for the Vec4 call-result temporaries only when the callees (Vec4(), Copy, GetTranslation, QuatFromMatrix, KeyBank constructor...) are defined earlier in the unit. LookAt additionally needs Vec3_Length (0x101ae890) defined before Vec3_Normalized: that is what gives Vec3_Normalized a known register set and removes the extra temporaries. DecomposeMatrix needs Vec4::Normalize (vec_math.cpp in the old split) in the same unit.
The functions therefore live at the end of vec4.cpp (matrix_build.cpp is a stub). A separate file cannot reproduce them; before splitting this unit again, check the matches of InverseMatrix/LookAt/MatrixBlend/DecomposeMatrix.

Source details (P3): InverseMatrix compares the determinant with the double 0.0 (`determinant != 0.0`), uses `float magnitude = ratio < 0.0f ? -ratio : ratio` (a separate variable gives the original's copy through eax and the shared slot) and `!(magnitude < LIMIT)` (the NaN-passing test the original's `test ah,5` encodes; `ratio >= LIMIT` and `ratio > LIMIT` give `test ah,1` / `0x41`). LookAt is `Matrix4 LookAt(Vec4 eye, Vec4 target, const Vec4 *up, float roll)`: y and z of both points are swapped through a temporary (the target's swap stores are dead, so only its temporary survives as a spill slot), the basis is forward = normalised(target - eye), right = up x forward, up' = forward x right, the rotation block holds the basis in its columns (stores in column-major order), the translation row is -(axis . eye), the result is multiplied with a y/z swap matrix (`Matrix4(ZeroMatrix())` plus _11, _23, _32, _44 = 1) and with RotationZ(-roll) when roll != 0. Still open in this lane: InverseMatrix 53 diffs and RotationMatrix 255 diffs (copy-out setup `lea esi/mov edi,eax` scheduled earlier or later than the original, depending on the function).

## Round 25 findings

- The same-unit callee lever (callees compiled earlier in the unit lend their register use and call-result slots) applies to the math library only; outside it no APP near-miss has a nearby leaf callee in the same original unit (Q1 tried ~20 pairs).
- Implicit destructors are emitted where a global of the type is defined: GameWindow's (1013e6c0, a tail jmp to RenderWindow's out-of-line destructor) appears once `GameWindow DAT_10f65698;` is defined in window_create.cpp; sound3d SoundChannel's likewise.
- Script_LibraryBuiltin (10005a70): the kana fold tables are string-literal initialisers (`char katakana[0x60][4] = {".."}`); each entry compiles to a word+byte copy from pooled .rdata literals plus a zero byte. `_max/_min` copy the winning argument's bits through one ternary on `.i`.
- KeyTrack samplers: a second `if (!linear)` test after the linear block keeps the flag bit as a real value (shr/and before the hold test). Walls: which identical tail copy survives, i-1-1 folded to i-2.
- Declarations: one `extern "C"` declaration per APP function now lives in address-range headers `app_calls_10xx.h` (signature from the definition or the callers' bytes) unless a module header owns it; wrong signatures there changed caller code (field_update, QueueDraw improved). Documented exceptions keep local declarations (soundarc LPARAM thunks, Vec4-by-reference callers of FUN_100016c0 and siblings, npc_greet's own Vec4 view).

## Round 26 findings

- Code derived from library sample code matches in the sample's own control structure: sound3d OggStream::StartDecoder and RewindDecoder follow libvorbis's decoder example (three nested `while (headerPackets < 2)` loops, the outer one with its read-more-data body removed), which explains the un-folded entry test and the two epilogues. Packs ExecPack: `while (left != 0) { left--; ...; if (cancelled) break; }` instead of a pre-test plus do/while (30% -> 91%).
- In the helper DLLs address order is the linker's reference order, not source order, so the same-unit callee lever does not apply there.
- Objects the original constructs but never reads: when its bytes show their constructor/destructor calls and EH states, they were in the original source; write them as plain locals with a comment citing the evidence. Never add one the bytes do not show.
- Large drafts are measured by call-sequence similarity (difflib over the call order, callees resolved by address; tool in lane scratch r1/callseq.py): Script_ValueCommand 0.86 -> 0.99, Map18_UpdateFootballGame 0.85 -> 0.95 (413 calls = original), Field_Update 0.84 -> 0.96. LoadTexture is expanded inline only for first-frame literal names in Field_Update.

## Constants in registers (round 28)

Toys in the scratchpad `s3/t/` (generators `s3/g1.py`..`g11.py`, summariser `s3/tz.py`: per function the callee-saved
pushes, the registers loaded with a constant, their uses, the immediates left). cl 13.00, the project flags.

- **One web per constant.** Every use of a constant in a function forms one candidate web (0, 1 and 8 behave alike).
  If the web is not worth a register, every use stays an immediate; cl does not fall back to a scratch register for
  the uses before the call (2 stores, call, 1 store: all immediates). A web can be split later like any other web: a
  higher-priority web takes its register in a region and the constant is rematerialised after it (`xor esi,esi` after
  a loop that used esi as its pointer).
- **What counts as a use:** an immediate in an instruction that also has a memory displacement: `mov [global],0`,
  `mov [reg+disp],0`, stack stores `mov [esp+x],0` (struct locals), `cmp [mem],1`; also a variable initialised to the
  constant that survives as a variable (`int result = 0` returned or changed later, a loop counter `i = 0` or `i = 1`).
  Not counted: `push 0`/`push 1` (no displacement; ten of them never make a register), a store to `[reg]` with no
  displacement (`p->first = 0` at offset 0), `return 0`, a variable that stays constant (it is propagated away), a bool
  flag. **Compares with 0 never count**: without the register cl rewrites `mem == 0` as `mov eax,[mem]; test eax,eax`,
  with it as `cmp [mem],zreg`. Compares with any other constant do count.
- **Threshold** (uses, stores of the same kind, g3/g10):

  | uses | no call in the function | uses on both sides of a call |
  |---|---|---|
  | 2 | scratch register (`xor eax,eax`) | immediates |
  | 3 | scratch | immediates; register when a plain `if` lies between uses (see below) |
  | 4 | scratch | callee-saved register |

  Block weights do not change the count (stores in then/else arms, switch cases and loops count 1 each). Observed but
  not explained: an `if` whose join is followed by another use lowers the callee-saved threshold to 3 (g9 `plainif`
  mid); the same `if` after the last use does nothing. A callee-saved register already paid for by another constant
  web that does not overlap is shared: 3 zero stores followed by two stores of 5 put both constants in esi (g9 `rcmp`).
- **Priority against variable webs** (g11, g12): a constant web counts about half its uses. A pointer or int variable
  with r references (its definition included, the incoming parameter load not) keeps the first register until the
  constant has 2r+1 uses; at 2r the variable wins (ties to the variable). So the zero register usually lands in edi,
  ebx or ebp after the busy variables, and it moves up only with many zero stores.
- **Reuse of a register that holds the constant.** A non-zero constant stored next to a variable initialised to the
  same value reuses the variable's register (`total = 8; s.b = 8` -> `mov esi,8; mov [esp+x],esi`), whatever the
  types (int/short/char variable, unsigned field, field set in an inline constructor or Init method); two stores of 8
  with no call share `mov eax,8`. For 0 the same pair stays an immediate store plus `xor esi,esi` (zero is decided only
  by the threshold rule above).
- **`cmp reg,zreg` vs `test reg,reg`** is separate from the web decision: with the register present, a call result
  or remainder compared with 0 is `test` unless the value is used again (22 toys, h1/h4: `!x`, `== 0L`, unsigned,
  switch, nested ifs, `do/while(0)` with breaks, goto, two copies of the else call, a bool set from the test all give
  `test`). `cmp` came only from a real later use: a store of the result, the result read in an arm, a second test of
  it, a variable initialised to 1 and overwritten by the call.

Applied to the walls:
- Input::Update 10142790 and Char_SpawnEnemy 10050510: both functions already have the zero register in ours; the
  difference is the liveness of the compared value, so it needs a later use the bytes do not show. Char_SpawnEnemy
  toys (h3): `packed % 100` in the else arm instead of the reload still gives `test` (no CSE across the paths); the
  remainder kept in `low` and passed on by the else arm gives `cmp`, but the original's else arm recomputes the
  remainder from memory, so that use is not in the original. No change.
- Packs ExecPack: our `reserved = 8` reuses eax because packedSize's 8 is the same constant in the same block (reuse
  rule above). Tried without effect: packedSize defined first, last or right before reserved, the `size` parameter
  reused as the running packed size (it does live in size's stack slot in both builds), reserved written last;
  `dest - header` for packedSize defeats the folding (424 diffs). The original's 8 for packedSize must not be a
  constant in the optimiser's view at that point; source unknown.
- sound3d FindOrLoadSound: the original's zero web is not one long web either. ebp is zero for the two search
  loops and the WaveStream arm, but in the archived arm ebp becomes the MmioFile handle and a second zero piece starts
  with `xor ebx,ebx`; `slot` lives in esi and in a stack slot. Ours ends the zero web after the loops and gives slot
  ebp. The difference sits inside the inlined MmioFile members of the archived arm (structural), not in a zero count.
- Npc_WalkRoute 100b2900: "1 in edi" is several local constant-1 pieces (`mov edi,1` three times, stores of 1 to the
  same field in different branches and `cmp eax,edi`), not one web; edi also holds node pointers between them. Part of
  the structural residue.
- Npc_RoamZones 10049ec0: zero in ebp (fourth priority) in the original, ebx in ours: by the half-weight rule the
  original's zero web has fewer uses, or one more variable web outranks it; the locals still missing from the draft
  (open.tsv row) are candidates for that web.

## Round 29 T1: effect hit hook early exits and argument flags

- A local copy of the compared value (`char element = options->m_000e;`) makes cl 13.00 thread known values and keep early-return blocks inline. Comparing `options->m_000e` directly and masking the node's element with the local copy gives the original's sunk exit blocks.
- An argument the bytes show must not be written as a literal 0: `FUN_1003ab40(slot, reacted)` pushes the flag the hit loop sets.
- Cheap finders for constant/argument differences: call-anchored drift (sum of abs drift between aligned call sites), plus multiset scans of immediates, float constants, global addresses and `push 1.0f` counts per callee against the original disassembly.
- Unsolved wall: frame 0xdd0 vs 0xcd0 (the sprintf name buffer takes its own slot) and constant 0/1 register webs (`mov esi,1`) per loop.

## Round 29 T3: NeoGalaxy_Update layout levers

- Table-element reference locals (`Node *&root = DAT_1021bdf8[index][2]`) make cl compute `index * 0x24` once at function entry (an extra callee-saved register web, a re-compare after the `jge`/`jne` pair, frame +0x40). Writing each access as the table expression (macros) removed that; frame size became exactly the original's 0x408.
- A function-scope local whose only use is a short block (`Matrix4 spin` in state 0x2a) keeps its EH state live across the whole state body. The original's pose destructor tail stores unwind state -1, i.e. nothing else was alive there: scope the temporary in braces. This let the original's shared destructor and FlashWhite call tails (jumps to one `call ColourFade; add esp` block) appear in ours (calls 635 -> 627, size -96 bytes).
- Statement order inside a block decides what the scheduler puts before the shared tail. `step.y = K; moveMode = 2; step.RotateZ(..)` left the `step.y` store between the pushes and the call, so the tail did not match the identical tail of another state; `moveMode = 2; step.y = K; ..` merged them.
- An object scope that ends before a trailing call (`{ pose ... StartPose } PlaySound`) puts the destructor before the call; the original has the call inside the scope (destructor in the shared tail). Likewise `a = a - K; if (a < 0) a = 0;` (store, then compare the global) vs `if (a - K < 0) ..`.
- `if (x) {A} else {B}` places A on the fall-through side: a `je` to the zero case in the original means the source tested `!= 0` first (flash block, `wanted |= 2` vs `|= 1`, `z > 300`).
- Merges are order sensitive and global: a layout tweak elsewhere can fuse or split `FacePlayer; goto finish` tails (atan2f count 21 -> 20). Writing `FacePlayer(..); motion = WALK;` (store after the call, as the original schedules it) kept the original's separate copies.
- Unsolved: which copy of a cross-jumped tail survives. The original keeps the later copy for the four FireEffect pose destructors (survivor after the 0x14a effect) but the earlier copy for the fade AddMotionSpeed block and for the state 8 0xf/0x78 + helper-summon pose destructor, and does not merge the two state 8 RotationX tails at all although they are identical; ours does the opposite in each of these three places.


## Round 29 T4: Prince_Update call sequence (lane T4)

Call-sequence similarity of Prince_Update 0.948 -> 0.989 (688 of 691 calls; size 31424 -> 31168 against 31708; the size gap grew because the original keeps more separate tail copies than ours). Facts, all read from the original's bytes:
- The state dispatch is an if/else-if chain (0, 1, 2, ..., 16, 100), not a switch; the seven jump tables are the `% 9`, the two `% 4` and four weapon switches (ours has the same seven).
- 0x10001f60 and 0x10001fd0 (math_float.h calls them acosf and floorf) are the out-of-line wrappers of the CRT calls at 0x101b2a94 and 0x101b2c1e (`_fabs`): the Prince calls `FUN_10001f60(ratio)` for its lean angles and `FUN_10001fd0(x)` for |x|; our calls to `atan`/`fabs` went straight to the CRT. (The header comment on 0x10001fd0 is stale: it is fabsf.)
- A helper that takes arguments (`StartPunchEffects(..., rand expression)`) evaluates the arguments before the inline body's locals are constructed; when the original calls `rand()` between the `Matrix4`/`EffectOptions`/`Vec4` constructors, the block was written inline (BOMBARD burst: constructs, `lean = rand...`, `where.RotateX`, `where.RotateZ(rand ...)`, then both effects share pose/options). The sky-hit loop likewise constructs `where`, `options`, `pose` once before the loop.
- `a * b` of two call results: the right operand's call is made first (`RotationX(-1.5708f) * TranslationMatrix(x, y, z)` gives Translation, Rotation, operator*); the original's order tells which side was written first.
- A Matrix4 whose destructor runs after a second inline (sparks pose destroyed after the weapon glow) means the second inline was part of the first one's scope: `StartLinkedSparks` takes the glow effect as parameters. Dropping an unused `Matrix4` + `SetIdentity` from `StartWeaponGlow` matched the original's Matrix4/SetIdentity/destructor counts.
- State arms written as plain range tests in ascending order (`frames == 0`, `< 1000`, `< 2000`, `< 3000`, else for BOMBARD; `mf == 0xaf`, `0xaf < mf < 0xc6`, `0xcc < mf < 0xd8`, `0xd9 < mf < 0xf3` for the LEAP end) instead of nested inverted tests changed which tails are cross-jumped and moved the finish block's walk body to the original's place (right after the stalk arm).
- Objects the original builds but only partly reads: a `Vec4` (default constructor) whose z carries the bob in the finish block (twice); `options.m_0000 = 0` after `SetUpOptions` in the effect blocks that follow `SetUpOptions` with a 1.3 scale. Teleport and strafe work on `ownPos` / `DAT_10802bf8[index].step` in place (no `spot`/`away`/`direction` locals); teleport resets the root with `root->matrix.SetIdentity()` instead of `RotationX(0)`.
- Unsolved: which copy of the cross-jumped `~Matrix4; frames++; goto finish` tail survives (the original keeps the one after the last user, 0x100f5169; ours keeps the first), the order of SetIdentity vs frames++ in HIT_RECOVER, the frame size (ours 0x29c, original 0x27c: ours keeps one more Vec4 temporary alive in the spark-trail loop of state 9, `a*s1 + b*s2` of two GetTranslation products).

## Round 29 T2: Enemy_UpdateFighter swing arms, option order, constants in edi
- Read a big function's arms for where the original stores things, not only which calls it makes. Fighter swing: the options struct is filled in *before* `turn = RotationZ(heading)` (stores ahead of the call), and the swing flag store follows the block, after the ~Matrix4 call. With those two moves the zero stores and `push 0` args became immediates like the original, and the swing arms came out nearly byte-identical.
- Constant webs decide cross-jumping. The original loads constant 1 into edi at every state head and rematerialises it in the swing tails (`mov edi,1; mov [store],edi`); ours keeps immediates, so tails the original keeps apart (state 0xb vs 6-9) merge. Adding 12 extra stores of 1 to one state flipped only that state to edi, so the missing uses are not a handful of source statements. Call-sequence differences left in this function are all of this kind.
- A pointer local hoisted at a state head (`Node *shotNode = ...`) takes edi from the constants; the original reads the node table at the use.
- Calls with different literal arguments do not cross-jump: the blink grunt is `FUN_100b9bb0(index, voice, 1, 0)`, the held grunt `(index, voice, 0, 0)`.

## Round 30 U4: one body for SetScriptFlag, Bs004 ending

An inline function cannot give an out-of-line copy without a call site: cl 13.00 emits a COMDAT only for a non-expanded reference (TestScriptFlag's copy in app_0003 exists because the unit has non-constant calls; app_0003 has no SetScriptFlag call, so including an `inline Game::SetScriptFlag` there lost the 0x10002300 function). The body now lives once in `game_set_script_flag.h` as the free `inline int StoreScriptFlag(Game &game, int index, int value)`; `Game::SetScriptFlag` in app_0003.cpp is a one-line forwarder (compiles to the same 39 bytes of code) and bs004_update.cpp calls `StoreScriptFlag` at its one site, which expands. `rule_check.py` and the build see one body.

Bs004 ending (call-sequence similarity 0.839 to 0.856): the hits==0 start block runs before the timer 0xc3 block; at the start the camera goals are copied from DAT_118e69e8/DAT_118e6cb8 (not the ending models' Vec4); the model scale is written by member (the original never calls Vec4::Set there); the final camera step is `DAT_10866d98.Copy(DAT_10edbd48 + camOffset.Normalized3() * closest)` with `camOffset = DAT_10866d98 - DAT_10edbd48`, followed by copies into DAT_11af3e28 and DAT_118e6c78; the camera heading uses the CRT `atan2` directly (float differences, x first). Declaring the Vec4 locals after the first `FUN_1001c090` call puts their default constructors where the original has them.

## Round 30 U1: memset of a small zeroed buffer vs explicit stores

- An 8-byte `memset(p, 0, 8)` is inlined as two dword stores through a scratch zero register (`xor ecx,ecx`) and keeps the
  pointer parameter out of a register web. Written as `*(__int64 *)p = 0` (or two int stores) the stores are ordinary
  memory-with-displacement uses: the pointer becomes a callee-saved web (ebx) and the zero web is the first
  initialised variable's register (esi). With `nameStart = 0; dotPos = 0; i = 0;` this matched sound3d GetBaseFileName and
  Packs ExtractBaseName byte for byte (both helpers, same source shape). Statement order of the zero initialisers picks
  which variable owns the first xor; try all six orders when the xor sequence differs.
- /GS: a local array of 4 bytes or less gets no cookie; 5 or more does, even when the optimiser deletes the whole array,
  and the frame then holds only the 4-byte cookie slot (InitTrackedAllocator: original frame 4, `push ecx`).
- Cheap sweeps: scratch generators with `#if V==k` variants (initialiser orders, statement permutations) and a
  star count of the side-by-side diff (tools/sbs.py run with the helper tree's tools directory first on sys.path,
  since sbs imports gimg from the first directory it finds).

## Round 30 U3: Enemy_UpdateFighter constants in edi (no lever found), redundant stores and ternaries
- What held edi in the original: no single web. Zero is edi only in the prelude (0x51b-0x1524) and in short stretches; where a hoisted constant has edi free it takes it (`mov edi,-16` before the guard-blink block, 2 stores; 8; 0xf; 0x43480000), and every case head starts `mov edi,1` (even a single store after a call: `call ~Matrix4; mov edi,1; mov [fc0+index*4],edi`). In the guard-blink block the original keeps zero in ecx (`xor ecx,ecx`, 5 stores) so edi is free; ours holds zero in edi there (13 `xor edi,edi` against 7).
- The function returns constants only (`mov eax,1` / `xor eax,eax`), so there is no result variable. The original's `finished`, `motion`, `motionSnap` live in stack slots like ours; none of the three hypotheses (result variable, 1-holder variable, zero variable) gives a register web the asm does not already show.
- Byte-level finders that did work: (1) count stores per absolute address in both listings (script: normalise `[reg+0x1020b4b0]` and `_DAT_1020b4b0[ebx]` to the address) and look for addresses where ours has extra stores; (2) look for locals the original does not have (it reads and writes the global directly).
- Fixes from that: the redundant `blink = 0;` before the guard-blink block is not in the original (-32 bytes); the dash easing has no `ease` local: `G = c1 ? (G >= 0 ? G + a : G + b) : c2 ? (G <= 0 ? G - a : G - b) : G * 0.9f` makes the original's shared `fstp` join (-16 bytes, a plain if/else chain with a direct global store came out +64); the health block `if (roll != 0) {...} else X = short` puts the `X = short` arm last and shares it with the later `roll == 0 || short != 0` arm (-32 bytes); `DAT_1020e138 = blending != 0 ? -2 : layer` is two stores (if/else), not a ternary. Size 24384 -> 24304 vs 24296.
- Removing the other `blink = 0` (clone block) made it worse (24320, first diff at 137): not redundant to the allocator.
- Still open: ternary join stores through `fstp tv; mov eax,tv; mov [g],eax` in ours against a direct `fstp [g]` (ours CSEs the stored value for the clamp that follows, the original reloads), `mov cx,[short]; movsx edx,cx` against `movsx edx,[short]` in the health block.

## Cross-jump survivors (round 30, lane U2)

Toy compiles (cl 13.00.9466, project flags, `/FAs`; scratch generators `u2/pat.py`, `mk7`..`mk16`): K arms of an if/else-if chain (or
sequential ifs), each `lead call; { Matrix4-like object with a non-trivial dtor ... } [frames++;] goto finish;`, `finish:` after the
arms. Counted: tail copies left (dtor calls / `inc`) and which arm keeps the full tail. No single source-order rule exists; the
regularities below held in every run.

| tail after the arms differ | arms | result |
|---|---|---|
| dtor + one more statement (`frames++`, a store), K = 2..7 | all `goto finish` (or `return`) | everything merges into ONE copy; the LAST arm keeps it, earlier arms jump forward |
| same | natural chain exits (no goto, join after the chain) | one copy; the FIRST arm keeps it |
| same | mixed natural and goto | one copy; the first NATURAL arm keeps it (a natural exit beats goto exits wherever it sits) |
| plain tail (no dtor), e.g. `inc [frames]; g1 = 0` | goto or natural | one copy; the FIRST arm keeps it (natural still beats goto) |
| dtor only (a lone scope end, then `goto finish`), identical code before it | any K | NO merge at all (K identical dtor+jmp blocks stay) |
| dtor only, the arms' argument pops differ (`add esp,16` vs `12`) | K = 2: none; 3: arms 1,2 merge; 4: arm 1 into arm 3; 5: arms 1..4; 6: 1..5; 7: 1..5 | irregular, count dependent; the arm next to the join never merges |
| lone `frames++; goto finish` (1 statement) | any | not merged (two identical `inc; jmp finish` blocks stay apart) |
| a tail that ends in a call (`Other3(3);`, tail call) | any | not merged |
| no EH (`/GX-`), dtor + inc, K = 4 | goto | partial: arms 1..3 merge, arm 4 keeps its own copy |

- Where the `goto` stands makes no difference: goto inside the scope, scope closed then goto, an inner `if` whose block flows into the
  state's own `goto finish` all gave the same code (27 combinations G/S/N for three arms). Neither does `goto` vs `return` as the exit.
- Merging happens after register and stack-slot assignment (two arms with different locals share a tail when slots and registers
  agree; an arm that holds the same value in another register, edx vs ecx, joins one instruction later). The pop of the last call's
  arguments (`add esp,N`) is scheduled into the tail: equal pops keep dtor-only tails apart, different pops let the part after the
  pop merge irregularly (table).
- cl places the `finish` block itself (always after the arms in the toys, even when the label stands earlier in the source), so the
  backward `jmp finish` of the originals comes from its layout of the real function, not from a label position that can be copied.
- The survivor in the originals is not first or last by rule: Neo's state 8/0x14 pose destructor (ring 0x754, whirls 0x71b, summon
  0x3f4) survives in the MIDDLE copy (0x100e99b1) with the first jumping forward and the last jumping back; Prince keeps the last
  copy (0x100f5169) of three; so a pure order rule cannot be turned into a source lever for these.
- What is source-controlled: (1) an arm whose statements after the scope end differ in ORDER does not merge: ours had two
  `frames++`-before-`~Matrix4` tails (effect 0x36c2 arm, the 0x8599 spark loop, a goto inside the scope) where every original tail
  runs the destructor first; closing the scope in braces before `frames++` moved only the survivor placement. (2) a natural exit
  of the chain beats goto exits, so an arm the original keeps apart can be kept apart by making one natural copy.
- Prince_Update levers tried (all measured with the call counts, size and tail-shape match, none kept): scope closed before `frames++`
  in the 0x36c2 arm (calls 688 -> 687, an effect call merged), in the 0x8599 loop (size +32, seqsim 0.989 -> 0.988), in the
  0x36b8 glow arm (no change); `frames++; goto finish` written at the end of the 0x1b8 burst and of the 0x1bc rain block so the group
  is all goto (size -16, calls 687). Neo group (ring/whirls/summon): an explicit `goto finish` inside the block changes nothing
  (identical code). The survivor stays a wall.

## EH states with no action (round U4)

- Node::UpdateWorld original unwind map (0x1020008c): 6 states, 0 = unused Matrix4, 1-4 toState 0 with action 0, 5 = AnimatedMatrix temp. Ours: 2 states.
- Toys (scratch lane_u4, cl 13.00 /GX, `/FAs` shows `$T... DD` unwind tables) show cl numbers states after optimisation: a state exists only when it is stored. Ruled out as sources of retained empty states: temporaries or locals of a type with an inline empty destructor (out-of-line or inline ctor, in an arm that is later unused), a user inline operator= (also changes the copy from rep movsd), const-reference temporaries, parenthesised or chained products. None adds an entry without a state store.
- Only 3 FuncInfo tables in .rdata have action-0 entries (0x101ff988, 0x101ffba0, 0x1020008c); no matched sibling to learn from. Mechanism unknown.

## Missing final return (round T3)
FUN_100143f0 (char_attach.cpp) matched by dropping its last `return 0;`: on the head-missing path the original has no
return and falls off the end, returning the 0 Find left in eax (cl 13.00 only warns C4715). Accepted as authentic (the
bytes prove it). Lever: for a wall that ends in an odd epilogue or an extra `xor eax,eax` / `mov eax,...`, check whether
the original left out the return on that path. No pragma to silence the warning (project rule: no pragmas).

## Out-param block scope (round U3)
Npc_GatedRouteCarrier (FUN_1007b870) matched once its address-taken out-params (param, value of the route follower)
lived in ONE plain block from their zero stores to the last call that writes them: they die there and later
temporaries reuse their slots (original frame 0x64). Scoping them per call site instead lost the zero stores' order.
Lever for slot-sharing walls: find the span where a group of locals is really live and close a block around it.

## Float cast blocks the x*-K+y rewrite (round W4)
cl 13.00 rewrites `x * -K + y` as `y - x*K` (fmul +K, fsubr; for K = 2 it becomes `y - (x+x)`). A cast on the product,
`(float)(x * -K) + y`, is a precision point under /Op and keeps the original's fmul -K; fadd (toy, project flags). A named
float local or a double literal adds an fstp/fld pair instead. Matched KeyInterpolator::Spline 0x101ad920 and
Npc_PushCart 0x10047440. Use it only where the original's bytes show fmul -K; fadd, with a one-line comment.
Variable negation (round X1): cl 13.00 also folds `-x * y + C` into fsubr and `-x / K` into `x / -K`; where the original
keeps `fld x; fchs; fmul|fdiv`, cast the negated operand: `(float)(-x) * y`. Applied in Regions_StartLightMorph,
Regions_Build and Game_LoadData (sites now exact). The only fmul -K; fadd sites in APP.dll are the two matched ones.

## /Od frame order follows the local names (round Y2)
TextureManager::CreateDevice 0x10148b00 (src_od/render_device.cpp) matched by renaming its locals. In /Od units the slot order
is not declaration order: the compiler walks the locals in a name-hash order (names that collide keep later-declared first,
higher address) and puts the /GS cookie just before the first array-holding local (here the adapter identifier), so locals walked
earlier sit above the cookie. The original order (createdCaps, flags, display mode, rect, window | cookie | identifier, hardware
caps, result) needed names that hash in that order; 4 renames were not enough, a toy search was. Method: a toy function with one
`struct S1 {int v;}` local per name, /Od /GS /FAs, read the `_name$ = -N` offsets from the listing (0.5 s per try, scratch
`od/`), hill-climb on the inversion count against the wanted order with a vocabulary of readable names per local, then confirm
on the real unit. Names found: createdDeviceCaps, flags, adapterMode, clientArea, gameWindow, adapterId, hwProbe, outcome.
/O2 frames do not do this (toy: equal-count slots follow declaration order, names irrelevant), so stack-slot walls in /O2 code
are not a naming problem. Use it for any other /Od unit (names_od.cpp, helper src_od trees) whose frame offsets differ.

## Slot sharing switches off in very large functions (round F1)
Toy compiles (project flags): once a function's pre-optimisation flow graph passes roughly 2200 basic blocks (branchy
__forceinline helpers that fold away still count), cl 13.00 stops sharing stack slots for the WHOLE function: every
block local, array and temporary gets its own slot. Below it, sibling blocks share. MeshData::DrawLit (original frame
0x3c98, ours 0x278) is about 165 blocks short. Round G1 showed the ~27 "missing calls" are cross-jump artifacts
(shared call tails), not missing code, so the gap is still unexplained; candidates are per-channel clamp/saturate
helpers that fold away (a dummy branch ladder confirmed the flip; not kept). Hoisting locals to function scope is NOT the fix (moves
the ctors to entry). Small-function rule: locals at function scope get their own slots; sibling-block locals share.

## Block layout of guarded blocks (round H1)
Toy-checked at the project flags: `if (x != K) goto next; {block} next:` lays the block out of line, while
`if (x == K) { ...; goto done; }` keeps it in line in source order. A terminal `if (a || b) {block}` also goes last;
an explicit `goto next;` after the tests keeps it in line. Used in MeshData::DrawLit (mode tests now in the original's
order, mnemonic ratio 0.30 -> 0.66). Clamp helpers were ruled out there: both have 40 fcom/fnstsw and the same
compare-immediate histogram; the pre-optimisation deficit is still about 240 blocks.

## Vector-constructor iterator: call or inline loop (round J1)
cl 13.00 /Ob1 decides per site whether the compiler-generated `??_H` iterator (0x10004650) for a constructed array
is called or expanded as a loop. Toys: a site at top level or under one `if` is expanded; under two or more nested
ifs or `&&` conjuncts it is a call; early returns before the site and function size push towards a call, one loop
earlier in the function pushes towards inline. Plain extra ifs or calls do not change it. Practical rule: when the
original's call/inline pattern differs, look for conjuncts or nesting missing from the conditions. UpdateWorldWithIk
lacked a `hasCollision == 0` test in six IK conditions (visible in the asm); adding it gave the exact pattern.
Also (J4): giving each arm its own tail and `return` (Game::MoveCursor) changes cross-jump layout and matched it.

## Index the array instead of stepping a cursor (rounds K1/L1)
Where the draft steps a hand-written cursor pointer alongside a counter, indexing the array with the counter
(`boxes[i]`) lets cl build the induction pointer itself and fixes register roles and the loop tail; it matched
Node::ComputeBounds and Node::UpdateVisibleCells. Keep the pointer walk where the original's code really steps one
(e.g. FontRenderer::DrawGlyph `add ebx,2`). Biased induction pointers (toy rule, L1): cl biases the pointer by the
second non-zero displacement referenced in IR order (a first reference at +0 is skipped), so the bias tells which
member the loop reads second.

## Per-arm tails after an if/else join (rounds J4, N, O)
When the first residue sits right after an if/else join (push/mov ecx order, a register choice, an extra or missing
jmp at the merge), write the post-join statements at the end of each arm instead of once after the join. cl
cross-jumps the identical tails and schedules the merged tail as one block. Matched Game::MoveCursor, Camera_Shift
(the two offset copies; ~20 other spellings incl. operator=, reference/pointer locals and inline accessors all kept
push-first) and Enemy_ChasePlayer (RotateZ in each arm). Also matched Save_Write: typed float locals for a Vec4
copied into a byte buffer, instead of raw-bit int casts.

## Slot order of named locals and temporaries (round R1, toys)
cl 13.00 /O2: float compiler temporaries that are live across every named local (const-float& temps, inline atan2f
parameter temps) take the lowest slots, below all named scalars; aggregate temps (a Vec4 return value) sit above the
named aggregate. A temp whose lifetime is disjoint from a named local reuses that local's dead slot, and a named local
first defined after a temp takes the temp's slot. Among named scalars live together, declaration order, names and
reference count did not decide; the order of first read did (earliest read lowest; `Use(A, B)` pushes B first, so B
is lowest). Store-only or constant-initialised locals and address-taken locals do not follow that rule. Applied to
six slot-order walls (dash slash, hover strike, perch swoop, char equipment, LiftProbes, FUN_100b9150): no match.

## Rounds Q-T: the 2.6-6.6 KB band (batches 455-457, no matches)
Twenty-eight functions of 2.6-6.6 KB were worked across rounds Q, S and T, plus six slot-order walls in round R. None
matched. In this band the remaining differences are mostly stack-slot layout and register roles; few are structural.
Each row's open.tsv notes (tags Q1-Q3, R1, S1-S3, T1-T3) list every spelling tried.

Partial levers (kept, they moved the bytes toward the original):
- A one-pass `for (int pass = 0; pass < 1; pass++)` written as `int pass = 0; do { ... } while (++pass < 1);` removes
  the entry jmp and gives the original prologue (Enemy_ChaseLungeAndSpit, 4134 -> 3319 diffs).
- Writing the no-node arm twice (`if (scene == 0) {zeros} else { node = Find(); if (node != 0) {...} else {zeros} }`)
  lets cl merge both into the first copy (Scene_RunCommand READ_NODE_POSITION block now exact).
- A block-local `int group` shares the slot of a conversion temporary, so the frame size equals the original's
  (FUN_10079470).
- A flag as `int` (dword slot) instead of `bool`, and two `cond ? RotateZ(a) : RotateZ(b)` as if/else with a shared
  call tail, give the original Vec4 slots (Enemy_RoamAndSpit, 3000 -> 2772).
- A call result stored in a named local before its test gives `cmp reg,zeroreg` instead of `test` (FUN_100fc4a0).
- Dropping copy locals and storing straight to the member (`veered`, a `heading` copy) (RollingTire, 107 -> 102 rows).

Failed (no spelling moved the bytes):
- Slots of entry-constructed Vec4 locals depend only on declaration position; all 24 orders of four Vec4s in
  Enemy_WanderHopAndSpit left every slot in place.
- Where the original keeps a float local in the shared low (temporary) slots and ours puts it in the fixed Vec4 region
  (Enemy_ShyGhost `distance`), declaration position, `const`, casts, a wrapper helper, a shared function-scope variable
  and an extra unused local all fail.
- Tie-breaks between locals with equal reference counts (FUN_100615f0: four locals with five references each): 22
  declare/assign orders, no effect.
- Which callee-saved register holds the zero web (Partner_Follow, FUN_1007c050, FieldItemMenu_Update): global `> 0`
  forms, pointer or reference locals, early declarations, no lever.
- Flags the original reloads from a stack slot where cl 13.00 here rematerialises `xor eax,eax`: type changes, one
  shared flag, `= restart`, no effect.
- Dead loads the original keeps (a parameter loaded before `rand`, `test` vs `cmp` on an unused remainder): inline
  helpers with an unused parameter, zero literal spellings and a 1526-compile permuter run, no effect.

## Round U: small functions with low fuzzy (batch 458, +1)
Eighteen functions under 1.2 KB at 24-44% fuzzy. One matched: ModelBank::LightDirection (0x10164c10) after its
`Vec4 *light = &lighting[...]` pointer locals were removed and `lighting[base + k]` indexed directly (the pointer-local
lever again; LightForRoot in the same file went 557 -> 363 diffs with it, the rest is a vector-constructor call vs
expand choice for two one-element Vec4 arrays). Walls found in the others (open.tsv tag U1-U3):
- Constants or zero kept in a callee-saved register by the original where ours has no such web (constant 1 in ebx in
  FUN_10148590, ecx = 3 in FUN_10011520, ebp zero in FindOrLoadSound).
- ListBank::AssignValue: the original keeps `group`/`index` in esi/edi across atol/atof; ours treats them as
  address-taken and reloads them. Plain copies after FindVariable would fix most of it but are steering locals;
  inline TypeOf/ValueSlot accessors fix the frame but move the slot computation before the call.
- TextureObject::Upload: the original computes `pixels + 2` minus `pixels + 1` at run time and spills it; cl folds
  every spelling into one lea.
- FUN_10011240: an unidentified 72-byte object above the Vec4 in the original frame; no honest source found.
- Sequential clamps `if (s <= LOW) s = LOW; if (s >= HIGH) s = HIGH;` reproduce the original's threading
  (ToRgbBytes), but its after-ret stubs are still missing.

## Rounds V-W: the Fable brainstorm ideas (batch 459, +8)
The ideas file of the Fable brainstorm session (2026-12-03, kept outside the tracked tree) gave these matches:
- Idea 1, float math sites written as math.h wrappers (`atan2f`, `fabsf`) instead of hand casts or private helpers:
  Char_DrawLinks, MapCursor_Walk, FUN_100b9930 (Enemy_DragToPit), FUN_100ba040 (Npc_PlayGreeting; also a `found` flag
  instead of a goto chain).
- Idea 3, the end-of-stream tail written in both branches: MmvPlayer::ReadFrameOnce.
- Idea 4, a second zero register is a variable that starts at 0 (`int count = 0;` stored once at the end):
  Playback::BindNode, Playback::BindModel.
- Idea 5, a global read through a named object: FUN_10015910 reads `g_optionSettings` (option_settings.h) through a
  local `const OptionSettings &`.

**Declaration entropy is real.** Moving `DAT_10c66590`/`DAT_10c66594` out of game_vars.h (or replacing them with the
struct there) lost two matched functions in units that never use them: FUN_100404e0 (char_equip_models.cpp, 7264
bytes) and UpdateDrillLevel (drill_level.cpp, 4 diffs). Restoring the exact declarations brought both back. Any edit
that adds or removes a declaration in a widely included header can change code in other units: run the full gate
after every header change, not only the units that use the symbol. Comments do not count.
The two matches are fragile: they depend on what game_vars.h declares, not on their own source. The int externs `DAT_10c66590`/`DAT_10c66594` stay there as aliases of the `g_optionSettings` members until a pass moves those units onto the struct and both still match (open.tsv row 10c66590, status cleanup).

The math wrapper sweep (math_float.h deleted, extern stand-ins `FUN_10001f60`... replaced by `acosf`, `atan2f`, `cosf`,
`fabsf`, `sinf`, `sqrtf`) kept every match but moved several big drafts further away (Bs002 +575 diffs, Prince_Update
+806, Enemy_RoamAndSpit +657): the externs forced a call at every site, and cl now expands some of them. Those sites
need the per-site spelling of idea 1 and the hot/cold control flow of idea 2. npc_patrol, region_build and
region_light keep their private Atan2 helpers for now: the plain wrapper doubled their diffs.

## Round X: ideas 1-4 of the Fable list on near-misses (batch 460, no match)
- Idea 2 works as described: with `while` angle loops and math.h wrappers, Enemy_SpitAndCharge and Enemy_RoamAndSpit
  call and expand the same float sites as the original (patterns equal), and Scene_Frame's pattern became equal once
  the turn/offset were computed in both arms and StoreLookDistance called once after them. None matched; the rest is
  slots and registers.
- A stepped `for (pass = 0; pass < 1; pass++)` in Enemy_ChaseLungeAndSpit makes its atan2f sites called like the
  original, but brings back the entry jmp the do-while removed (+742 diffs); the do-while stays and the called-site
  pattern needs another cause.
- Per-site spelling (idea 1): one function can need different spellings at different sites. FUN_10062e70 matched its
  sites with `(float)atan2(...)` at the first heading, `acosf`, and `atan2f` at the second pair (1539 -> 1501).
  In FUN_10020560 plain `atan2f` at site 1 reproduces the site but changes the register choice earlier in the
  function, so a private helper stays there. In Enemy_RoamAndSpit any math.h `atan2f` inside the second slot loop drops
  the original's double-aligned ebp frame, so those sites stay `(float)atan2` with float locals.
- Idea 3 on FUN_100e21a0: the per-case end of the switch creates the original's zero register in ebx (720 -> 704 bytes,
  original 671). Idea 3's head form on FUN_1004f860: a store that starts both successors of a compare is hoisted
  above it; write the nested if with the first-page body twice (912 -> 896, original 889).
- Larger functions (X3): their zero-register residue is mostly something else. The original promotes a global to a
  register with write-backs at exits (FUN_10011520), keeps constant 1 instead of 0 in edi (FUN_100b2900,
  FUN_1016b6c0), or does not jump-thread after a call (FUN_1007ad20). Ideas 3 and 4 do not reach these.
- Wrapper names: 0x10001fd0 and the CRT 0x101b2c1e are fabs (sign-bit clear, no rounding). Batch 462 corrected 41
  sites in 15 units that wrote `floorf`/`(float)floor` (compare_obj masks call targets, so they compared equal); the
  only real floor left is LIBRARY_BUILTIN_FLOOR in script_operators.cpp.

## Round Y: ideas 6, 8 and 9 (batch 461, no match)
- Idea 6 (re-read the memory operand): Enemy_PlayVoice 626 -> 350 with `DAT_10daaae8[index].kind` read in every test
  instead of a local copy; prologue, constant registers and the cooldown chain now equal the original. Left: the
  original pushes esi at the join after the kind chain, ours at entry.
- Idea 8 (place of a callee-saved push): no real lever found in 10 functions. Where pushes differ, the original often
  has separate epilogues for early returns (two-pop and four-pop, three levels in FUN_100d2110) where ours merges them.
- Idea 9 (x87 operand order): of 16 X87-tagged functions only Plane::IntersectRay and FieldHud_Draw have a real operand
  order difference; the rest is scheduling, SIB order, registers or stack slots that the classifier tagged X87.

## Round Z: wrapper names, ideas 10 and 13 (batch 462, no match)
- Idea 13: a cached local lets cl prove cascaded `if (type == K)` tests exclusive and build an else chain with one
  shared store; reading the global at each test restores the original's sequential tests with fused `inc [m]` /
  `add [m],reg` (FUN_100564d0 coin block now exact, 1055 -> 1033).
- Idea 10: in FUN_100157b0 the `lea r,[r+table]` form appears only with a second direct table access, which swaps
  ebx and edi; no gain over the 4-diff state.
- FUN_1004f860 keeps the head form (nested ifs, first-page body in both arms): 515 -> 46 diffs.

## Round AA: re-read sweep, ideas 12 and 15 (batch 463, no match)
- Dropping a cached local copy (idea 6/13) is not general: an automatic sweep over 92 open units (<= 40 KB) matched
  nothing, and by differing lines only DrillClaws_Update improved (694 -> 651). In Enemy_IsBusy, Partner_Follow and
  Char_HikariWarp it made things worse. Use it only where the original visibly reloads memory at each test.
- The hoisted-store head form also fits FUN_1004f4f0 (516 -> 463); both tutorial page functions are now left with
  swapped ebx/ebp roles.
- Idea 12 (Node::UpdateWorld EH state 1 vs 5): an enum-guarded dead call in an inline operator= reproduces the state
  table but adds one store; no honest source found without a guard in the shared matrix4.h.
- Idea 15 (ListBank::ReadToken): direct token[length] reads instead of `op` made it longer (726 -> 861); most residue
  is register roles and the loop head.

## Round AC: idea 2 on vector constructors, local helpers (batch 465, +2)
- ModelBank::LightForRoot matched when its model search loop became `while (i < N) { ... i++; }` instead of a stepped
  `for`: the stepped loop rated the default-light block after it hot, and cl expanded the two one-element Vec4 array
  constructors instead of calling the vector-constructor iterator 0x10004650 as the original does. Idea 2 also
  decides call vs expand for the vector-constructor iterator, not only for math wrappers.
- FUN_10019670 (Camera_ShiftOrbit) matched with the four height members copied into named float locals before the
  height-ahead values (order: position, target, position goal, target goal) plus the per-arm offset copies.
- A math wrapper inside a local (forceinline) helper is rated inside that helper and expanded; writing `atan2f(...)`
  at each use instead gave the original's call pattern in Bs004_Update, Script_ValueCommand, Prince_Update and
  Bs002_Update (all four now at or below their counts from before the wrapper sweep).
- Idea 11 under the ruling: enemy_barrage.cpp already includes every real header it needs; only filler declarations
  make Enemy_AimedShots match, so it stays open (tie-break, fragile under declaration entropy).

## Round AD: iterator sweep and call patterns (batch 466, no match)
- Vector-constructor iterator (0x10004650) call counts differ from the original in only three open functions; in
  Map_SetUpTrigger the arrays sit in __forceinline helpers, which are always expanded (the helper is rated, not the
  caller).
- A stepped `for` body is rated cold, the same loop as `while`/`do-while`/`for (;;)` hot; the code after a stepped
  `for` is rated hotter. Wrappers written at each use instead of inside local helpers gave NeoGalaxy_Update and
  Bs005_Update the original's call pattern. A one-site fix in Bs006_Update cost 3.5 fuzzy points and was reverted;
  Enemy_ChaseLungeAndSpit keeps its do-while (rejected twice, see its row).

## Round AE: return order, call merging, the football site (batch 467, +1)
- FUN_10024d00 (Enemy_CanReturnHome) matched with two separate early returns (`if (a) return 1; if (b) return 1;`)
  instead of `if (a || b) return 1;`: the `||` form puts the shared return-1 block after return 0. Try it wherever the
  residue is "return blocks in the other order".
- A conditional expression as a call argument (`f(x > 0 ? x : 0)`) compiles branch-free (setle/dec/and); the original
  often branches and shares one call. An if/else with the call in each arm gives the branch and the merged call
  (Bs003_Update, 3707 -> 3653 differing lines). The same form was worse in Bs004_Update and anim_move.cpp.
- Map18_UpdateFootballGame: the missing 42nd atan2f site was the last FORWARD-role corner block turning in both
  branches. The ball-sweep `do-while` as a stepped `for` gives the 8 sweep calls but expands 15 later sites; kept.
- Bs003_Update's health step divides by -3 in the original (0x55555555 magic with a negated divisor); ours divides
  by 3. Changing it raised the diff count, so it waits for the surrounding block.

## Rounds AF-AI: separate returns, per-arm copies, calls per arm (batches 468-471)
- Round AG: Npc_StandOnGround matched with the ground x/y copies written in each arm after the CastSegment test.
- A call with a conditional argument `f(c ? a : b)` compiles branch-free; the original often branches around the
  pushes and shares one call, which `if (c) f(a); else f(b);` reproduces. Round AI applied it to the large drafts:
  Enemy_LeapAndClimb 2154 -> 1498 aligned diff lines, Npc_RoamZones 2093 -> 1524, Script_SystemCommand 798 -> 638,
  Bs001_Update, Bs002_Update, Bs004_Update, Script_GameBuiltin, SoccerGame_UpdateCpuPlayer, UpdateFrame,
  Npc_PatrolRoute; fuzzy 56.07% -> 56.18%. Where the original keeps the setcc form (partner_follow, scene_command),
  the conditional stays. A plain assignment `x = c ? a : b;` as if/else gave no size change anywhere.
- Bs002_Update's height-follow block was missing content: the rise speed is scaled by the height mode (3.0, 8.0,
  else 5.0) and the fall by 1.35 (mode 1) or 1.05, constants read from the original.
- Script_SystemCommand: the lights flood/drain and costume unlock pairs are separate cases in the original's compare
  chain (the later one jumps into the earlier one's tail); written as separate ifs.
- The aligned diff-line count (scratchpad/fable/objdiff.py) is the useful measure for large drafts; the build's
  positional diff count is not.

## Round AJ: content audit by constants (batch 472)
- Comparing the multiset of constants (float data, push imm32 floats, integer immediates, division magic) of the
  original and our object per function finds content errors no layout lever can fix. Fixed this way: Bs002_Update's
  ending camera drift, wave offset axis, ring-walk angle and ring dive height (7084 -> 6756 aligned diff lines);
  Enemy_UpdateFighter's sidestep and rain-tilt angles and about 25 compare forms (3307 -> ~2708); a missing wall-search
  clamp in Camera_Update; Bs004's ground-blast lunge and SLAM pose; Bs001, Bs005, Bs006, Prince, NeoGalaxy, football,
  Enemy_LeapAndClimb and Npc_RoamZones constants (pi spelled as the original's digits: 3.14159f, 1.57075f, 1.570796f).
- `!(x < y)` and `x >= y` differ under /Op (NaN), so they compile differently (test 5; jnp vs test 41); the original's
  test byte tells which one was written.
- Still missing content: Bs003's 5450/6535 height-offset block (0x100e5ad3) and flame block (0x100e63ed); a
  `rand % 360` rotate in NeoGalaxy near 0x100ea211; open.tsv rows have the rest.

## Round AK: Fable round 2 scratch matches (batch 473, +7)
Fable traced c2.dll itself (scratchpad/fable/IDEAS2.md, c2re/): register ranks, cross-jump and stack-slot rules read
from the compiler. Seven scratch matches applied:
- TutorialBook_PrevPage FUN_1004f860 and FUN_1004f4f0: the page test as the nested chain with the load arm written in
  each branch (as the other page test already is); `newRight` a variable of its own. Register ranks follow reference
  counts per block.
- Enemy_DefaultStep FUN_100e21a0: one `if / else if / else if` chain that falls to one `return 0`. Tails are compared
  for cross-jumping only when they reach the same label.
- MotionList::FrameAt: `return __max(expr, 0);` on the expression (value in eax, mask in ecx), the adjusted time a
  local of its own, `if (length > 0) { ... } return 0;`.
- Node::CylinderSphereOverlap: the sphere radius and its square are one variable (one stack slot in the original).
- Char_HikariRide FUN_1002cc70: x and y of the start position in variables of their own, z in the route helper's
  output variable (`routeValue`): slot order follows reference counts, and a direct store ends a variable's liveness.
- Plane::IntersectRay: the denominator summed in double, `((double)x * a + (double)z * c) + (double)y * b`. All 144
  matching denominators need the double terms; the numerator is the plain float dot product.

## Round AM: case order of identical return blocks (batch 475, +2: Input::IsKeyboardButtonDown, Input::IsJoystickButtonDown)

- A switch of `return keys[k] & 0x80;`-style arms is laid out in source order, and the pointer register of each arm's load
  rotates eax, ecx, edx in the order the arms are created. Cross-jumping merges two arms only when their code is identical,
  registers included, so the position of every case body decides which duplicates merge and which copy survives.
- The original source order is recoverable from the final code: read the block order, note each arm's register style
  (movzx eax / ecx / edx), and put the merged arms where the cycle has a gap. Keyboard default layout: cases 0, 5, 10, 14, 1, 6,
  11, 12, 3, 8, 4, 9, 2, 7, 13 (MATCH 944 bytes). Joystick default layout: 0, 5, 1, 6, 7, 3, 10-14, 9, 8, 4, 2 (MATCH 688 bytes).
  The joystick order was found by a swap/move hill climb from the cycle-derived candidates (a few dozen compiles).
- Earlier attempts ("the original block order is not reachable by reordering cases alone") used the layout order of the
  surviving blocks, which leaves the merged arms out of the cycle.

## Round AN: missing content, constant audit of mid drafts (batch 476)
- Bs003_Update: the beam marker block (5450/6535 offsets, 0x100e5ad3), the laser block and the flame block (eye-root
  origin, RotateX(1.5708), RotateZ(1.57075 - heading)) written from the asm; the health step divides by -3 on forms 1
  and 2, form 3 sets health to 0. Masked instruction match 3734 -> 4090 of 4813; the aligned diff count rises because
  the frame (0x3b0 vs 0x380) shifts every esp offset. NeoGalaxy state 0x20 rotates by rand() % 360 degrees. Bs004's
  minion ring reads the counter before `tries++`/`fan++`.
- Constant audit of 3-12 KB drafts: compare directions, swapped arms and constants fixed in FlockDiver (1949 -> ~1213),
  Node::ParseChunks (2500 -> 2130), soccer AI, spit-charge enemy, field item menu, main menu, char update.
- Case-order sweep: every other switch in open functions is already in the original's order; the lever needs arms
  that are identical apart from registers in an otherwise matching function.
- FUN_1000fd50: the sprite/arrow/pointer arms share a 21-byte run (push edx, mov, imul, add, call) and merge; the
  original's sprite arm would share exactly 20 (no merge). No spelling found that cuts one byte without moving
  registers.

## Round AO: Fill(0.0f), temporaries per expression, constant audit (batch 477, +3)
- Char_DropEquipment 0x100615f0 and FUN_10026d80 matched with `v.Fill(0.0f)` instead of passing a float local that
  holds 0: the local was an extra address-taken slot that shifted the packer's list (and, in Char_DropEquipment, the
  tie that whatslot.py named).
- Npc_PerchOnNeighbour matched: each spit block's pitch as one expression
  `RotationX(+-acosf((from - target).Length2D() / (from - target).Length()))` (two temporaries in one full expression
  get separate slots), `mouth.Fill(0.0f)`, and one shared seat placement after the if/else.
- Constant audit continued: content fixes in FUN_100308e0 (second score shift / 4), ModelBank::PrepareFrame
  ((d * 2) * 600), Scene_Frame, Script_SceneCommand (a missing register X store), Field_Update, Enemy_WispCaster,
  MoveWithCollisions, UpdateWorldWithIk, Hud_DrawFrame (stamina bounds > capacity - 1).
- Still open with named walls: Npc_GreetWhenFaced FUN_100b7360 (esi/edi roles, a spill slot, `add eax,0x5a` placement
  after the register move), Game_FrameStep (1 vs 100 colouring decided by the final noise-table loop; stamp-loop
  induction base 0x2eb7 vs 0x2eb8).

## Round AP: a reused named float instead of a chain-assignment temporary (batch 478, +1 Enemy_PerchAndSwoop)
- `a = b = expr` makes a compiler temporary (2 references) next to the float local the expression came from. Writing the
  turned heading through the flap local (`flap = DAT_10255160[index][0] + targetHeading; heading = targetHeading = flap;`)
  gives that local 5 references instead of 3 + a 2-reference temporary. In the swoop arm the 4th flap symbol then ranks
  before `distance` in the packer's list and joins moveFlag's slot (the placement the original has) instead of
  distance's slot. Same spelling in the climb, fly and swoop arms (the swoop arm alone also matches).
- The packer's slot sort can be replayed offline from one `slots.py` dump: slots in creation order (symbols sharing an
  offset after packing are one slot), quicksort by references * 1000 / size (see scratchpad/fable/work/qsim.py).
  Reproduces the compiler's order exactly on Enemy_StalkAndDashSlash, Enemy_PerchAndSwoop, FUN_100b9150 and LiftProbes.
- Open walls re-checked with the replay: StalkAndDashSlash (pairs that fix it: delta+2 with speed+1, or delta+1 with
  restart-1; the literal form `move * 0.1f` leaves delta at 2 references and drops it out of the 4-byte group, 32
  diffs), LiftProbes (no single or pair of count changes; triples: liftCount/hit-1/hitData-1/step+1 with mapSteps+1 and
  nearestHit+1, or with restarts-1 and lastResult-1), FUN_100b9150 (the original order is reproduced if the zero temp of
  the second Fill(0.0f) keeps its own slot and the final `distance <` cast temps t621/t622 join the first temp group:
  in ours they join the zero temp's slot, which makes that slot 6 references and puts it first).
- Round AP also: Menu_Main's background-redraw flag stored once after the if/else (aligned diff lines 1821 -> 162);
  Npc_ShockByLink `spark.Fill(0.0f)` (115 -> 56); Char_SpiritUpdate without the reused `speed` local (83 -> 79).
  The packer's slot sort replays offline from one slots.py dump (session scratchpad lane_p3/psim.py).

## Round AQ: Menu_Main, constant audit (batch 479)
- Menu_Main (FUN_10112140) 138 -> 85 marked diff lines, still DIFF. Honest changes that moved the layout: the shop else-chain loads DAT_104bfd30 into one local; the UPGRADE arm re-tests the shop mode after its window calls (jump threading across calls that may write the global is blocked, so the re-test stays); the c7e0/c7e4 join is one body with a skip label (original layout is A ? X : (B ? skip)); the background redraw then-arm shares one flush with the store after it; the buy-multiple arm has escaped copies (given/count) and a plain register copy (remaining); store order at the map-start tail, MAP_STAGE and save load; costumes == 6. Calling AddFlagEntry directly (dropping the text/picked locals) or duplicating the load-list body both lose (size 10048 / 10896). Remaining diffs are register-only and follow the key order of the constant webs (key(1) vs key(-1) differ by 1 in blocks with C=2); whatkey AUTO found no improving swap.
- Constant audit of nine more drafts: compare limits and constants in DodgeGame_UpdateGolemPiece, Enemy_StalkAndClaw,
  Script_SystemCommand, Char_HikariWarp, Enemy_PodLobber, Enemy_WanderHopAndSpit (407 -> 381), Enemy_RollingTire,
  FieldItemMenu_Update. Enemy_RoamAndSpit 241 -> 145: the friend search as a `for` over slots 0x5c..0x7b with its own
  counter (the original unrolls it 8x; the do-while on the shared slot variable did not unroll).
- Chain-assignment sweep: no unmatched function has a named local already carrying the chained value.

## Round AR: loop forms, closest-function what-ifs (batch 480)
- A loop of constant trip count is unrolled by cl itself (8x for small bodies, 10x for the mesh scans), so a body written out by hand with a stepping index (`LIST_ITEM(0)..(7)`, `i += 8`) is the same code as the plain `for`: item_dictionary, map_place_characters, frame_step and game_main are byte-identical with plain loops; mesh_buffers (two scans, hand-unrolled by 10) 761 -> 748 byte diffs, Script_GameBuiltin (two helmet lists) 6443 -> 6441.
- Enemy_RollingTire: the five-ray nearest search is one `for` over the state words (ray length word r, player gap word r + 9, each read where it is used, no cached gap local): 194 -> 157 aligned diff lines, first byte diff 23 -> 2225.
- Field_Update: every `for (i = ...)` declares its own counter and the shared `int i;` is gone: 8010 -> 7986 byte diffs. The same change in map_setup_field/map_setup_entry, char_effects, debris_update, debug_shape, hikari_*, homing_shots, mesh_build, node_mesh_cells, enemy_roam_spit and others is code-neutral.
- Not kept: the hand-written 8-test count in Map15_UpdateTargetRace and the six-test count in Enemy_PodLobber as loops (aligned diff 174 -> 165 but byte diff doubles from a stack-slot shift / neutral), the Node pose copy in ParseChunks (plain loop becomes a copy loop: 5623 -> 7955), the EaseBar bands in Bgm_Update (496 -> 528), the field item list (5941 -> 5950), the PrepareFrame light clears and the football roster block (the original is written out; loops shrink the function away from 19652 / 2993 bytes), the visibility cell loop with its own counter (5 -> 25).
- Round AR also: Gimmick_Use's voice lines as helpers (375 -> ~278 aligned lines; the seen-bit store through a second
  name for the same flag array was steering and was reverted); Char_StepRouteTarget unpacks the route words into
  locals first (one idiv per pair). What-ifs on the ten closest open functions found no move; DrawWindowMarks
  100092c0 reaches 1 line with a flat `char (*labels)[0x36]` view but cl then folds the +1 into the lea.

## Round AS: operand order by first mention, last constant audit (batch 481)
- DrawWindowMarks 100092c0: the order of the operands of a sum follows which member the function mentions first,
  not the order in the sum; matching needs m_011c mentioned before the up-mark test without code, no honest form.
- Constant audit of ~95 more functions by script: fixes in the minute timer (divisor 4), effect light, trail draw
  (double constants), UpdateFrame (`steps > 3`), Attack_Start (phase bounds, 501 -> 487), ShopMenu_Draw (450 -> 442),
  FUN_1011d810 (double literals, negate before divide, compare directions; about 160 constant/compare pairs remain,
  listed by session scratchpad lane_s2/cdiff.py).

## Round AT: FUN_1011d810 constants and compares (batch 482)
- Compare forms and directions changed to the original's (x87 `test ah` 1/5/0x41, integer `cmp N` vs `N+1`), if/else
  arms swapped to the original's order, MIN/MAX for the aim clamp, double locals in OfferPickup, named constants
  corrected (FISH_TURN_TRIES, GAME_OVER_SKIP_FRAME, SCENE_DAMAGE_END_STATE, CHAIN_GREETINGS_LIMIT and bounds).
- One Start call per helmetKind arm for the non-costume helmet effect, like the original (+61 instructions alone).
- Unit 21718 -> 22036 matched instructions; still open: aim-clamp arm layout, the DAT_104c01ec == 3 and unsigned
  DAT_104c00e0 < 4 sites, pressState order; most of the ~60 remaining cdiff pairs are alignment.

## Fable round 3: script flags through Game::TestScriptFlag (batch 483)
- Flags of Game::m_3ee694 that the drafts read as their own globals (DAT_10c6505c, DAT_10c65060, DAT_10c635f8,
  DAT_10c63384, DAT_10c6336c, DAT_10c655f0, DAT_10c64ad8, DAT_10c64ad0) are read through the inline
  Game::TestScriptFlag with the flag number, like every other script flag. Six functions match:
  MapMinigame_DrawHud, MapMinigame_DrawTimerHud, MapMinigame_DrawHudTwoScores, Enemy_AimedShots, Menu_DrawScene,
  Pickup_Collect (FUN_1003ab40). Minigame flag numbers are in minigame_hud.h. Ideas: scratchpad/fable/IDEAS3.md.

## Round AU: script-flag read sweep (batch 484)
- 45 small units with unmatched functions that read Game::m_3ee694 flags as plain globals; reads changed to the inline
  Game::TestScriptFlag where the diff fell. Player_TakeDamage (FUN_1005dbf0) matches (flags 2501, 3977, and the drill
  level 1790 and gauge 1791 read before the health is lowered, as in the original).
- Closer: Map_DrawMovie 828 -> 180 aligned diff lines, Map_PlaceCharacters 1943 -> 852 (difficulty flag 455; the
  condition loop calls Game::TestScriptFlag with a variable index), MapMinigame_DrawHudMinuteTimer 557 -> 8 differing
  bytes (stack slots only), Char_RollingBall 48 -> 27, Player_UpdateFrame 94 -> 71, Map16_UpdateDodgeGame 335 -> 311,
  Map15_UpdateTargetRace 324 -> 320.
- No change with TestScriptFlag (a constant-index read is one plain load either way): face_anim, action_select,
  tutorial_open, npc_lookout, helmet_face, touch_event, hikari_button, shop_menu, map_setup_field, mole_game,
  enemy_busy, costume_load, digit_counter, ground_dig, npc_face_greet, enemy_roam_spit, scene_command, Scene_Reset,
  Enemy_PlayVoice, ClearMarkers_Create, Map_SetupFromEntry, FieldHud_Draw. Worse: map_enter_reset (timer flags
  0x446-0x44c), attack_start (`TestScriptFlag(n) + 1` is mov/inc/mov where the original increments memory).
  field_item_menu compiles with auto_inline off, so TestScriptFlag would be a call there.
- helmet_face.cpp and include/script_flag.h held their own copies of the flag test; removed in round AW.

## Round AV: script-flag read sweep, larger units (batch 485)
- 31 units of 5-56 KB; no match. Kept: Enemy_PounceAndBreathe 348 -> 325 aligned diff lines (flag 3597), Scene_Frame
  1750 -> 1728 (20 flags), NeoGalaxy_Update 1675 -> 1642 (difficulty 455, flag 2092), Npc_RoamZones 1569 -> 1558
  (flags 400, 442), Script_SystemCommand 755 -> 750 (the two reads of flag 3961 share one load after the byte stores
  to DAT_104c0230: a read through the Game member is not reloaded after a char store), Field_Update 1046 -> 1044,
  Map_SetUpTrigger 1232 -> 1230 (lighting flag 2497; ArmScriptFlag keeps its raw indexed read).
- Units that call 0x100022b0 out of line (they include only game.h: bs001, bs002, prince, enemy_fighter) read their
  other flags as plain loads in the original; scene_command_ids likewise (120 variable-index calls, the shot
  registers 420-431 as plain globals). TestScriptFlag there would add calls the original lacks.
- Neutral: enemy_spit_charge, enemy_pod_lobber, soccer_ai, enemy_hop_spit, hikari_warp, char_update, menu_main,
  enemy_leap_climb, partner_follow, drill_claws, field_item_menu_draw, bs003, bs006. Worse: script_game_builtin (2497),
  football_game, value_command (every flag), hud_frame, effect_hit_hook (the 10c655e0 tint reads).

## Round AW: closest functions, flag-test copies, Game members (batch 486)
- MapMinigame_DrawHudMinuteTimer 0x100311b0 matches. whatslot MOVE showed the original's stack list: the score block
  reuses the banner's scratch values, the fade float as the pop's rise and the glow half-height int as the score text
  width (named `phase` and `extent`); both reuses are needed (the rise alone leaves 2 bytes).
- FieldHud_Draw 0x100bb5e0 matched in scratch: the x87 operand order of `scale * height` follows the symbols' first
  reference (named-symbol hash = id * 32, ids in order of first reference), not the declaration order. A shared
  `float height = 0.0f;` before `float scale = 1.0f;` gives it, but the initializer is dead; a bare `float height;`
  changes nothing. Kept in batch 487 (ruling: an initializer where the block's locals are declared is ordinary).
- TestDat_Load 0x1000beb0 already matched; its stale open row is removed. Flames_Update: whatkey still needs the
  offset temporary ranked below the timer pointer; reusing `variant` or hoisting the AnimModel reference is worse.
- The private flag-test copies (include/script_flag.h, clear_markers.cpp, helmet_face.cpp) are gone; seven units call
  Game::TestScriptFlag, byte-identical.
- Game members: DAT_10c62ed0 is Game::currentMap; naming the member closes 3 lines in FUN_100fda40 and 10 in
  FieldItemMenu_Draw. killed, runningEvents and scripts are neutral. Blockers for the rest: globals in Game's pad
  regions (DAT_1088e650/6b0 item caption and icon tables, DAT_1087664c, DAT_10894698, DAT_108a6a58, DAT_108bb4b8,
  DAT_10b314c0); duplicate types overlaying Game members (MapPlacement/MapCharPos, BgmTrack/MapBgmEntry,
  ItemText/MapAbilityEntry, MapCharacterStats/MapStatusEntry.values); game.h's front half (menu fields) seems to
  describe the other object at DAT_104b7200, 0x3bd648 below.

## Round AX: operand order, shared scratch variables, typed floats (batch 487)
- FieldHud_Draw 0x100bb5e0 matches (round AW's scratch result, kept by ruling): `float height = 0.0f;` with the
  block's other locals is the first reference of `height`, which puts `fld scale` first in `scale * height`.
- First-reference scan over the open rows: only 9 true swapped fld/fop pairs, most of them stack-slot swaps.
  Enemy_RoamAndSpit 145 -> 143 aligned lines (`self.z + move.z`); no lever for Player_WalkAlongPath, Enemy_PodLobber,
  Enemy_WispCaster, NeoGalaxy_Update (`step.x` referenced first does not flip it), Map18_UpdateFootballGame.
- Slot lever: whatslot AUTO over the 75 closest rows: only 100af1b0 and 100b9150 reach 0 on one move (no source
  found); 101643c0 24 -> 8, 10020560 503 -> 106, 100460d0 1633 -> 1339 by the tool, no source. Move_SweepToWorld
  52 -> 47 differing bytes with one `limit` scratch float for the five map-limit tests (312 groupings tried).
  Sharing unrelated values (Char_SpiritUpdate's route state and random slot) gained 1 byte and was dropped.
- DAT_10f655c4 is the TintBits union (render_vars.h), like DAT_10447bd0: the int copies use `.bits`, DrawLit reads
  `.value`; byte-identical. Remaining raw-bit casts: AnimModel::MoveTowards (matched; an honest member needs an
  anim_model.h edit), Char_SpiritUpdate `(int *)&fade` (a separate int local is 913 vs 72 diffs).

## Round AY: whatslot leads, Regions_Build, LiftProbes, Npc_ShockByLink (batch 488)
- FUN_10020560 (Regions_Build) 503 -> 49 differing bytes: whatslot's move `heading` to the end of the 4-byte group meant the
  variable has 2 references, not 4. The first atan2 result is not a variable (`float turn = Atan2(..) - (float)atan2(..)`)
  and `float heading = (float)fabs(turn)` is the only heading; `lightY` is copied before `lightX` (the original loads y first).
  Whatslot's gain was 106, so the neutral spelling beat the tool's own prediction. Left: the slot order of the induction
  temps (region*0x44, v*0x70 sort lower in the original), an early reload of DAT_104c03c0, SIB order.
- AnimModel::LiftProbes: WAUTO with real compiles: liftCount+1, hit-1 or hitData-1 alone give 8 (24 before); the nearestHit/restarts tie
  also needs nearestHit+1 or restarts-1 (7); liftCount+1, restarts-1, lastResult-1 gives 0. No honest source found; a local struct
  for restarts/lastResult is a fake type and was dropped.
- Npc_ShockByLink: whatslot's t672 is the spilled index*0x249c temp: register choice (original ebp/edi/spill, ours ebx), not slot order.

## Fable round 4: helpers, callee order, call targets (batch 489)
- Char_SpawnEnemy matches with PackedWeapon(slot), an inline helper with two returns for the weapon field of the
  packed equipment value (the same block stands in bs002_update, bs004_update and scene_frame).
- DamageZone_Update moves into event_slots.cpp after its callee FUN_100119d0 and reads the zone's step directly in
  the wrap test; Char_SpiritUpdate moves into spirit_route.cpp after Spirit_StepRoute, unchanged. With the callee's
  body in the same file cl knows what the callee reads and writes (the original is one translation unit).
  damage_zone.cpp and char_spirit.cpp are gone.
- Call targets the byte comparison masks: char_ground.cpp calls Node::CastSegment2 (0x101aa080) at both sites;
  shadow_ground.h keeps one PlaceShadowOnGround, the CastSegment2 one (the CastSegment copy had no site in the
  original); FUN_10038520 draws everything after the IME label with DrawOutlined.
- Npc_GreetWhenNear (FUN_1000d620 as an inline function) is left for round AZ: the inline body needs one shared
  definition with app_0008.cpp's out-of-line copy. Ideas: scratchpad/fable/IDEAS4.md.

## Round AZ: FUN_1000d620 as one inline function (batch 490)
- key_prompt.h holds the one definition of FUN_1000d620 (KeyPrompt_Show), inline; app_0008.cpp includes it and still
  emits the out-of-line copy (MATCH). Npc_GreetWhenNear 0x100b5550 matches with its two prompt blocks as calls:
  the constant-key calls expand in place, the computed-key ones stay calls, as in the original.
- The written-out copies of the prompt block in field_item_menu_draw, field_update, hud_frame, npc_group_watch,
  npc_route_walk, npc_sleep and npc_wheel are calls again (work/inlsweep.py): byte-neutral, Hud_DrawFrame 9341 ->
  9327, FieldItemMenu_Draw 5936 -> 5933. npc_greet.cpp declares the prompt arrays with other bounds and was left.

## obj_symbols names from the call check (batch 491)
- Seven calls to symbols without an address pair one-to-one with the original's missing call target and are added
  to decomp/obj_symbols.tsv (Game::RegisterEvent 0x100020d0, MeshData::Init/SetRange, EffectManager::LoadDefinition,
  TextureManager::OnLostDevice/ResetFrameTimer, the vector constructor iterator 0x10004650).
- Thirteen more pair with an address obj_symbols.tsv already gives another name: duplicate helpers or wrong call
  targets, for a referent round (MovieFile/KeyTrack ctor and Close, ZeroVec/Vec4 ctor, Resource/Matrix4 dtor,
  ParamVector::operator=/Vec4::Copy, KeyTrack::AddKey/Set, SlotList::Clear/KeyTrack::Free, ScaleMatrix/Scaling,
  AnimModel::SetDropCollider Node struct/class, Vec4::Transform/RotateZ, Texture::Write16/TextureObject::Write16,
  __security_check_cookie/ListBank::ReportError, _atan2/TextureObject::DrawTinted). Nine rows stay ambiguous.

## Round BA: referent clashes (batch 492)
- The 13 name/address clashes of batch 491, decided from the original's call sites:
  - Merged duplicates: ZeroVec into Vec4; the local ScaleMatrix declarations into Scaling (matrix4.h); surface_copy.h's
    own Texture struct into TextureObject (VideoSurface::CopyTo calls TextureObject::Write16 and the 32-bit writer
    0x1014ef20, declared as TextureObject::M_1014ef20); SlotList/SlotLists into NodeExtra (0x10169620 is
    NodeExtra::Clear, MATCH); the SetDropCollider body defined under AnimModel::SetDropCollider instead of
    ModelObject::M_10163e70.
  - Wrong calls: KeyTrack::CopyFrom and KeyBank::CopyTo call KeyTrack::Set (AddKey had no definition);
    TransformPoint is RotatedZ(point, angle) calling Vec4::RotateZ (its caller passes a float angle).
  - Linker-folded functions with identical code (alias rows in obj_symbols.tsv): ~Resource with ~Matrix4 (1013eda0,
    a bare ret), ParamVector::operator= with Vec4::Copy, MovieFile's ctor/dtor/Close/Read/Seek with KeyTrack's
    ctor and GameFile's (MovieFile is 0x24 bytes, GameFile 0x28).
  - Wrong pairings by the check: the /GS cookie check and _atan2 had no obj_symbols rows (added: 101b2a1a,
    101b2b50); CompileStatement and FUN_1000fd50 differ in call counts only by the known layout walls.
- Removing the dead KeyTrack::AddKey declaration from key_track.h breaks char_equipment.cpp FUN_100615f0 (a
  declaration that changes code elsewhere); it stays, with a comment. vec4.h keeps a dead Vec4::Transform
  declaration for the same caution.
- work/call_refs.py writes work/call_refs.tsv even for a partial run: set LOG for partial runs.

## Round BB: KotOR compiler patterns (batch 493)
- scratchpad/tools_eval/REPORT.md's toy-verified patterns swept over the open functions; no match.
- V1 (loop test order) and V8 (`if (++*n != 0)`): no open function has them as residue; ten swaps at the few `&&`
  loop headers were neutral or worse. game_frame's missing `dec mem; jne` is the scheduler moving the branch.
- V2/V4/V5 (lea shape, CSE order of repeated squares, folded reciprocal): the signatures appear only in large
  functions whose diffs are structural, and the small candidates are recorded register/scheduling walls.
- V9 (separate early-return checks vs a ternary): TexturePool_Get (FUN_10148590) 132 -> 125 aligned lines with its
  index check as three separate ifs (the pushes now follow the checks as in the original); the shared exit still
  sits after the first test. V7 (dead z subtract): no site.
- Retire V1/V2/V4/V5/V7/V8 as levers for the current open set.
## Fable round 5 (batch 494)
- Eight matches from scratchpad/fable/ready5 (IDEAS5.md section 2), merged directly:
  - Game::DrawWindowMarks (game_panels.cpp): `m_011c[w]` held in one local used by the bound test, the label index
    and both y positions.
  - FUN_1014b390 (render_reset.cpp): the viewports at 0x10f1fd30 and 0x10f1fd48 are one array `DAT_10f1fd30[2]`
    (render_vars.h, render_on_reset.cpp, texture_bind.cpp).
  - Enemy_IsBusy (enemy_busy.cpp): `DAT_10c66cd8 = 0` before the state is cleared word by word, `atan2f` in both
    talk arms.
  - Map_ResetOnEnter (map_enter_reset.cpp): the seasonal block works out an event code (SeasonalEvent's codes)
    and sets the two flags from it.
  - EffectModel::DrawKeyed (mesh_slots.cpp): one `visible != 0 && frame >= start` test, then `frame++` while
    visible; the `elapsed` local is gone.
  - Save_ReadThumbnail and Save_ReadSlotInfo (save_slot.cpp): the "unused Vec4" was an unused `CharSlot record;`
    (the original constructs its `position` with 0x101ac990 at that frame offset), path buffers of 0x100, early
    returns, and a read cursor in Save_ReadSlotInfo.
  - FUN_10038010 (new unit menu_overlay.cpp): a function missing from the inventory, inside the range given to
    DrawKeyed. inventory_fixes.tsv adds it; DrawKeyed is 0x4d0 bytes. The total is now 1515 functions.
- `ParamVector` (char_slot.h) has a declared default constructor, an alias row of Vec4::Vec4 0x101ac990 like its
  copy assignment. Making `CharSlot::position` a Vec4 instead would lose CharSlot's implicit copy assignment
  0x100357a0 and FUN_1003e710 (they call 0x101acc20, which Vec4 only has as `Copy`), so the full Vec4/ParamVector
  merge waits until Vec4's copy is modelled as its `operator=`.
- Not merged: ready5/crt/*.diff and map_place_characters (partial). Judge what-ifs with work/rerank5.py, not the
  byte diff (IDEAS5 section 4).
## Round BC: Fable round 5 leads (batch 495)
- Call check: work/call_dirs.py now counts CRT functions named in obj_symbols.tsv as callees, and call_dirs.tsv
  covers FUN_10038010. Two real clashes fixed: game_panels.cpp's own `Normalize3` declaration for 0x101b1180 is
  the shared `Vec3_Normalized`; 0x1013edc0 is defined as `TextureManager::Present` (its callers load the manager
  into ecx; obj_symbols row added). Both still match.
- 2j.1 (loop pointer base): Map_PlaceCharacters 852 -> 458 byte diffs, 201 -> 88 aligned lines (ready5 patch and
  the coin scaling before the CharState memset). Scene_RunCommand's 0x1020cb40 base was a wrong member: the 0x7541
  loop tests CharState `zoneType` (+0x10). The effect light bases (+0x13 = `&vertex->alpha`) need the geometry stores
  after the alpha tests, which costs lines; not kept. EffectManager::Step's "floor" hit is a scan artefact.
- 2j.2 (strcpy forms): gimmick_use FUN_1005ecb0, Game_LoadData and It3_ParseChunks all closer (open.tsv C2 notes).
- 2k (flat state table): the original indexes DAT_1020b430 flat (`slot * 16 + word`) at the BossSayLine sites; a
  spelling through element 0's `words` reproduces it but was rejected (indexing past the array, repeated reads and a
  one-expression test chosen for the shape). Char_SelectKind's 16-word loop is not reproduced by the flat form.
  Scene_Reset: one memset of DAT_1021b928 (aligned 46 -> 22).
- ready5/crt: 8 units kept closer; 5 diffs rejected because they change the call target between the `_atan2f`
  wrapper and CRT `_atan2`; the rest raised the aligned diff.
- Fable round 6 (scratchpad/fable/ready6/linkage): FUN_1001b670 declared and defined without `extern "C"` matches
  Npc_GestureWithNeighbour 0x100b9150 (27 bytes off before): under /GX a C++ callee may throw, which changes the
  caller's stack slots. IDEAS6 has the tree-wide what-if (all FUN_ functions as C++).
## Round BD: linkage of single callees, Fable round 5 leads (batch 496)
- IDEAS6 all-C++ what-if rerun on a quiet tree (Fable baseline of 2026-12-16, TAG _jp): 1036 declarations, 0
  matches gained or lost beyond batch 495's; not merged tree-wide. Three open functions moved, each by one callee
  (bisected with `ONLY=... TAG=... work/linkage.py`); those callees are now C++ functions:
  FUN_1001d8b0 (hop_spit_enemy.h, char_effects.cpp) for Enemy_PounceAndBreathe (struct 47 -> 43),
  FUN_10043cc0 (npc_route_walk.h, char_reset.cpp) for FUN_100460d0 (1644 -> 1339 bytes), FUN_1013f8f0
  (game_main.h, engine_1013e.cpp) for Game_Main; Script_SceneCommand also moves (struct 1834 -> 1828).
- Script_SceneCommand case 0x7558 tests the wave-entry position DAT_104c4438[i].x (a wrong member before), which
  also fixes the loop base of IDEAS5 2j.1.
- Field_Update's 2j.1 base: the original clears 0x1020c2b0..0x1020c370 as one table of 16-word rows in a loop
  (stores at -0x40/0/+0x40); the tree has three declarations over that block (dodge_game.h int, soccer_ai.h int[8],
  ui_vars.h DAT_1020c330), so it needs a header round first.
- Map_PlaceCharacters: struct 12 -> 5, aligned 88 -> 40 lines (the CharState memset after the eight zero stores,
  coins before the script code store, the actor clear as a word loop); left: loop-local slots and two byte stores.
- Enemy_StalkAndDashSlash: the slot order follows the order in which each local's reference count reaches 4;
  `delta` reaches it first at the scale block; no honest source moves it (open.tsv D4).

## Round BE lane E1: one declaration for the map work words at 0x1020c2b0 (batch 497)
- Field_Update clears 0x1020c2b0..0x1020c370 with a 16-step loop (stores at -0x40/0/+0x40 from 0x1020c2f0): one
  object of three 16-word rows. The tree had pieces of it under 30 names in 17 headers (an int, an int[8] roster, the
  DodgeObjectState array at 0x1020c2f0, field words). `MapWorkWords DAT_1020c2b0` (minigame_area.h) now holds them all;
  words that mean different things in the field, the dodge game, the football map and Neo Galaxy are union members
  (arrowFrames / kickCleared, cameraPathFrame / ballVerticalSpeed, ...); the obstacle records are
  `DAT_1020c2b0.obstacle[]`, the roster `DAT_1020c2b0.footballRoster[]`, the clear `firstFrameRows[3][16]`.
- Left alone: FootballCelebration DAT_1020c368[5] (football_state.h), DAT_1020c370 (region_view.h) and DAT_1020c3d4
  (neo_galaxy.h) overlap the obstacle records (0x1020c2f0 + 15 * 0x40 runs to 0x1020c6b0) and are still declared on
  their own.
- One object changes cl's behaviour: a store through `obstacle[i]` or a call now ends the reuse of every other word
  (separate globals kept them in registers). Dodge game 4528 -> 4560 bytes (orig 4548) with an unchanged struct
  distance, Field_Update 7986 -> 7459 differing bytes, no matched function lost in the 199 units that include the
  changed headers.
- Removing unused extern declarations from a header moves open functions in units that never use them (Enemy_PounceAndBreathe
  struct 43 -> 64 after field_item_menu.h lost eight): cl numbers the symbols of the unit.
## Round BE and Fable round 7 (batch 497)
- Fable round 7 (scratchpad/fable/ready7, IDEAS7): Helmet_FaceSettings FUN_10014d30 (every arm sets `result`, one
  return at the end: the result variable gets eax), Playback::Play 0x1016a2e0 (the follow-up test written in both
  arms, not-blending arm first), Bgm_CheckHeader 0x10001cb0 (the last twelve key stores in a searched order:
  several orders compile to the original; the comment in the source says so).
- E2: small fills and blocks after the last ret, all closer: Ground_BuildMesh (own loop variable instead of the
  parameter; frame now exact), Char_UpdateByKind (clear order), Map_SetUpTrigger (direct `DAT_10860cec[i + 1].field`
  gives the [ebx + R] addressing), Hud_DrawFrame (`?:` condition written as `&&`/`||` puts the draw blocks after the
  last ret, as in the original: a lever to try on other after-ret walls).
- E3: Map_PlaceCharacters 40 -> 6 aligned lines with one counter for the three loops (all loop slots now equal);
  left: two byte zero stores through al, strcpy operand order, one extra jmp.
## Round BF and Fable round 7 continued (batch 498)
- Fable round 7: Game::OpenWindow 0x100084b0 (the slot search written out once with its own counter; the field
  stores in source order) and Node::FindBone 0x10199380 (a local `Matrix4 matrix` hid the member Node::matrix: the
  last arm now multiplies the member; both clamps written as conditional expressions).
- F1, block layout: ModelBank::PrepareFrame (the light arm tested first, `if (nearCount != 0)`: 222 after-ret
  instructions -> 0, aligned 662 -> 287), Node::Query (`goto childHit` written as inline returns: after-ret 42 -> 0),
  Hud_DrawFrame (block 2 in the original's argument order and double arithmetic: the two tails merge as in the
  original). AnimModel::MoveWithCollisions did not move.
- F2: Map_PlaceCharacters' last walls (byte zero stores through al, strcpy operand order, one padding jmp) and
  Enemy_PounceAndBreathe's zero-register web resisted every honest order tried.

### Round BG and Fable round 8 (batch 499)

- Fable round 8: Map_SelectMovie matched (the chosen point's movie number read straight from its map record).
- G2/G3 (field item menu, probe collide, system/game script commands, zone roamer, model chunks): block order and
  member spellings closer; notes per function in open.tsv.
- G1, block layout levers: a three-way mode chain `if (m == 1) A else if (m == 2) B else C` is laid out A, B, C, but
  `switch (m) { case 1: A; case 2: B; default: C }` gives the original's order C, B, A with tests `dec eax; je A; dec
  eax; je B` (MapCursor_Step; the order of the case labels in source does not matter). A clamp written as
  `MIN(MAX(-128, x), 127)` with function-like macros repeats `x` and the inner test, so the compiled code keeps the
  original's redundant second `cmp eax, -0x80` (Input::ReadControls tail now identical); written as ifs or as one
  ternary cl folds that test. An early `if (flag == 0) { draw; continue; }` ahead of a long block puts the draw first;
  `if (flag != 0) { long block } else { draw }` puts it after (MeshData::Draw). Same for a two-arm colour test in a
  loop (TextureObject::DrawFill: the arm with more code first). Arms with identical code that end in the same label
  are folded by cl even when written out twice, so separate copies in the original must differ in their tails.

### Round BH and Fable round 8 (batch 500)

- Fable round 8: Enemy_StalkAndClaw (`side = angle > 0 ? LEFT : RIGHT`, a SetClawEffectSize helper storing the
  size in each arm, `wait = 0` at the end of both arms), Enemy_StalkAndStrike (the repeat attack as an if/else on
  `variant` with one named count per kind, both 3: written as one statement, `variant` is not read and the divisor
  moves), FontRenderer::Init (pixel buffer allocated and cleared in each arm with its own size; the file fallback as
  `if (opened == 0) opened = file.Open(...)` chains instead of a goto).
- H1/H2/H3, block layout: the heavy arm first and `!= 0` tests moved blocks in Scene_Frame, Enemy_FlockDiver,
  Map18_UpdateFootballGame, Prince_Update, Bs001_Update, FUN_10093cc0 and Enemy_UpdateFighter. A three-way
  `switch` gave Bs001's WALK/LUNGE/SHOUT order. Bs001's attack picks: the original clears the pick register and
  jumps into the table when the first attack's target is too far, so the source sets `pick = 0` there.
  Render_ComposeFrame: coordinates written as expressions at their stores (locals made cl reuse their slots).
- rerank5.measure cuts a function at its lowest same-section DIR32 target, which for a function with a jump table
  is the first case label: its struct number then covers only a prefix. Lane H3's m2.py cuts at the first jump table.
- Headline counts are the count under the rules from batch 500 on: Npc_Greet (file-local Vec4/Character views,
  rule 2) matches bytes but is not counted. Batch 501 (lane I1, below) fixed it with shared headers only.
- I1: Npc_Greet 0x100b8220 matches with only shared headers (anim_model.h, char_tables.h, char_vars.h) when they are included in the order math.h, anim_model.h, char_tables.h, char_vars.h. The earlier ebx / union diagnosis was wrong: the result depends on how many function symbols are declared before the character table (DAT_10db6ee8) enters the compiler's symbol table. Eight unused `extern "C" int dummyN(void);` lines before that global flip the function between MATCH and 5 slot/ebx diffs, and the outcome changes pseudo-randomly with the count (1-4 ok, 5-24 bad, 31-33 ok, 40-48 bad, 63-128 ok, 200+ bad). Unused data declarations do not count. So an include order is a legitimate lever for a function whose only diff is an extra register for a CSE'd global address: try permutations of the header includes before touching the body.

### Round BI and Fable round 8 DrawWindows (batch 502)

- Game::DrawWindows 0x100094e0 (Fable): three source changes take it from 2280 to 15 differing bytes; with /Ow on
  game_draw_windows.cpp alone it matches. No per-file flag added (user decision pending; HANDOFF /Ow lead).
- J1, include order: permuting the project #include lines of 146 units with open functions changed no diff count
  anywhere (project headers include each other, so the declaration order cl sees is almost always the same).
  Npc_Greet (batch 501) was special: its file-local view had no headers at all before.
- J2, loop pointer base: in toy loops cl bases the induction pointer on the second member referenced with a
  non-zero offset, in source order, among references through the pointer; `table[i].field` references do not
  count. The effect light loops (FUN_10187520, FUN_101713f0, FUN_10170580) now write the geometry by index and the
  colours through `vertex`, which gives the original's +0x13 base and its displacement list. Reader-test check
  needed if one of them gets close to a match (index and pointer forms mixed in one loop).
- J3: Scene_Reset `side = 0` before `linkBase += 2` (358 -> 215 bytes). Game_LoadData's `cmp cl, bl` residue is a
  register allocation flip (the original keeps ebx = 0 for the whole function and spills `i`).

### Round BJ (batch 503)

- K3: PlaySEExtended (sound3d 0x100096c0) matched with the work after the second guard written as its `else` arm
  (`if (!g_ready) return 0; else { ... }`): the original keeps the first `xor eax, eax; ret` copy and the ready test
  jumps back to it. Nesting, `&&` and a switch all gave the same 85 diffs.
- K1: Ime_DrawComposition FUN_1015fbf0's last draw was changed to the composing colour from Ghidra's pseudocode.
  Reverted in batch 504: in the original's bc4 != 0 path, `mov eax, [esp+0x40]` (parameter 9, selectedColour)
  then `jmp` into the shared final draw. Ghidra's merge of the paths was misleading; check the listing, not the
  pseudocode, before a behaviour fix.
- K1/K2 walls without a source lever (open.tsv notes): DrawQuad 1 byte (address operand order), Wave_Update 4 bytes
  (reload order after the Matrix4 destructor), Node::UpdateWorld (EH state number of a temporary), register swaps in
  FUN_1000f360, FUN_100211a0, Route_FollowGates, scheduling in Npc_ApproachPlayer and InverseMatrix.

### Round BK (batch 504)

- L2/L3: 12 near-misses (RegisterBuiltin, ProjectPlanarUVs, FUN_1015f4e0, FUN_10034210, FUN_100b4300, FUN_1000cf80,
  AppendQuad, ItemDictionary_Update, Char_RollingBall, Npc_GreetWhenFaced, Kind43_UpdateShots, Event_RunTrigger):
  register roles, scheduling and slot order only; no source lever (open.tsv notes).
- L1: else-after-guard sweep over every open function of decomp (178), decomp_sound3d and decomp_packs (23): each `if (...) return K;`
  with the rest of its block wrapped in `else { }`, and each existing `else` after a returning arm removed (tools in
  scratchpad/l1_else: scan_tails.py, elsevar.py, greedy.py). The wrap changes nothing in almost every function: only
  Npc_RoamZones (aligned diff 1444 -> 1368) and NeoGalaxy_Update (`else` removed before `if (fade == 0x1e)`, 1673 -> 1648)
  moved. shaga_seek, listbank ReadToken, Enemy_PlayVoice and World_HandleTouchEvent have shared return tails like PlaySEExtended,
  but their residue is the push order of the saved registers and register roles, which no `else` placement changed.

### Fable round 9 (batch 505)

- Costume loader FUN_1003b6e0: three sprintf calls in if / else if / else, each passing the costume number, instead
  of one call with a conditional format (Fable: marked lines 82 -> 39). Left: the `costume = 0` reset (zero register).
- Game::UpdateWindows: the sort arrays hold 16 entries (`float fades[16]; int order[16];`) and are filled by a loop
  (1937 -> 1826 differing bytes). Fable's `Step(int &, int)` helper for the scroll counters was left out: a helper
  that only adds is a steering spelling. /Ow makes UpdateWindows worse on every variant (weakens the /Ow lead).
- DAT_10202a48 is DAT_102028e8[LOCKED_PAGE_SLOT] (same bytes); use the array form when tutorial_open.cpp or
  tutorial_page_next.cpp is next touched.

### Lane M1 (batch 506)

- Bs001_Update: the empty `if (DAT_1020b430[index + 1].bs001Aux.m_0004 > 0) ;` is gone; the original has no such test
  in that arm (`mov eax, [hurtLevel]; cmp eax, zero; mov [lastHitLevel], zero; jle`). Bytes unchanged.
- Costume loader: the `DAT_10c655f0 = 0` after `costume = 0` stores the costume register (esi) in the original;
  every spelling (`DAT = costume = 0`, `costume = 0; DAT = costume`, unsigned, a helper) folds to a constant store.

### Lane N1 (batch 507)

- Texture_LoadIti FUN_10174ce0: the ITP magic is read into `format` (the variable that later holds the ITI format)
  instead of `width`, and both ITP magic tests read it: 142 -> 83 differing bytes; a separate `magic` local adds a slot.
- Map17_UpdateMoleGame, Enemy_HoverAndCallStrike, Node::SplitIntoCells, Regions_Build: no lever (open.tsv notes); all
  FUN_ callees as C++ moved nothing in these five units.

### Lanes O1/O2 (batch 508)

- FUN_1005ce80 (attack_start.cpp): the voice sets call one inline PlayVoiceLine(voice, position) with GetTranslation()
  as the second argument; arguments evaluate right to left, so the translation is taken before the random call and
  stays in esi as in the original (struct 111 -> 45). Also the finisher counter read once into a local, the
  `DAT_104c0331 = 0` store before the increment, and `>= 1` compares.
- FUN_10011520 (action_select.cpp): state/step read as the globals directly, the locked test first (struct 31 -> 24).
- O1 (Texture_CreateFromPixels, Node::CollideModel, Node::Query FUN_101a1640, Camera_TrackPathFrame) and area_zone,
  script_operators: register-allocation or zero-register walls, no lever (open.tsv notes).

### Lane P1 (batch 509)

- Shrink-wrapped pushes follow the shape of the early exits. Enemy_SeekShaga FUN_100d2110: the body under one
  `if (frame % 50 == index % 50 && state < 3)` with nested tests and a single final `return 0` stages the pushes as
  the original (369 -> 306 bytes; left: the pair arm's `inc ebx` cross-jumped). Enemy_PlayVoice FUN_100b9bb0: the
  kind chain ends `else if (kind != 0x43) return 0; else slot = 15;` (350 -> 63 bytes; left: push esi one block
  late). Not yet tried on other open functions.

### Round BL (batch 510)

- Map_DrawMovie FUN_1001ed80: 180 -> 5 differing bytes. The fade is one variable (`movieFade *= screenFade`, no
  separate icon alpha: the original shares the slot), `iconCentreX` declared before `iconCentreY`, and the float
  locals declared in the order v1, u1, v0, u0, bottom, right. Left: `lea eax, [esi+0xc]` scheduled before the `right`
  subtraction.
- BL1/BL3: InitTrackedAllocator (pointer-form loop and /GS frame), Game::MarkKilled (induction base event+8),
  FUN_1001b7b0 (fmul folded), FUN_1000fd50, FUN_10016700, EffectManager::Start, DrawStringToPixels, GlyphWidth /
  DrawGlyph (SJIS byte swap), DigitCounter_Update, DrawTextA, CompileStatement (tail merge), the two strafe
  functions: no lever (open.tsv notes). FUN_10016700 moves to struct 0 only when the weight expression is passed
  again as the argument, which re-evaluates it: not kept.

### Fable round 10 (batch 511)

- Enemy_PlayVoice FUN_100b9bb0 matched with the push placement rule: the cooldown test is one `if (a || b || c)`
  around the voice call and the switch, every case ends in `break`, one `return 0` closes the function, and the kind
  chain is `else if (kind == 0x43) slot = 15; else return 0;`. Rule: each `return` reached while a register is saved
  is one exit for it; registers leaving through several returns share one pop block and are pushed together at the
  earliest save point; a register is pushed later only when all code after its first use leaves through a single
  return. Tool: `scratchpad/fable/c2re/pushtrace.py` (HANDOFF lead).

### Rounds BM and BN (batch 512)

- BM (push placement rule on six near-misses): KeyBank::Sample(float) 0x101af960 1069 -> 760 diffs with the count read
  once into `keyCount` (pushes now start with esi; count lands in ebp where the original uses edi). Enemy_SeekShaga's
  pushes already match (left: the pair arm's cross-jumped `inc ebx`). Player_StartAttack and Game_LoadData differ in
  register allocation before push placement; BuildBuffers needs its early return to reach the exit without esi/edi
  saved, no source form found.
- BN (16 low-diff near-misses, 4-116 diffs): no lever; all register/schedule or stack-slot walls (open.tsv notes).

### Round BO (batch 513)

- Route_StepPatrol 0x10029730 1066 -> 923 diffs (record index read before the step length: 10000 lands in ebp as in
  the original). Npc_Lookout 0x100b7b10 916 -> 857 (mode 3 runs its own reactDelay countdown and leaves through
  `finish`, like the other modes). TextureObject::DrawMesh 0x1014ddf0 1087 -> 1066, frame 0x140 as the original
  (constant registers set through a SetShaderVector helper); left: stack slot order of tint/side/params.
- DrawLightKind22: a running `nextVertex` pointer helps only with `other[-1]` written for `vertex` (steering), not kept.
- QueueDraw/QueueDrawFading, DrawQuad (1 byte SIB order), DrawFillAlt, Upload, RunStatements: no lever.

### Rounds BP and BQ (batch 514)

- KeyTrack::Sample(float) 0x101b0240 and KeyTrack::Sample 0x101afe00: `int next = i + 1;` for the spline clamps
  (57 -> 55 and 67 -> 57 side-by-side lines). Left: the `i == count` copy-last tail stays inline in the original
  (the hold test jumps back to it); cl keeps the hold copy instead.
- Round BQ ran whatkey/whatslot/webs on the 15 closest functions (struct distance 0-5: registers or slots only).
  Single key moves that give 0 diffs, with no honest source found yet: Region_WaveVertex 0x100211a0 (`flip`, key 71,
  after the points[point] address web, key 40), face change 0x1000f360 (`index` 24 before `frame` 25),
  Input::ReadControls (`axis` 24 before `this` 139). Not key-order walls (block layout, instruction selection, a
  zero-web split or a loop pad): DrawQuad, Message_DrawLabels, Ime_DrawComposition, UserFolder_FindNt, FUN_10169720,
  FUN_100157b0, Npc_RaiseAlarm, RemoveOwnedBy, RegisterBuiltin, RunStatements.

### Round BR and Fable round 10 (batch 515)

- FUN_1000fd50 (mouse_cursor.cpp, Fable) matched: the sprite arm ends in its own `return 1;` with the arrow test a
  plain `if` (as in the sibling FUN_100225b0), and the script-scene test sets `arrow = 0` through `else` on the mode
  test with the DAT_1032d69c check inside the mode block.
- Enemy_HoverAndCallStrike 0x100ade30 106 -> 38 diffs (whatslot-guided): drift ceiling through HOVSTRIKE_CEILING with
  no `limit` local, the atan2 result in its own `bearing` local, the anchor arm reading `anchor.x`. Left: RotateZ
  argument order, two frame slots.
- node_world.cpp no longer breaks rule 2 (shared node_channel.h types); Node::UpdateWorld still 1 byte (EH state).
- FUN_10034210 (move_sweep): whatslot depth 4 reaches 6 bytes only if the z-block `low` and the ceiling `limit` share
  a slot; no source form. Npc_GreetWhenFaced: whatkey 45 -> 9 needs the switch value six references heavier. Others
  in the band: not key-order walls (open.tsv notes).

### Round BS (batch 516)

- FontRenderer::DrawText 0x101501f0 554 -> 548 (textHeight declared before textWidth). The rest of the struct 12-22
  band (Npc_PerformTricks, FUN_1019b280, Regions_Update, AssignValue, ShadeWaveCopy, Node::Collide, CastSegment,
  Char_RollingBall, Kind43_UpdateShots, HoverAndShoot, KeyBank::Sample(int), FUN_10062e70, FUN_10044b10,
  ClearMarkers_Create, FUN_10051190): no key or slot move reaches 0 (open.tsv notes).
- FUN_100451c0 (route_carrier): its four address-taken outs conflict with every float temporary because the callee
  FUN_1002f320 is compiled elsewhere; with the callee body in the same unit the frame becomes the original's 0xa8
  (816 -> 708 diffs). A unit-structure question, not applied.

### Fable round 10, Playback::Advance (batch 517)

- Playback::Advance 0x1016a480 matched: no `step` or `rewound` locals (the speed cast written in each direction),
  both end checks as one if/else chain, the hold and follow arms written out, and the reverse stop as
  `if (speed < 0 && ...) {...} else if (speed > 0 && ...) {...}` with the same four statements in each arm (two
  different conditions, each with its own body).

### Round BT and two rulings (batch 518)

- FontRenderer::GlyphWidth 0x10145380 matched: the SJIS byte swap builds a separate `shiftJis` local from two byte
  stores instead of writing back into the parameter (also in DrawGlyph, 392 -> 400 bytes left, index kept in memory
  by the original).
- Closer: Game_FrameStep 704 -> 652 (stamp copy walks the first byte of each pixel with offsets 0..11),
  Player_UpdateFrame 2512 -> 2497 (blend sum operand order, named yaw), AnimModel::UpdateFrame 2182 -> 2091 (impulse
  declared in its arm), Ground_Dig sort loop identical (fabs operands, int flag, no extra cellCount test).
- Rulings: FUN_100451c0 stays in its own unit (known limit, open.tsv). Never-used Vec4 locals are kept only where
  the original constructs them: FUN_10062e70 (six Vec4 constructors, two never touched) and Enemy_WanderHopAndSpit
  (four constructors, two never touched), renamed constructedOnly*.

### Round BU and Fable round 10 (batch 519)

- Region_WaveVertex 0x100211a0 matched (Fable): `flip &= 1;` as its own statement and the phase term written
  `(float)flip * 3.1415f` in each of the three angles, no `phase` local.
- Unreduced pixel loops: writing every subscript out in full (`pixels[y * width * 3 + x + k]`, no row or pointer
  locals) keeps cl from strength-reducing the inner loop into a trip count (`mul 0xaaaaaaab`) or pointer inductions,
  as in the original. Bmp_FlipVertical 0x10161200 183 -> 2 (left: the slot of the red byte temp),
  FUN_10161770 298 -> 284, HalveRgb24 313 -> 286. Try it on other loops with a `mul 0xaaaaaaab` trip count.
- Enemy_WanderHopAndSpit: the first of its four entry Vec4s holds the ground height in z (groundPoint); two are
  never touched (constructedOnlyB/C). 4052 -> 3698.
- Gimmick_Use uses the shared inline StoreScriptFlag (2144 -> 2128 bytes); the reload after RaiseLeverEvents needs
  that callee's body visible (game.h), not done.

## Round BV (batch 520): lever limits

- Unreduced-loop lever: a scan of all objects finds `0xaaaaaaab` only in Node::SplitIntoCells (the original has the same trip count) and matched node_mesh_build. HalveRgb24 and Image_HalveRgb already use full subscripts; their remaining diffs are register and spill choices.
- Gimmick_Use: making Game::RaiseLeverEvents/RaiseOpenEvents inline in a header leaves Gimmick_Use unchanged (1359 diffs) and drops the out-of-line copies in app_0003.cpp (two MATCHes lost). Their callee Game::RegisterEvent stays opaque (its body is FlagOwner::M_100020d0 in flag_list.cpp), so cl still reloads DAT_104bf888. Reverted.

## Round BW (batch 521)

- DrawLightKind7/23: the original tests `havePrevious` as a dword (`test eax,eax`, `mov dword ptr [..],1`), so it is an `int`, not a `bool` (struct 74 -> 68). DrawFill: each arm sets texture stage 5 itself, as the original pushes 2 or 0 in each arm before the shared tail (88 -> 84).
- Walls with no honest lever (open.tsv BW1/BW3 notes): World_HandleTouchEvent (ebp save placed at the respawn loop; the original shares the final return), Node::Query (whole Vec4 slots differ, frame 0x158 vs 0x15c), ShopMenu_Draw (a const-0 web hoists xor ebx), Player_StartAttack (target/const-1/DAT_104c0160 webs), Enemy_WispCaster (wisp base key must beat slot base key; the single arm keeps zero in esi).
- Parked lead: Gimmick_Use needs Game::RegisterEvent modelled (HANDOFF lead 13).

## Round BX and Fable round 10 (batch 522)

- Move_SweepToWorld (FUN_10034210) matched: each map-limit block declares its own `float limit` and `float overshoot` instead of one function-wide scratch `limit`.
- Npc_GreetWhenFaced (FUN_100b7360) matched: the wave motion goes into the existing `motion` variable instead of a separate `variant` local.
- Texture_CreateFromPixels (FUN_10175c90) matched: the shared success tail (`DAT_10fdeb90[slot] = 1; return slot;`) is written once after both arms, each failure returns -1 in its own `else`. Lever (reverse of arm tails): when both arms end in the same statements and the keys are a few units apart, write the tail once after the if; each removed copy takes 2 x C per reference off the keys.
- ModelBank::PrepareFrame 1823 -> 1124: `keys[nearCount]` stored with the other three arrays before `nearCount++` (removes a strength-reduced pointer), zero arm first in the light loop, length in its own local, clamp written `reach > 0`.
- Walls (open.tsv BX notes): Enemy_SpitAndCharge (a missing 4-byte local shifts every Vec4 slot), Enemy_LeapAndClimb, SoccerGame_UpdateCpuPlayer (block layout plus const-0 key), Enemy_PodLobber, FieldItemMenu_Update, CollideProbesWithMesh.

## Round BY (batch 523)

- Shared-tail / block-scoped-scratch sweep (BY1): the levers changed no bytes in Route_StepPatrol, TextInput_Update, Char_AreaZone or Game_FrameStep, and made Node::CollideModel and Enemy_HoverAndShoot worse (the original keeps both arms). Enemy_ChaseAndHop: `DAT_11b002c0 = 0` written once after the ground-probe if (2286 -> 2125); its wall is `index` enregistered where the original keeps it in memory.
- Node::QueueDraw is 0x10199e20 (node_queue.cpp); 0x1019a6b0 is QueueDrawFading. In QueueDraw the argument webs view/colour/addColour drop out and const 0 takes ebp, where the original keeps view in ebp; no key-order move fixes it. EffectManager::DrawLight 0x10187520: whatkey/whatslot flat.

## Fable round 10 (batch 524)

- TutorialBook_Open (FUN_1004ed60) matched: the left page's chain is written like the right page's (`if (book) { flag == -1 / flag > 0 && TestScriptFlag / locked } else show`), `found = 0` set after the DAT_102194c0 line, and the three tests after the loop read `book != 0` first.
- Face change FUN_1000f360 matched: the loaded texture is named in each arm (`int texture = LoadIti(...); ...M_10161a20(texture);`) instead of the nested call.

## Round BZ (batch 525)

- Render_ComposeFrame: `MAX(a, b)` spelled `(a) < (b) ? (b) : (a)` (as in the other units) and called `MAX(0.0f, x)` gives the original's `fld 0; fcomp; test ah,5; jp` clamp; right/bottom assigned in the first arm (4555 -> 4457). Left: BLEND/non-BLEND arms cross-jumped in ours, stack temps for the fade quads.
- Node::ParseChunks: the "white" texture check is `strcmp` (the original has `repe cmpsb`, ecx=6). The material-chunk region still differs in order.
- Field_Update: PlaceStartCamera takes `const float &scale` (the second site re-reads DAT_1020344c), swing computed once. A lane reordered two global stores to get `mov byte,0` stores; reverted as steering (the original's order differs).
- Map_SetUpTrigger: whatkey/whatslot flat; the original delays the AddChild result copy at OBJ/IWA. Texture_LoadBmp: our frame uses ebp + `and esp,-8`, the original has none.

## Round CA (batch 526): shaping large drafts

- Hud_DrawFrame: the target ring position is clamped like the original (0x1008dcd0..dd1c: x - 320 to -320..320, y - 16 to 0..480; the ring is drawn 64 either side of x + 324, y + 32). Number arms call once per fade case, the stamina gauge positions branch on `rows == 3`, the fade clamps are `fade < 1 ? fade : 1`. Length 12720 -> 13248 (original 14341), struct 1066 -> 833.
- Script_ValueCommand: the original's early `return 0` exits (state-code ladder, costume count, window picture branch, nearest zone) jump past the common state reset; result-stage clamp evaluated at each use. 13264 -> 13344 of 13452. Header-blocked: 0x4e2c stores (char)value to DAT_104c00be; 0x4e65 stores through a flat int index into the map record.
- Effect hit hook: fade arm first, `away` normalised in place then scaled, one `return hit` after the player-hit chain, spark position by Copy. 20240 -> 20208 of 20188.
- Fuzzy of Hud_DrawFrame and Script_ValueCommand fell slightly (26.85 -> 26.59, 34.18 -> 33.84) because the longer code shifts the byte alignment; kept for the length and struct gains and the ring clamp.

## Round CB and Fable round 10 (batch 527)

- Game::UpdateWindows (0x1000a0b0) matched: the key handlers are flat `if (m_0104 < 0 && ...)` tests, `bool inside` for the third pointer test, and the wrap-around scroll steps go through `int &top = m_0134[w];` (the original re-reads cursor and rows after every step at 0x1000abff/ac06/ac15). The reference local was a judgment call (accepted by the orchestrator; a Step() helper would be steering).
- Bmp_FlipVertical (FUN_10161200) matched: helper recovery. The red byte's stack symbol has size 1 and alignment 4, which only a by-value byte parameter of an inlined function gets, so the swap is the inline `SwapWithMirrorRow(..., red, green, blue)`.
- Enemy_WispCaster: summon state as `if (spawn frame) {twin or single} else if (end)`, matrix products as single expressions, near-range choice as one else-if chain, reveal level read at each test. 13520 -> 13424 of 13417 bytes, diffs 8741 -> 4562, all 326 calls pair up.
- Npc_RoamZones: obstacle-scan locals constructed in the original order (frame 0x1cc -> 0x1bc = original), toPlayer constructed, door-zone test as if/else. Left: jump threading in the map-test chains.
- Hud_DrawFrame: the strip-loop counter starts at -30 (original `mov [esp+0x24], 0xffffffe2` at 0x1008d40b; ours had -1), style-3 label arms and the name/icon block per mode restore the missing calls. 13328 of 14341.
- Script_ValueCommand: 0x4e2c is VALUE_SET_DUG_HOLE_FLAG (`mov byte [0x104c00be], bl`); 0x4e65 stores through `MapRecord::values[row * 4 + column]` (new int view in the union, declared once). All 75 units including the headers keep their MATCH lists.

## Round CC and Fable round 10 (batch 528)

- AnimModel::LiftProbes (0x101643c0) matched: the raise is `probes[probeIndex].z += (float)step;` at all five sites, `hitData` declared in each retry loop, and the side block for a model standing on this one has its own `otherOwner` and `probeIndexCopy` (CollideModel writes through the copy, so the real probe index is left alone).
- FieldItemMenu_Draw: the original has one copy of the command description (0x1003d518), reached from all four command lists, and continues to the end of the page-1 block. The source now ends each list with `goto describe_selected_command;` and has one labelled tail (goto join, orchestrator ruling). Label caption: one DrawOutlined per length case. 2279 -> 2079 instructions (original 2094), diffs 5920 -> 2680. Left: DAT_104c0099 is read with movzx in the original (unsigned char, header), two FUN_1000d620 calls inlined differently.
- Bs003_Update: arena shake (Vec4 + Matrix4 at the Bip01 Neck, Length2D < 600), hit block split per pose with one rand per angle, rock block with references and the unfilled `none` spawn point, all from the original. Calls aligned 357 -> 459 of 588.
- The struct scan truncates our side at the first in-section relocation (a switch table), so a function with a jump table can look hundreds of instructions short (Partner_Follow: 902 counted, 1517 real). Check the full sbs.py listing before choosing a draft target.
- Camera_Update: three call differences left (a missing Vec4::Copy at the eye-goal step, CastSegment/Distance/InRect placement, one KeyBank::Sample).

## Round CD (batch 529)

- Bs003_Update: the pose-3 tail, thrown-shard landing block (0x100e6159, earlier called the flame block), bone burst, state-7 and state-8 shard throws, drift loop and follow smoothing rewritten from the original; all 588 calls pair up, struct 375 -> 209, 4808 of 4813 instructions. The landing block constructs a second Vec4 that is never used (candidate for an evidence-named constructed-only local).
- FieldItemMenu_Draw: DAT_104c0099 is `unsigned char` (game_vars.h; every one of its 26 references in the original is movzx/byte compare/unsigned jump), the label fade is computed once, the caption pointer read after the frame and blink, the scroll reset is `count < 0xe` (original `cmp ebp,0xe; jge`; ours had `<=`). 8368 of 8384 bytes, diffs 2680 -> 1990.
- Camera_Update: the event-camera sample pair is two arms (`ddd4 == 0`, else `cur != last`) as at 0x1016f507/0x1016f812. Left: layout of the retry tail (edi zero register across the loop top), two identical DAT_11018734 arms, two shake loops.
