# Session handoff

Rewrite this file at the end of every session (keep it short: state, not history). The next session starts by
reading it, then `AGENTS.md`.

## Standing instructions (keep this section when rewriting the file)
- **Autonomous run (user, 2026-11-22):** work without waiting for approval; do not stop to ask questions a sensible
  default answers. When this session's task is done (or it can go no further), rewrite this file, commit and push,
  and end the turn; the orchestrating session starts the next one with the continuation prompt below.
- **Human-readable above all:** no magic numbers (named constants, enums or a comment saying what each value is),
  comments on every function (what it does, who calls it), on struct fields and on non-obvious logic, informative
  function and variable names (rename `FUN_`/`M_`/`DAT_` and `m_XXXX` when the evidence supports a name), early
  returns and plain loops. Comments and names never change compiled bytes; if a readable spelling loses a match,
  keep the readable one only when it is a comment/name change, otherwise record the function in `open.tsv`.
- Hard rules from `AGENTS.md` (typed members, one declaration per type, no fakematches, never commit a lost match).
- **Plan limits (user, 2026-12-02):** check `mcp__ccd_session_mgmt__get_usage` at cheap moments (between batches,
  when a lane reports). 5-hour limit >= 98% (raised by the user 2026-12-10): finish running lanes, gate, commit, push, start nothing new, then wait
  (one timer) until its resetsAt. Weekly (all models) >= 98%: finish current tasks, rewrite this file and wait for
  the user.
- **Nonstop JP (user via orchestrator, 2026-12-03):** focus all tokens on JP, choose the next strategy yourself,
  report each batch in 1-2 lines.
- **Order of work (user, 2026-12-02):** smallest unmatched functions first (app, packs, sound3d by code size), cheap
  Sonnet lanes, a few compiles per function, note and move on.

## Lever rounds (2026-12-03, batches 441-458, +18; Fable rounds 459-463, +8)
- **Standing order (user via orchestrator, 2026-12-03):** "Focus all tokens on JP. Work nonstop." Pick the next
  strategy yourself, report each batch to the orchestrator in 1-2 lines, keep the usage rule.
- Compiler question closed (NOTES "Compiler"): all game code is 13.00.9466; no flag change helps any near-miss.
- Levers that MATCHED (each a NOTES section), try these first on any near-miss:
  - per-arm tails after an if/else join (MoveCursor, Camera_Shift, Enemy_ChasePlayer);
  - index the array instead of stepping a cursor (ComputeBounds, UpdateVisibleCells);
  - typed float locals instead of raw-bit int casts (Save_Write);
  - missing conjuncts visible in the asm (UpdateWorldWithIk `hasCollision == 0`; vector-ctor call vs inline rule);
  - missing final return, out-param block scope, float cast blocks x*-K+y, /Od names, countdown loops.
- Other findings: guarded-block layout (H1), biased induction pointer = second non-zero displacement (L1), slot sharing
  stops past ~2200 blocks (F1; DrawLit still ~240 blocks short, clamp helpers ruled out).
- Ruled out: original TU grouping, EH empty states, EN twins for big drafts, cl inline budget (it was missing source).

## Progress (batch 493, `progress/jp/report.json`)
| Measure | Value |
|---|---|
| Matched | 30.89% of code, 1278 of 1514 functions (APP + Packs + SoundArc + sound3d) |
| Matched under the rules | 30.85% of code, 1277 of the 1278 matched functions |
| Fuzzy match | 56.87% |
| Packs / SoundArc / sound3d | 38 of 51 / 11 of 11 / 148 of 159 |

"Matched under the rules": a matched function counts only when its file declares no struct/class/union and no
`extern` global of its own (`tools/rule_check.py`). Only npc_greet.cpp (1 matched function) and node_world.cpp (0)
still break rule 2.

