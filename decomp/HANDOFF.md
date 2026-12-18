# Session handoff

Read this first, then `AGENTS.md`, then the newest sections at the end of `NOTES.md`. This file is complete on its
own: a new session needs nothing else from earlier conversations. Rewrite it at the end of every session.

## Standing instructions (keep this section when rewriting the file)
- **Resumed 2026-12-16** (user via orchestrator, same workflow). Batches 496-498 ran that day; the session stopped
  at the 5-hour usage stop after batch 498 and continues after the reset.
- **When running:** "Focus all tokens on JP. Work nonstop." Choose the next strategy yourself, run Sonnet lanes on
  disjoint files (smallest functions first), gate and push each batch, report each batch to the orchestrator in 1-2
  lines (count and %).
- **Plan limits:** check `mcp__ccd_session_mgmt__get_usage` at cheap moments (between batches, when a lane reports).
  5-hour window >= 98%: finish running lanes, gate, commit, push, start nothing new, then wait with one background
  timer until its resetsAt. Weekly (all models) >= 98%: finish current work, rewrite this file and pause.
- **Human-readable above all:** named constants, a comment on every function (what it does, who calls it), on struct
  fields and non-obvious logic, informative names, early returns, plain loops. Comments describe what the code does,
  never what the compiler does with it.
- **Honesty rules (AGENTS.md; a function that breaks one is not matched):**
  - typed members only, never fixed offsets; each type declared once, in one shared header;
  - no fakematches: no volatile, dummy, padding or filler locals or declarations, no steering comments or
    spellings chosen only for the compiler, no asm, pragmas or preprocessor switches, no meaningless casts, no
    second declaration (alias) of the same object, no file-static globals invented for layout (V3);
  - every call goes to the function the original calls (the byte comparison masks call targets: check with the call
    check below); linker-folded twins are alias rows in `decomp/obj_symbols.tsv`;
  - never commit a lost match; if an honest fix costs a match, make it and report it plainly.
  - Ordinary initialisation of a real, used variable in a natural place is fine (parent ruling, FieldHud_Draw).
    Variable identity with neutral names is fine (minute timer `phase`/`extent`).
- **Repo hygiene:** stage only `decomp*/` files, `progress/jp/`, `NOTES.md`, `symbols.tsv`, `decomp/obj_symbols.tsv`.
  Never stage `docs/symbols_en.tsv`, `decomp/names_od.asm` or `scratchpad/`. Never touch `tools/`, `mod/`, `docs/`,
  the root README, `decomp_en/`, `progress/en/`, `.github/`. No git stash, reset or branch switch. `git fetch` and
  `git merge --ff-only` before push. Kill processes only by PID; leave PID 13720 alone. Ask before installing.
  Commits end with "Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>". Add one CRLF row to
  `decomp/BATCHES.md` per batch (second column = round number; 100 at batch 528).
- **Line endings:** keep each file's own endings; never `sed -i` a CRLF file. Most sources are LF on disk; NOTES.md,
  BATCHES.md and HANDOFF.md are CRLF; char_move.cpp and obj_symbols.tsv are mixed. Process files as bytes. Bash
  heredocs mangle backslashes in Python strings: write scripts with the Write tool. Check that `git diff --stat`
  equals `git diff --ignore-cr-at-eol --stat`.

## Current state (batch 500)
- Last batches: 500 = e40b912 (round BH + Fable round 8, +3: Enemy_StalkAndClaw, Enemy_StalkAndStrike,
  FontRenderer::Init), 499 = 2a5def7 (round BG + Fable round 8 Map_SelectMovie, +1), 498 = f78bac4.
- **Headline = count under the rules** (parent ruling 2026-12-16). Batch 501: 1296 of 1515, 32.32%, and the
  byte count is the same (Npc_Greet fixed with shared headers; include order matters, NOTES I1). Fuzzy 57.53%.
- BATCHES round number: 100 at batch 528.
- C: is nearly full: set TMP and TEMP to `scratchpad\jp_tmp` (E:) before any build, gate or lane, and put that in
  every lane brief. A C1088 "cannot flush" is that, not a lost match. Never delete anything on C:.
- Fable owns (do not touch): node_world_ik.cpp, Game::DrawWindows, Enemy_PounceAndBreathe, Enemy_ChaseLungeAndSpit,
  and the "statement sunk into both arms" sweep over all open functions.
- rerank5.measure is wrong for functions with jump tables (cuts at the first case label); use lane_h3/m2.py style
  cutting (session scratchpad) when judging those.