## Fable ideas (batches 459-463, +8)
The Fable brainstorm session wrote a ranked idea list (`scratchpad/fable/IDEAS.md`, untracked, with its tools). Rounds
V-AA worked ideas 1-15: +8 in batch 459 (math.h wrappers, tails in both branches, a count local, an option struct),
then no matches but many functions closer (NOTES "Rounds V-W", "Round X", "Round Y", "Round Z", "Round AA").
- Declaration entropy is real: header declaration changes can change code in units that never use them. Run the
  full gate after any header edit. Two matches (FUN_100404e0, UpdateDrillLevel) depend on the int externs
  DAT_10c66590/DAT_10c66594 staying in game_vars.h (open.tsv row 10c66590, status cleanup).
- Ideas not yet worked: 11 (compiler entropy: Enemy_AimedShots matches in 20 of 24 runs with five extra real
  declarations before it; needs a policy decision from the orchestrator), 16 (engine unit order), 17 beyond the few
  Y1 targets.
- Rounds AB-AE (batches 464-467, +3): idea 11 is settled by policy (filler declarations are a fakematch;
  Enemy_AimedShots stays open). Idea 2 decides call vs expand of math wrappers and of the vector-constructor
  iterator: a stepped `for` body is rated cold and the code after it hot; a wrapper inside a forceinline helper is
  always expanded (write it at each use). Two separate early returns fix "return blocks in the other order"; an
  if/else with the call in each arm replaces a conditional argument where the original branches (NOTES "Round AC",
  "Round AD", "Round AE").
- Fable round 2 (batches 473-475, +9): `scratchpad/fable/IDEAS2.md` with what-if tools in `scratchpad/fable/c2re/`
  (webs.py/whatkey.py registers, slots.py/whatslot.py stack slots, xjtrace.py/sbs.py tails). Run them before any
  spelling search; the fix is usually variable identity, an arm written out, or case/statement order. Each tool
  reuses a fixed temporary object: one lane per tool. Round AJ: a constant audit finds missing content in big drafts.
- Rounds AN-AQ (batches 476-479, +4): `v.Fill(0.0f)` instead of a zero-holding local, a repeated value inside one
  expression (two temporaries), a named float instead of a chain-assignment temporary; constant audits of most drafts
  over 1 KB (rows carry J1/J2/N2/N3/O1/O2/Q3 notes). Lane file locks live in `scratchpad/locks/`.
- Closest open functions after these rounds: FUN_1004f860 (46 diffs) and FUN_1004f4f0 (463), both only ebx/ebp
  roles; FUN_100e21a0 (704 vs 671 bytes); Plane::IntersectRay (6 bytes, operand order); FieldHud_Draw (10 diffs).

## State
- **Workflow:** the Opus session plans rounds of 3-4 Sonnet lanes (self-contained briefs, disjoint files, scratch dirs
  in the session scratchpad), verifies each report, gates with `triage.py` (both trees) + `build_all.py --report` +
  `check_matches.py` + `rule_check.py`, commits only its own `decomp*/`, `progress/`, `NOTES.md` files and pushes.
  A 45-minute background timer accompanies every round (memory: background-wait-timeout). open.tsv is LF; NOTES.md,
  BATCHES.md, HANDOFF.md and the helper QUEUE.md files are CRLF.
- **Every function has a source file** (no 0% entries left). Remaining work is near-misses and large drafts.
- **Inventory:** game code of APP.dll is 0x10001000-0x101b28df (`gimg.GAME_END`, read by every tool);
  `inventory_fixes.tsv` adds pointer-only functions. CRT stubs, unwind funclets and the sound3d MP3 decoder
  (0x1000a8a0-0x10018fe0) are not counted.
- **Large drafts (ours/original bytes, call-sequence similarity):** effect hit hook 20240/20243 (0.958), NeoGalaxy
  24992/25232 (0.994, frame exact), Prince 31168/31708 (0.989; state dispatch is an if-chain), Enemy_UpdateFighter
  24304/24296 (0.978), Bs004 29152/29926 (0.856), Bs005 24032/23305 (too large; check its __forceinline helpers),
  Bs001 21.8/23.3 KB, Bs002 31.8/32.8 KB, FieldHud_Draw 98%. Residue per open.tsv row.
- **Settled (round 30 U4):** the SetScriptFlag body is written once, as `StoreScriptFlag(Game &, index, value)` in
  `game_set_script_flag.h`; app_0003.cpp's `Game::SetScriptFlag` forwards to it and bs004 expands it inline. Bosses and
  the fighter call Game::TestScriptFlag out of line and must not include `game_script_flag.h`.
- **New levers (rounds 28-30, NOTES):** "Constants in registers (round 28)" (when 0/1/N get a register web, thresholds,
  priority, value reuse); "Round 30 U1" (an inlined small memset keeps its own scratch zero; explicit stores join the
  function's zero web; a local char array of >= 5 bytes brings a /GS cookie); "Cross-jump survivors (round 30)" (toy
  table of which tail copy survives; does not yet explain the originals).
- **Walls that resist source changes:** cross-jump survivor choice, constant held in edi (fighter), fmul operand order,
  pointer kept in edx across a known callee (InverseMatrix, LookAt), stack-slot order near ties.

## Next steps
State at batch 493: 1278 of 1514, 30.89% of code, fuzzy 56.87%; call targets checked (batch 492, alias rows for
linker-folded twins). Rounds AU-BB (NOTES) swept script-flag reads (TestScriptFlag), Game members, first-reference
x87 order, shared scratch variables, typed floats, inline helpers (key_prompt.h, PackedWeapon), callee order in one
file, and the KotOR patterns (retired). Fable round 4 ideas: scratchpad/fable/IDEAS4.md.
1. Fable rounds: merge ready patches directly (no lanes); keep each moved function's comment.
   Judge Fable what-ifs with scratchpad/fable/work/rerank5.py (struct distance), not the byte diff.
   IDEAS5 section 5 next: the loop pointer base (2j.1, the seven functions form_scan.py lists; ready5
   map_place_characters 138 -> 47), strcpy against written-out copy loops (2j.2: gimmick_use FUN_1005ecb0,
   It3_ParseChunks, Game_LoadData), the flat state table (2k: `table[slot * 16 + word]` for Bs001_Update and
   Char_SelectKind). ready5/crt/*.diff are partial: check each in the listing before merging.
2. Callee order: more functions compiled after their callee in one file (IDEAS4 sections 5-6; va_bisect.py finds
   the callee that matters).
3. Inline helpers still written out (work/census.py, census_open.out); npc_greet.cpp's own prompt arrays.
4. Header round for Game (W3 blockers in NOTES "Round AW": pad regions, duplicate types, the DAT_104b7200 half).
5. whatslot leads without source: LiftProbes (8 with a struct the source has no reason for), 100af1b0, 100b9150.

## How the merges were run (reuse)
- Types: `python tools/type_move_driver.py apply <files>` then `python tools/prune_header_includes.py <new headers>`;
  views by hand (write the merged header, cut each copy, rename fields per file, build each file and compare its
  MATCH/DIFF lines with the HEAD version built as a scratch `src/zz_*.cpp`).
- Globals: `globals_driver.py plan|apply`, `use_header_globals.py`, `resolve_globals.py`. A global whose type is
  file-local cannot go into a shared header until the type does.
- Process files as bytes and keep each line's ending; never `sed -i` a CRLF file. Bash heredocs with `\n` inside
  Python strings get mangled on this machine: write scripts with the Write tool. Check `git diff --stat`.
- `check_matches.py` reports a renamed symbol as LOST + new: if the address and count are unchanged, update the
  `obj_symbols.tsv` row (this session: SceneNode/NodeBody -> Node, Bind's ModelRecord -> AnimModel).

## Continuation prompt
"Continue the Gurumin JP decompilation nonstop. Read `decomp/HANDOFF.md` (Standing instructions, State,
Next steps), `AGENTS.md` and the newest NOTES.md sections. Plan rounds of Sonnet lanes on disjoint files, verify their
reports, gate (triage both trees, `python decomp/tools/build_all.py --report progress/jp/report.json`,
`python decomp/tools/check_matches.py`, `rule_check.py`), commit only your own decomp*/progress/NOTES files and push;
launch the next round in the same turn with a 45-minute timer. Keep everything human-readable; no fakematches."