- Packs / SoundArc / sound3d: 38 of 51 / 11 of 11 / 148 of 159.
- Rule check baseline: 1 of 480 files breaks rule 2 (node_world.cpp, no matched function).
- Call check: clean after batch 496 (only `names` rows: Perspective/PerspectiveMatrix, GetTranslation,
  Player_WalkAlongPath, which are naming gaps, not wrong calls).
- Every function has a source file. Remaining work is near-misses and large drafts (residue per `decomp/open.tsv`
  row; rows carry notes by round prefix).

## Gate (run after every batch; build_all can exceed 600 s, so run it in the background)
1. `python decomp/tools/triage.py`
2. `python decomp/tools/build_all.py --report progress/jp/report.json`
3. `python decomp/tools/check_matches.py` (no LOST line allowed; a renamed symbol shows as LOST + new: update its
   `obj_symbols.tsv` row)
4. `python decomp/tools/rule_check.py` (baseline above)
5. `git diff --stat` equals `git diff --ignore-cr-at-eol --stat`; no `decomp/src/zz_*` files left.
- One unit: from `decomp/`, `cmd //c "E:\\Claude Typing of the Dead\\Gurumin\\gurumin-decomp\\decomp\\build.bat" X.cpp < /dev/null`
  (prints MATCH/DIFF per function).
- Aligned diff of one function: `SHOW=0 python scratchpad/fable/objdiff.py "<absolute .cpp path>" <hex>`.
- Call check: from `scratchpad/fable`, `python work/call_dirs.py` (original's direct calls; it now includes CRT
  functions named in obj_symbols.tsv) then `python work/call_refs.py` (writes `work/call_refs.tsv`; REFERENT rows
  are clashes to fix: a duplicate helper to merge, a wrong call, or a missing obj_symbols row). Set `LOG=<file>` to
  keep the tsv; unit arguments are ignored (it always runs the whole tree).

## Judging changes
- **Judge what-ifs with `scratchpad/fable/work/rerank5.py`, not the byte diff** (IDEAS5 section 4): the byte diff
  compares at fixed offsets, so an early length change makes everything after it "different". rerank5 measures
  instruction histograms: `struct` (registers and stack offsets masked) and `exact`. A change is real when struct
  falls (or struct stays and exact falls), confirmed by the aligned diff. Caveat (lane C3): `rerank5.measure` stops
  at the first jump-table target; session scratchpad `lane_c3/dist.py` cuts jump tables correctly (copy it into the
  repo scratchpad if needed).
- Keep a change only when it reads as code a person would write. Repeated reads chosen to steer register use,
  one-expression rewrites of plain if chains, and indexing past an array's bound through element 0 were rejected
  (round BC).

## Fable material (untracked, `scratchpad/fable/` in the repo)
- Idea lists, newest last: `IDEAS.md`, `IDEAS2.md` ... `IDEAS6.md` (round 6 was running in parallel at the pause;
  read IDEAS6 if it exists). Each lists matches, toy results, tools and next steps.
- `c2re/`: what-if tools for registers and stack slots (webs.py/whatkey.py, slots.py/whatslot.py, xjtrace.py,
  sbs.py). Each reuses a fixed temporary object: one lane per tool at a time.
- `work/`: scans and what-if runners (rerank5.py, form_scan.py, census.py, va_bisect.py, call_dirs.py,
  call_refs.py, whatif_tree.py with `w_*.py` specs, patch_copy.py). `objdiff.py` at the top level.
- `ready4/`, `ready5/` (and later `readyN/`): patches Fable verified. Merge them directly (no lanes) after checking
  each against the honesty rules; don't let lanes edit files that have a patch waiting there.
- Patch format `<<<<` old `====` new `>>>>`: apply with a byte-preserving replace (session script `apply5.py` did
  it: normalise to LF, replace, write back with the file's own ending).

## Open leads (in the order I would take them)
- **Push placement rule (Fable round 10, IDEAS10 2a; replaces batch 509's early-exit lead):** each `return` reached
  while a register is saved is one exit for it; registers leaving through several returns share one pop block and
  are pushed together at the earliest save point. A register is pushed later only when all code after its first use
  leaves through a single return. Enemy_PlayVoice matched this way (batch 511). Tool: `FN=<name> python
  scratchpad/fable/c2re/pushtrace.py <source> "/I../../decomp/src"` prints save and restore points per register.
  Next: Enemy_SeekShaga (306 bytes) and the other push-placement near-misses.
- **/Ow lead: closed, the user ruled out per-file flags (2026-12-17); DrawWindows stays an open near-miss.** Was: Fable's
  source changes take Game::DrawWindows 0x100094e0 to 15 differing bytes (batch 502), and with /Ow
  on game_draw_windows.cpp alone it matches. /Ow tree-wide breaks 162 matched functions, but none of the 36 matched
  functions between 0x10007ce0 and 0x1000b9f0. So that original source file may have been built with /Ow
  (unproven). Weaker since Fable round 9: Game::UpdateWindows is clearly worse with /Ow on every variant. Fable also owns TutorialBook_Open 0x1004ed60.
0. **IDEAS6 linkage lead (Fable round 6; tree-wide what-if rerun in round BD: no gain, not merged):** under /GX an `extern "C"` callee counts as never throwing, so a callee's
   linkage changes the caller's stack slots. Batch 495 merged one case: FUN_1001b670 (npc_route_walk.h,
   char_proximity.cpp) declared as C++ gave Npc_GestureWithNeighbour 0x100b9150 its match (Npc_PerformTricks moved 6
   bytes). IDEAS6's what-if declaring all 1038 `FUN_` functions as C++ gave one match and no losses, but its
   baseline predates 14 edits of batches 494-495: rerun it on a quiet tree (no lanes running) before any tree-wide
   change, and apply only the declarations whose callers the what-if shows moving.
1. **Map_PlaceCharacters 0x1005def0** (map_place_characters.cpp): 6 aligned lines after round BE (one counter for
   the three loops fixed every slot). Left (round BF F2, no honest source found in ~25 orders): two byte zero stores
   to DAT_10467ba0/DAT_102239d0 go through al because the scheduler puts them before `lea eax,[zeroPosition]`; the
   strcpy operand order; one jmp of loop-head padding that follows from the store sizes. Older notes below.
   Before round BD: 458 byte diffs, 88 aligned lines (was 852 / 201).
   ready5 patch applied (record reference bound after the map and condition tests, strcpy, floor as a
   conditional) and the coin scaling moved before the CharState memset (round BC lane C1). Left: stack slots of the
   loop locals, and the zero stores after the memset (original uses eax; ours promotes `xor edi,edi` and pushes edi
   where the original pushes 0).
2. **IDEAS5 2j.1 loop pointer base:** the effect light functions FUN_10187520 (effect_light.cpp), FUN_101713f0 and
   FUN_10170580 (effect_trail_draw.cpp): the original's base is `&vertex->alpha` (+0x13); ours +12/+8/+20 depending on
   which vertex store comes first. Geometry stores after the alpha tests give +0x13 but more lines; six orders tried.
   Field_Update (field_update.cpp, base 0x1020c2f0 ours -64), Script_SceneCommand (scene_command_ids.cpp, +4) and
   FUN_1011d810 (game_frame.cpp, -4) not tried. Scene_RunCommand FUN_10083eb0's base was a wrong member, fixed in
   round BC: the 0x7541 loop tests CharState `zoneType` (+0x10), not `state`.
3. **IDEAS5 2j.2 strcpy forms** (round BC lane C2, all closer, none matched): FUN_1005ecb0 gimmick_use.cpp (aligned
   110/89 -> 96/81), Game_LoadData 0x100cb0c0 game_load_data.cpp (114/94 -> 82/64; left: `cmp cl, bl` zero register
   vs `test cl, cl`), It3_ParseChunks 0x101a58a0 model_parse_chunks.cpp (915/890 -> 676/637).
4. **IDEAS5 2k flat state table:** the original indexes DAT_1020b430 flat (`slot * 16 + word`) in Bs001_Update
   (BossSayLine sites, boss_voice.h) and Char_SelectKind (char_kind_select.cpp). The honest route is a flat
   declaration of the table, not indexing through element 0 (rejected in round BC). Scene_Reset 0x100fb7b0
   (scene_reset.cpp): the DAT_1021b928 memset is in (aligned 46 -> 22); left: the first-state loop's zero register.
5. **ready5/crt/*.diff:** done in round BC (lane C4): 8 units kept closer (rolling_tire, route_carrier, enemy_hop_spit,
   enemy_roam_spit, target_race, node_world_ik last hunk, camera_update first powf, enemy_flock_diver polarAngle), no
   match. Five diffs pointed calls at the wrong helper (`_atan2f` wrapper vs CRT `_atan2`: soccer_ai, anim_move,
   enemy_chase_lunge, neo_galaxy_update, bs005_update) and were rejected; the rest raised the aligned diff. Closest:
   Map15_UpdateTargetRace 0x1007dab0 (struct 9, aligned 213; left: pounce frame chain order and the prologue).
6. **Callee order** (IDEAS4 sections 5-6): a function compiled after its callee in the same file;
   `work/va_bisect.py` finds the callee that matters.
7. **Inline helpers still written out:** `work/census.py`, `work/census_open.out`; npc_greet.cpp's own prompt
   arrays (it declares them with other bounds than key_prompt.h).
8. **Game header round** (the 0x1020c2b0 block is done: `MapWorkWords` in minigame_area.h, batch 497; still on their
   own: FootballCelebration DAT_1020c368, DAT_1020c370, DAT_1020c3d4 overlapping the obstacle records): W3 blockers in NOTES "Round AW" (pad regions, duplicate types, the DAT_104b7200 half).
9. **Vec4/ParamVector:** 0x101acc20 is Vec4's copy assignment (we call it `Vec4::Copy`, void). `ParamVector`
   (char_slot.h, CharSlot::position) exists because CharSlot's implicit copy calls it; it has a declared default
   constructor (alias row of 0x101ac990) since batch 494. Merging it into Vec4 needs Vec4's copy modelled as
   `operator=` without changing every Vec4 assignment in the tree.
10. whatslot leads without source: LiftProbes, 100af1b0 (round BD D4: the slot list order follows when each local's
   reference count reaches 4; no honest source found), 100b9150 (matched in batch 495).
11. **Layout levers from rounds BE/BF** (NOTES "Round BE and Fable round 7", "Round BF"): a `?:` condition written as
   `&&`/`||` (Hud_DrawFrame), the loop- or call-heavy arm tested first with `!= 0` (ModelBank::PrepareFrame, 222
   after-ret instructions -> 0), `goto` tails written as inline returns (Node::Query), sibling blocks whose tails
   differ only in argument order. Session scratchpad `lane_f1/moved.py` listed about 30 more open functions with
   moved blocks (mostly large); recreate the scan if the scratchpad is gone.
12. **Fable round 7 shapes** (IDEAS7): a result variable in a callee-saved register next to early `return K;` in an
   `if (x == K)` chain (Helmet_FaceSettings), per-arm tests (Playback::Play), a search written out once
   (Game::OpenWindow). Fable was sweeping the open set for the first shape.

13. **Gimmick_Use 0x1005ecb0 (parked, parent ruling 2026-12-17):** model Game::RegisterEvent as FlagOwner::M_100020d0's
   body (flag_list.cpp) so callers can see it; inline Raise*Events alone gave nothing (round BV). Revisit only if more
   walls turn out to depend on it (risk to the matched app_0003 functions).

## Levers that matched before (try on any near-miss)
Shared tail written once (Fable round 10, Texture_CreateFromPixels): when both arms of an if end in the same statements
and the keys are a few units apart, write the tail once after the if (the reverse of the arm-tail lever). Block-scoped
locals per block instead of one function-wide scratch (Move_SweepToWorld); reuse an existing variable instead of a new
local when the original has no extra slot (Npc_GreetWhenFaced).
Script flags through the inline `Game::TestScriptFlag` (game_script_flag.h); reads placed before stores in the
original's load order; variable identity; first-reference order for x87 operands; inline helpers with two returns
(PackedWeapon, key_prompt.h FUN_1000d620); callee order in one file; a member read once into a local; a code
variable then an if chain on it; one combined test where the tree nests two; dead block store rule and fills as
loops (IDEAS5 2a-2c); per-arm tails; indexing instead of a stepped cursor; typed float locals; missing conjuncts;
math.h wrappers expanded at each use. Retired: KotOR patterns V1/V2/V4/V5/V7/V8 for the current open set.

## Workflow
The Opus session plans rounds of 3-4 Sonnet lanes. Briefs are generated from the session scratchpad template
(`brief_T1.md` with a `mk*.py` generator; recreate one if the scratchpad is gone: role, read-first list, task,
scope, file locks in `scratchpad/locks/X.lock`, backups, hard rules, short final report). Launch each with
`Agent(model=sonnet, run_in_background=true)` and the prompt "Read your brief at <path> and follow it exactly.",
plus one 45-minute background timer per round. Verify every report against the diff before keeping it, then gate,
commit, push and report.

## Continuation prompt
"Continue the Gurumin JP matching decompilation in `E:\Claude Typing of the Dead\Gurumin\gurumin-decomp`. Read
`decomp/HANDOFF.md` in full (standing instructions, current state, gate, open leads), `AGENTS.md` and the newest
NOTES.md sections. Check usage first and stop at 98% of the 5-hour window. Merge any new Fable `scratchpad/fable/readyN/`
patches directly, then plan rounds of Sonnet lanes on disjoint files from the open leads, judge what-ifs with
rerank5.py and the aligned diff, keep only honest source (no fakematches), gate, commit only your own files, push,
and report each batch to the orchestrator in 1-2 lines."
