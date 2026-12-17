# sound3d.dll queue

100 of 117 game functions matched (batch 403). Open functions, closest first (fuzzy % from the build):

- 10003640 ?Open@MmioFile@@QAEHPBD0@Z, 1085 bytes, 98% P3P1: 10 byte diffs = two slot swaps only (datPath/arcPath at 0x140/0x340 swapped, wanted/entry at 0x2c/0x38 swapped); decl order swaps (dat/arc inner->top, arc first, entry first) and operand order of the compare change nothing; no lever
- 10006810 ?PlaySE@SoundChannel@@QAEHPBDHPAM11111HM@Z, 4140 bytes, 92% P2Y3: src_od/sound_play.cpp (/Od): the remaining 4-byte slot at -0x98 is an unreferenced local in the original; not added (dummy local rule).
- 10007840 ?Update3DPan@SoundChannel@@QAEHXZ, 774 bytes, 84%
- 10001630 ?LoadSource@Mp3Stream@@QAEXXZ, 222 bytes, 79%
- 10008790 ?InitTrackedAllocator@@YAXXZ, 254 bytes, 65%
- 10008890 _MixOpen, 1663 bytes, 54% P2Y3: re-read with the helper sbs: the whole stream matches except the single promotion (original ebp=&g_mixerControl, 0x18 immediate; ours ebp=0x18). `&scoreText`-style pointer forms and statement orders already tried; no new lever.
- 10002e70 ?CheckKey@WaveStream@@QAEHPAEHI@Z, 553 bytes, 50% S2b: 1505-evaluation move search over the 31 key assignments from the current order found nothing under 42 diffs. N1: all 435 two-statement swaps of the key order: best 40 diffs (first diff at byte 63 in every near variant: the name[6] and name[3] byte temporaries swap stack slots 0x17/0x18; the tail stores are scheduled differently whatever the source order). P2W2: CheckKey: tail written as `return a && b`, `if (!= || !=) return 0; return 1` and swapped operands (42/42/44 diffs); the original compares sum in eax/ecx, ours ecx/edx; middle block (name[3]/name[6] temp slots 0x17/0x18) unchanged. P3P1: no lever (temps/scheduling in the key block, tail cmp eax/ecx vs ecx/edx; 2 compiles-free review)
- 10001ec0 ?RewindDecoder@OggStream@@QAEHXZ, 421 bytes, 48%
- 10006250 ?FindOrLoadSound@@YAHPBD@Z, 1193 bytes, 41% P2W2: FindOrLoadSound: not retried this pass (known structural difference in the archived arm). U3: size 1200 vs 1193; the original has one more spilled variable (the data-scan pointer in edi has a home at esp+0xc, slot has its home at 0x10; frame 0x238 vs 0x234) and keeps ebp as the function-wide zero, ours gives ebp to slot. Tried: tail copy as `c = path[i]; name[i] = c; i++` (708 -> 668 diffs, same size), pointer/for forms (worse), the oldest-slot search as an inline helper, `unsigned slot`, scan declared at function scope: all same register state.
- 10001710 ?Read@Mp3Stream@@QAEIPAEI@Z, 1226 bytes, 38%
- 10001ce0 ?StartDecoder@OggStream@@QAEHXZ, 470 bytes, 21%
- 10001000 ?GetBaseFileName@@YAXPADPBD@Z: MATCH (round 30 U1)
- 10004c20 ?Read@WaveStream@@QAEHPAEH@Z, 2154 bytes, 13% P2Y1: first 340 lines identical; the difference is the seekPending skip loop: the original schedules `add ebp,0x13e20` (skippedBytes) inside the inlined DecodeNextBlock tail, before its encodeStream test, and keeps `dest`/`remaining` updates in other registers; moving `skippedBytes +=` before the decode call gave 629 -> 593 diffs (not applied).
- 10007dd0 ?Open@SoundChannel@@QAEHPBDHHHI@Z, 693 bytes, 12% P2W1: really 27 diffs (96%): everything matches up to the dwFlags ternary, then ecx/edx are swapped for the rest of the function (the original reuses eax for `lea eax,[eax*8+0x100c0]` and ecx for dwBufferBytes; ours ecx/edx); `(const flags) + (mode == 1) * 8` operand order changes nothing.
- 10001500 ?BuildWavHeader@Mp3Stream@@QAEXPBUWavSourceFormat@@@Z, 270 bytes, 12%
- 10008360 ?Init@SoundChannel@@QAEHPAUHWND__@@PAUIDirectSound8@@PAUIDirectSoundBuffer@@@Z, 673 bytes, 11%

Notes:
- Batch 399: SetListener (ternary fallbacks), ApplyVolume (separate early returns), WaveStream::Close (two identical
  decoder tails the compiler cross-jumps), SetPosition (10007c50; its mangled name was wrong in obj_symbols.tsv).
- IsPlaying: 11 bytes, only a dead `mov ecx,[esi+0x204]` after GetTickCount is missing.
- Update3DPan: instruction-identical; pan lands in frontAngle's dead slot in the original.
- Batch 400: GetPosition (members reread at each use, no caching locals), WaveStream::Tell, WaveStream::Open
  (MmioFile::Seek __forceinline, OggStream ctor in-class without throw()), CheckNameKeyA, MixerControls ctor 10008830
  (added via module.json extra_functions; the function list is now 117).
- InitTrackedAllocator returns int; the original has a /GS cookie with no visible array.
- ProcessCommandQueue (111 bytes): plain g_commandQueue[other] indexing gives the original's .command pointer walk;
  the IPlaySEB tail still differs (original shares `lea eax,name; push; call` across both paths).
- SoundChannel::Open (103 bytes): separate early returns give the shrink-wrapped saves; format field order left.
- Batch 402: WaveStream::Read now 2128 vs 2154 bytes (DecodeNextBlock __forceinline: the third site was missing; only
  four stack slots differ); Update3DPan 85 bytes (windows.h min/max, constants as macros); SoundChannel::Open 52 bytes.
- Batch 403: IsPlaying (dead timestamp check, both outcomes return 0), ProcessCommandQueue (queue entry read in
  place, one IPlaySEB call per branch), OggStream::Read (each branch finishes its own state updates: cross-jumped).
- InitTrackedAllocator: a char[8] local reproduces the cookie exactly, but no real use for one is known yet.
- MmioFile::Open: original has plainPath at 0x140 and datPath at 0x340 (ours reversed); declaration order has no effect.
- OggStream::Read: `lastBlock - skipped + position` compiles as (position - skipped) + lastBlock in ours.
- 
- MmioFile::Open: 10 bytes, only the stack order of datPath/plainPath (all three path buffers have 3 references).
- SoundChannel::PlaySE (src_od/, built /Od /Op-): structurally identical, frame 0x110 vs 0x114 (the /Od slot order with /GS).
- Mp3Stream::Read: the original shares the two "finish a pending block" tails and keeps the early return out of line,
  which suggests a common tail or inline helper in the source.
- WaveStream::Open tests "2"/"3" twice: kept (the binary pairs every suffix as lower/upper case; digits repeat).

## Round S8 notes
- Mp3Stream::Read MATCH. Levers: test `outputUsed == 0` (then-arm inline, else-arm out of line); each branch ends with its own `position += step; lastPosition = position;` (tails cross-jump); statement order inside arms changes store scheduling.
- /Od (src_od) stack slot order depends on local NAMES (hash-table order), not only declaration order; colliding names follow declaration order (first declared = higher address). Unused locals still reserve 4 bytes.
- PlaySE: original has one extra unreferenced 4-byte slot (frame 0x114 vs ours 0x110). A dummy `int spare;` fixes the frame (score 303 -> 121) but is a fake local, not applied.
- Walls: SoundChannel::Open (scheduler), Update3DPan (/Op ternary temp), LoadSource, BuildWavHeader, GetBaseFileName (register assignment), MmioFile::Open (slot order), WaveStream::Read (slot sharing; `file.Read(buf, bytes, 1)` push order improves 146->144), RewindDecoder (esi/edi swap), Init (device spill).

Round H9 (duplicated tails / in-place reads / inverted tests / statement order over the open functions):
- WaveStream::CheckKey: 127 -> 42 differing bytes. The 31 key assignments are order-independent; a move sweep (single
  moves, then random walk) found that swapping key[25]/key[16] and moving key[24] behind key[27] gets the whole first half
  and most of the second byte-identical. Remaining: the CSE temps of name[6]/name[3] (slots 0x17/0x18 and two reloads of
  name[6] in the original) and the final eax/ecx of the checksum compare. Applied (two lines of file_name_utils.cpp).
- BuildWavHeader: instruction-level metric 16 -> 11 with a reordered header store sequence (riffTag bytes, fmtTag,
  waveTag shuffled); not applied: the order is unreadable and still not a match. The original keeps `(WORD)channels`,
  `(WORD)bitsPerSample` in dx/ax and multiplies by sampleRate before the first store; WORD/int locals for them made it
  worse (189-227 diffs).
- LoadSource: all 24 orders of the four format stores and in-place `info.samplesPerFrame` tried; best 36 diffs (bits first,
  then sampleRate/channels), original 47 -> no match; the second hunk (argument registers of mp3_decoder_start) follows.
- MmioFile::Open: datPath/arcPath/lookup declaration order, plainPath at function top: no effect (still 10 bytes, only
  the datPath/plainPath slot swap).
- GetBaseFileName (and Packs ExtractBaseName, same helper): the original keeps baseName in ebx and nameStart/dot/i in
  ebp/edi/esi, zero-stores through the zero register; all 24 orders of the four initialisations and pointer-difference
  spellings of nameStart give the same bytes (ours already emits the pointer-difference form).
- Update3DPan: min/max argument orders (8 variants) are the same bytes; the original keeps the first max() result in a
  float temp (slot 0x1c) before the min compare, ours folds it.
- RewindDecoder/StartDecoder: `for` header, dropped `continue`, pointer locals os/op/vc removed: no change. The original
  tests `headerPackets < 2` before the first iteration (no constant fold) and spills `this` to the stack.
- InitTrackedAllocator: only the unexplained /GS cookie (4 byte slot + xor) separates it; the inlined strcpy("Unknown")
  already matches.

Round H11 (named locals that were temporaries, function-scope address-taken locals, reused variables), no new match:
- MmioFile::Open: moving every non-buffer local, the address-taken tables, `wanted`, `directory` or all of them into the
  block that uses them leaves the same 10 bytes (original low to high: directory, plainPath, arcPath, datPath; ours
  directory, datPath, arcPath, plainPath; declaration order and scope make no difference to the buffer order).
- Update3DPan: `lowClamped` named local, in-place pan, unnamed clamp or volume, min/max swapped: same bytes. The
  original loads the pan into ecx before the first compare and keeps the max() result in a copy at [esp+0x1c].
- FindOrLoadSound: `window` moved into the archived branch (three positions) and one index per loop: same code (the
  original frame is 4 bytes larger; its `slot` lives at [esp+0x14] and the scan pointer is spilled into [esp+0x10], the
  `window` bytes).
- SoundChannel::Open: `stereo`/`startBytes` unnamed or `created` in its block: all worse (the field order found by
  search stays).
- LoadSource/BuildWavHeader/GetBaseFileName/CheckKey/InitTrackedAllocator: no named cast/call temporaries to remove; unchanged.

## Round H12 (slot-order and inline-site levers over the open list)
- _IPlay (0x10009ad0) MATCH. Two levers: (1) `CopyString` is `__forceinline` (a plain `inline` expanded it at the three
  other queue writers but left IPlay's copy a call; the original has the inline `mov cl,[edx]; mov [esi+edx],cl; inc; test;
  jne` loop there too). (2) The integrity compare reads `storedSum != sum || storedMask != mask` (stored value first);
  `sum != storedSum || mask != storedMask` gave the same instructions but swapped the slots of the four address-taken
  words (original ascending: mask, storedSum, storedMask, sum). Declaration order and local names had no effect on
  these /O2 slots; only the operand order of the compare did. The function is not in the 117-function triage list, so
  the module report count stays 101 of 117; the build prints MATCH for it.
- PlaySE (src_od/, /Od): the frame layout is now understood. /Od assigns frame slots by a hash of the local NAME
  (colliding names: first declared = higher address), and puts the /GS cookie just above the first struct in that
  order. A harness (one function with many referenced locals, `cl /Od /GS /FAs`, read the `_name$ = -N` equates)
  shows the order is stable whatever else is declared, so candidate names can be ranked once and chosen. The original's
  function-scope order (high to low) is created, mono, dataBytes, slot, flags, cookie, description, stereo, result,
  unusedFlag, releaseResult; the names dsBuffer, isMono, bufferBytes, index, options, bufferConfig, stereo, ret,
  loopFlag, refs reproduce it (all offsets down to -0x4c now equal the original's). Block locals still differ: the
  original orders block A (soft pan) as region1, region2, size2, lockResult, size1, relativeX, attenuation, frontAngle,
  pi, distance, pan, soundAngle, relativeY and block B as region1, region2, size2, lockResult, size1 (their names
  are not searched yet). PI_FLOAT was one ulp off (0x40490fdb; the original stores 0x40490fda = 3.1415925f), fixed.
  The frame is still 0x110 against 0x114: the original has one 4-byte slot at -0x98, between block B's scalars and the
  DS3DBUFFER, that no instruction references (an unreferenced local in that block). Not added: an unreferenced local is
  a dummy. 324 -> 245 differing bytes.
- Tried without effect: RewindDecoder/StartDecoder with named `buffer` (the esi load moves after the call as in the
  original, but the `this` spill disappears), os/op/vc pointer locals (same bytes), `headerPackets` initialised at the
  top (worse). In the original `this` is spilled and reloaded at every use because vc (ebx), os (ebp), op (edi) and the
  counter (esi) all stay in registers; ours rematerialises `this+const` addresses instead of holding os/vc. No spelling
  found that makes cl hold them.
- SoundChannel::Init: `device` assigned in each branch (`device = &directSound` after the test, as the original puts the
  `lea` inside both arms) matches the first 40 bytes, but cl then folds the shared store and rematerialises `device`,
  where the original keeps it in a stack slot (frame 0x80). Not applied (428 against 434 diffs only).
- _MixOpen: QueryControlId with an out parameter (`*controlId = ...` in each branch, which would give the original's
  store-per-branch) was bigger (1792 against 1696 bytes, original 1663); the original also keeps 0x94 and the control
  address in registers across the sites. Not applied.

## Round H13

- Inventory: 23 missed starts and 15 built-but-unlisted functions added through module.json extra_functions; triage rerun (156 functions).
- New MATCH: 6 ATL thunks, AtlA2WHelper/AtlW2AHelper, Allocate, CTempBuffer/CW2AEX small methods, MmioFile ctor, OwnedText ctor/dtor, Mp3Stream ReadFileBytes/Seek/LoadSource, OggStream::Seek.
- Lever: a referenced in-class inline member gets an out-of-line COMDAT copy even when expanded everywhere, so never-called originals match by referencing it from a matched function. ATL thunks match by taking their address in a const pointer.
- Walls: WaveStream::Read (stack slots, 629 diffs), PlaySEExtended (9 byte diffs, early-return guard layout; forms A/B/C/E/G of the guard tried), MmioFile::Open buffer order, EncodeStream/EncodeChunk/EncodeJpegRgb.
- Not reached: remaining open functions in decomp_packs (no change, 34 of 51).

## Round H14

- New MATCH: WindowHolder::ClearWindow (0x10009400) and WindowHolder::Release (0x10009410), the two uncalled methods (g_window = 0 returning this, and an empty one) in src/sound_window_holder.cpp with include/window_holder.h; 133 -> 135 of 156 (the build counts 135).
- 0x10001210 is MmioFile::Seek (the dead out-of-line copy, mapped in obj_symbols.tsv): all but the register of the final target differ (original keeps the target in edx and does add edx,[esp+4]; ours eax plus a reload). Tried offset+target, target+offset, early CUR test, ternary base: same or worse. 20 byte diffs, the inline expansions keep matching.
- PlaySEExtended: guard forms tried this round on top of A/B/C/E/G: nested ifs with one return 0 at the end, `||` guard, `else if`, ready-first, inline guard helper. The original keeps the FIRST xor/ret block (je L; xor eax,eax; ret; L: ...; je back to it); ours keeps the later copy or puts return 0 last (176 bytes). Not under source control (see NOTES "which tail copy cl keeps"). Unchanged, 9 diffs.
- Not reworked (no new idea): Update3DPan, FindOrLoadSound, SoundChannel::Init, _MixOpen, RewindDecoder/StartDecoder, WaveStream::Read.

## Round H16

- New MATCH (135 -> 138 of 156): MmioFile::Seek out-of-line copy 0x10001210, SoundChannel::Update3DPan 0x10007840, ATL::AtlThrow 0x10001610.
- Seek: each branch adds the offset to its own base (`mmioSeek(handle, baseOffset + offset, SEEK_SET)` for SEEK_SET, `baseOffset + size + offset` for SEEK_END). cl merges the common tail itself (`add edx,[esp+4]` + call), which puts the target in edx. A shared named `target` (assigned per branch, offset added after the join) is a cross-block value and always lands in eax. Same lesson as "write the tail in every branch".
- Update3DPan: the pan clamp is `min(max(-PAN_FULL, pan * SOFT3D_PAN_SCALE), PAN_FULL)` with the product written out inside the macro, no `scaledPan`/`clampedPan` locals. The macros repeat the product; the original's float temp at [esp+0x1c] and its un-folded second evaluation of max() come from that. Named locals (scaled, clamped, in-place pan) gave 85-102 diff bytes; the unnamed expression is byte-identical.
- AtlThrow: the original is MFC's `if (hr == E_OUTOFMEMORY) AfxThrowMemoryException(); else AfxThrowOleException(hr);` (atlexcept.h under `_AFX`). `#include <afx.h>` before atlbase.h in atl_conversion.cpp and atl_string_fakes.cpp reproduces it; ours had thrown a CAtlException.
- GetParam/SetParam (sound_mixer.cpp, not matched, structure closer): master line index test is a `switch` (original `sub eax,5; je; dec eax`), the result is a second local `level` (the original loads the address-taken `value` into esi and negates there). SetParam: the control value buffer is a copy (`controlValue`, address taken; the parameter `value` stays in ebp for the cache store, the cache pointer is a CSE spilled into the dead `index` slot), which made body and registers identical to the original. Left: GetParam register order (original: kind ebp, index esi, slot ebx; ours kind ebx), the original keeps the first `return 0` epilogue (after the mixerOpen success return) where ours keeps the last; SetParam prologue order (`mov eax,ebx; shl eax,6` before the `push esi`) and the epilogue schedule of `*cached = value; return 1`.
- Not closed, new hypotheses tried without effect: PlaySEExtended (`&&` nesting, nested else returns, braces: same 9 bytes or the 176-byte layout), InitTrackedAllocator (a `char label[8]` copied to the global: 55-110 diff bytes, cookie frame not reproduced), MmioFile::Open (all six orders of the three path buffers, with directory before/after them: the buffers sit in first-use order whatever the declaration order; the original has them in reverse first-use order), FindOrLoadSound (the original keeps the zero in ebp for the whole function and `slot` in esi with a stack home; ours gives ebp to `slot` and rematerialises zero), SoundChannel::Open (the 720 orders of the six format stores were searched, best 27 diff bytes (applied: nBlockAlign before wBitsPerSample, was 52), no match; the original loads bitsPerSample into cx right after the nBlockAlign store and moves `mov ecx,9` after it, ours loads it into ax last).

## Round H17 (register-role walls; 138 -> 140 of 156)

- New MATCH: _GetParam 0x10008f30 and _SetParam 0x100090f0 (src/sound_mixer.cpp). Levers, in the order they mattered:
  (1) No `slot` local in GetParam: `kind * MIXER_PARAM_STRIDE + index` is written out at each use (macro PARAM_SLOT; cl
  CSEs it into one web). The named local gave the slot a higher priority than the kind and the kind took ebx; the
  original has index esi, slot ebx, kind ebp. A probe (extra `g_paramValue[slot]` references at the top) shows the gap was
  under one entry-weight reference: one extra reference made the slot outrank the index, none left it behind the kind.
  (2) The control id is never returned from inside the switch: unknown (kind, index) leave `details.dwControlID` at
  MIXER_NO_CONTROL (switch arms are `if (index == VOLUME) id = ...;` / inner switch without `default`), one
  `if (details.dwControlID == MIXER_NO_CONTROL) return 0;` after it. With `return 0` in every default cl kept the LAST
  copy of the shared return-0 epilogue (at the end); with a single check the original's layout comes out (the return-0
  epilogue right after the mixerOpen success block, the handle == 0 path joining the final epilogue at eax = 0).
  SetParam: (3) the guard is two statements, `if (g_paramValue[...] == value) return 0; if (handle == 0) return 0;`; the `||`
  form put `shl eax,6` after `mov esi` and spilled the cache pointer late (271 -> 13 diff bytes); (4) the value copy
  `controlValue = value` comes after `details.cChannels = 1` (its store sits right before the call in the original).
  Rule of thumb confirmed: before touching declaration order, drop the named local that only names a CSE'd expression, and
  turn `return 0` defaults into fall-through to one shared check.
- QuantiseBand (Packs): the roundOffset/reconstructionOffset swap is a near tie. One extra reference to
  reconstructionOffset at the top (any `if (reconstructionOffset == k)`) flips them to the original's roles (round ebp, recon
  ebx), so the gap is below one entry-weight reference; but the unnamed-expression forms `((scale - 1) / 2)` /
  `((quality - 1) / 2)` (hoisting changes, 1665 diffs), a nested-vs-early-return Measure helper, `level == 0` early return,
  and declaring reconstructionOffset first (roles unchanged, only the computation order moves) do not make the flip. The
  pass-two coefficient web also takes ebx where the original gives it ebp (zero constant and the coefficient share ebp
  there). Slot order of the six address-taken sums/counts does not follow declaration order (sums-first and counts-first
  both give counts at 0x10) and is not a function of the local names at /O2.
- _MixOpen: the original keeps &g_mixerControl in ebp (2 uses per site: memset and pamxctrl) and 0x94 in ebx, the import
  pointer in esi, and the 0x18 cbStruct as an immediate; ours keeps 0x18 in ebp and the control address as an immediate
  (ebx = 0x94, esi = import as the original). So an address constant is promoted in the original and not in ours although
  both have two uses per site; not reproduced (no spelling of g_mixerControl/QueryControlId tried so far changes it).
- RewindDecoder: ours has op = esi and the counter = edi, the original op = edi and counter = esi (vc ebx, os ebp equal). The
  counter needs more weight than `op`; `++headerPackets`, `while (++headerPackets < 2)`, unsigned counter, os/op/vc locals
  and declaration order change nothing, an extra reference to the counter after the loops changes the picture (this no
  longer reloaded into edi) without reaching the original. The original also keeps the top-of-loop test
  (`cmp esi,2; jge; jmp body`) that cl folds in ours.
- PlaySEExtended: the original keeps the FIRST `xor eax,eax; ret` (je over it) and the ready test jumps back to it; ours
  keeps the second. Early returns, `else if`, `== 0`, ready-first nesting and a single trailing `return 0` (176 bytes) tried
  again; the sibling IPlaySEB (return -1) compiles like ours, so the zero return in the original is not the same IL.
- GetBaseFileName: original holds baseName in ebx, i esi, nameStart ebp, dotPos edi and stores the memset zeros through
  esi (i's zero); ours uses scratch registers for dotPos and a separate zero. Strlen result into a `length` local,
  conditional expression inside the index and memset-before-initialisers did not move it (135-150 diffs against 139).
- SoundChannel::Open: the 27 diff bytes are scratch-register choices (eax vs ecx for the DSBCAPS flag lea, ecx vs edx
  for the CreateSoundBuffer vtable load and the stereo*3 lea) plus the `push 0` placement; a named `flags` local, the
  ternary flag forms, `!= 2` arm order and `+` operand order leave them unchanged (moving lpwfxFormat is far worse).
- Not reworked (no new idea within the lane): FindOrLoadSound (its archived branch differs structurally, not only in the
  zero constant's register), StartDecoder.

## Round H18

- No change. FindOrLoadSound: the original keeps the address-taken local's fields in registers across calls, ours reloads them; the source shape is unknown. StartDecoder tried without success. WaveStream::Read and _MixOpen not attempted.

## Round H19

- No new MATCH (140 of 156). _MixOpen restructured: the control query is split into PrepareControlQuery + FetchControlId, and FetchControlId stores the id per branch (`*controlId = id` / `= MIXER_NO_CONTROL`, like the original's per-arm stores). The original fetches cdPanAgain with a second FetchControlId only (no second memset/field setup: 10 setups, 11 mixerGetLineControls calls). Instruction mismatches against the original dropped from about 490 to about 170 (remaining are relocation noise and the items below); size 1696 -> 1712 (original 1663), compare_obj diff count 777 -> 802 because the stream is now aligned differently.
- _MixOpen still open: the original promotes &g_mixerControl into ebp (memset base `mov edi,ebp` and the pamxctrl store) and leaves 0x18 immediate; ours promotes 0x18 into ebp and keeps the address immediate. Passing the address through a pointer local or parameter, and putting the pamxctrl store first, change nothing (cl folds the constant). Likely the address constant's memset use is not counted in ours.
- WaveStream::Read: first difference is the original loading decodeHeader.pbDst into edx before the compare in the blockOffset arm (shared by both arms) where ours loads it per arm; a pbDst local, a pbDst+SKIP local, and using `buffer` instead of a `dest` local (the original does have a `dest` local in the dead `bytes` slot 0x70) did not help. Not matched.
- Packs BandStatistics: loop 1 pointer: stepping the index after `run` (`words[wordIndex]; run; wordIndex++`) reproduces the original's schedule (add after `mov cl,al`); the pointer web still takes ecx and `run` ebx where the original has pointer ebx, run ecx (the pointer outranks `run`). Statement-order permutations were started but not completed. `current`/`lagged` declaration order flips the double slots 0x10/0x20 (original: lagged 0x10, current 0x20 is what ours has after swapping, but byte diffs rose 711 -> 717), not adopted.
- DequantizeLevels: records[index][..] and `&records[index]` give byte-identical code to the `rec++` form; the original hoists nine record-field displacements as run-time `records - esi + k` values in a 0x54 frame (ours 0x24), so it has several separate record pointers, not one. EncodeStream: `models->bandModel(index,k)` with a counting-up loop is 336 bytes (320 with the countdown), original 345; no change in shape. InverseWaveletLevel and TransformLevel already use index expressions; not changed (harnesses not needed).

## Round R3

- New MATCH (145 -> 147 of 159): OggStream::StartDecoder (0x10001ce0) and OggStream::RewindDecoder (0x10001ec0), src/ogg_stream.cpp. Lever: restore the loop nest of libvorbis's decoder example that the code is built from. Three nested `while (headerPackets < 2)` loops (outer, page loop with `if (result == 0) break;`, packet loop with `break`) instead of our single loop with `continue` plus a do/while. That explains the original's un-folded entry test (`xor esi,esi; cmp esi,2; jge`), the shared `cmp esi,2; jl top` landing block after the epilogue and the two-epilogue layout: the example's "read more data" step was cut by the authors, so the outer loop has no body of its own. 179 -> 0 and 335 -> 0 differing bytes. With the nest in place, a named `char *buffer = ogg_sync_buffer(...)` followed by `memcpy(buffer, readPtr, ...)` (as in the example) closes the last 11 bytes (the esi source load goes after the buffer call); the pointer locals os/op/vc are no longer needed (`&stream`, `&packet`, `&comment` match). Earlier notes that tried `buffer`, `continue`, os/op/vc and counter spellings all kept the single-loop shape, which is why they moved registers without matching. When a function comes from a known library example (libvorbis, libjpeg, DirectSound/mixer samples), compare its loop nest with the example before touching registers.
- Not matched: SoundChannel::Init (12%) follows the DirectSound sample call order already; the diff is the original spilling `&directSound` (esi) to the stack and re-deriving it, with the primary-buffer/listener block scheduled later. FindOrLoadSound: the zero constant is one long web (ebp) in the original and `slot` takes esi; in ours the per-arm zero webs outrank `slot` (esi/ebx for zero, ebp for slot). A long web has a low priority (weighted refs per live range), so the original's zero web survives only when `slot` is higher; four extra `g_waveCacheAge[slot]` references as a probe did not flip it. No natural spelling found.
- GetBaseFileName: the original gives edi to dotPos and keeps `1 - buffer` in edx; ours puts the hoisted pointer difference in ebp and dotPos in eax. Order of the four initialisers, for/while/do forms and `i = nameStart = dotPos = 0` give the same bytes.
- MmioFile::Open: the three path buffers as one local struct {plain; arc; dat} reproduce the original's reverse first-use order but still leave 8 differing bytes; not adopted (a struct nobody evidences).
- BuildWavHeader: local `WORD channels/bits` and `int rate` in all six declaration orders, with and without an early `bytesPerSecond` temporary: the same instructions (243/246 bytes), the scheduler does not follow the locals.
- Callee-visibility lever (same-unit callees lend register use): checked for FindOrLoadSound (GetBaseFileName and CheckNameKeyA defined ahead in one translation unit: identical code). The helper DLL addresses interleave units (/Gy COMDAT order is the linker's reference order), so address order is not a source order and no function here has a small leaf callee left to move.

## Round R6 (library/sample origin survey; no new matches, 147 of 159)

- Origins: SoundChannel::Open follows the DirectX 8 documentation sample "CreateBasicBuffer" (memset wfx, PCM format, `dwBufferBytes = 3 * nAvgBytesPerSec` = CHANNEL_SECTION_COUNT, CreateSoundBuffer, QueryInterface(IID_IDirectSoundBuffer8), Release); SoundChannel::Init follows the documented primary-buffer / 3D listener recipe (CreateSoundBuffer with PRIMARYBUFFER|CTRL3D, SetFormat, QueryInterface(IID_IDirectSound3DListener), GetAllParameters/SetAllParameters, Play LOOPING); _MixOpen is the MSDN mixer-volume recipe (mixerOpen, mixerGetLineInfo by component type, mixerGetLineControls ONEBYTYPE with a single MIXERCONTROL); the Ogg decoders follow libvorbis' decoder example (matched in R3). WaveStream::Read, BuildWavHeader, CheckKey, GetBaseFileName, FindOrLoadSound, PlaySE are game-specific code.
- Init: declaring `device` unassigned and assigning `&directSound` in each branch (instead of once at the top) reproduces the spill store after `lea esi,[ebx+0x248]` in the create branch (434 -> 428 diff bytes, not adopted: not a match). In the shared-device branch the original still stores through a register (`lea eax,[ebx+0x248]; mov [esp+0xc],eax; mov [eax],ecx; ... mov esi,eax`) where ours folds the store to `[ebx+0x248]`: cl propagates `&directSound` into `*device = sharedDevice` in every spelling tried, so the original's pointer was not a compile-time constant offset there. The rest of the diff is the failure path reloading `*device` from the spill slot (`mov eax,[esp+0x10]; mov eax,[eax]`), the 0x80 frame (ours 0x7c) and the listener block (SetFormat/GetFormat before the listener QueryInterface already in the original's order).
- Open: the remaining 27 bytes are still the scratch rotation (`lea ecx,[edx+edx*2]` for 3 * nAvgBytesPerSec and `mov edx,[eax]` for the CreateSoundBuffer vtable in the original, edx/ecx swapped in ours); not touched.
- S2: MmioFile::Open 10003640 (mmio_open.cpp), cpp_permuter random, 1517 compiles: no state below the base (10 lines: path buffer order and two compare operand orders).

## Round 28 (S3, constants in registers)
- FindOrLoadSound: correction to the earlier note: the original's zero web is split too (ebp for the search loops and the WaveStream arm; in the archived arm ebp becomes the MmioFile handle and a second zero piece starts with `xor ebx,ebx`). The difference lies in the inlined MmioFile members of the archived arm, not in a zero count. A constant web counts about half its uses against variable webs (NOTES 'Constants in registers (round 28)').

## Round 30 U1 (constants in registers applied to the helpers)
- GetBaseFileName MATCH (224 bytes). Two levers: (1) the 8-byte clear is written as one 64 bit store
  (`*(__int64 *)baseName = 0`, two dword stores), not `memset(baseName, 0, 8)`: the inlined memset zeroes through a
  scratch register (`xor ecx,ecx`) and leaves `baseName` as an edx/ebx pair; the explicit stores make baseName a
  register web (ebx) and the zero web lands in esi with the loop counter. Two `*(int *)` stores or `((int *)p)[k]` give
  the same bytes. (2) The initialiser order decides which variable takes the first zero register: `nameStart = 0;
  dotPos = 0; i = 0;` matches (all six orders tried; declaration order is irrelevant). The earlier note "all 24 orders
  tried" had only varied the order with the memset call in place.
- BuildWavHeader: `DWORD sampleRate = format->sampleRate` read first (the original loads it into ebx before the block
  align multiply, then reuses ebx for the constant 2): 239 -> 204 differing bytes. Not reached: the original loads
  channels and bitsPerSample as 16 bit values (`mov dx,[edi+4]`, `mov ax,[edi]`, then movzx), computes dataBytes
  before them, and keeps the byte rate (eax) across the 'F' stores. 48 combinations of WORD/DWORD locals, byteRate
  local, initialiser order and dataBytes position all stay at 10 differing lines.
- InitTrackedAllocator: (a) the cookie: a local char array of 5 or more bytes gives exactly the original frame (push ecx,
  cookie xor, check at the end); arrays of 4 bytes or less get no cookie. The compiler removes an unused array
  entirely, so the original had one whose uses all vanished; no use is known, so none is added. (b) The second residue
  is a zero web: the original keeps zero in eax from the `rep stosd` through the names loop (`mov [edx],al`) to the
  last counter store, with the loop pointer in edx; ours rematerialises zero in edx after the loop and gives the loop
  pointer eax (the byte store in the loop is an immediate store in ours, so the web ends before the loop). Tried: all
  72 statement orders of the table clear, names clear, label copy, counters, flag and hook stores (best 25 differing
  lines vs 29), nine loop spellings of the names clear (index, pointer, do/while, reverse, `*g_allocNames[slot]`,
  fused with the table loop): none keeps the zero in eax.
- PlaySEExtended (2026-11-30): loop index declared before the loop (`int channel;`, as in the matched IPlaySEB) gives the same 9 differing bytes.
- Lane V2 (2026-11-30), no new match, 148 of 159:
  - BuildWavHeader: `dataBytes` as the first statement together with the totalBytes/riffSize stores before the 'F' stores reproduces the original prologue (esi computed between `push esi` and `push edi`, 204 -> 197 differing bytes) but moves the totalBytes and byte-rate stores; the original keeps them after 'R','I'. The 16 bit loads `mov dx,[edi+4]; mov ax,[edi]; movzx; movzx` never appear: toys with WORD locals, casts, single/double use, operand order and a store of the same WORD all give `movzx reg, word ptr` (cl folds the cast into the load). Not applied.
  - SoundChannel::Open: the remaining 27 bytes are the lea destination. Writing the flags as `A | B | C | (mode == 1) * LOCSOFTWARE` gives `shl eax,3; or eax,0x100c0` in eax and every later register matches (6 differing lines), but the original has `lea eax,[eax*8+0x100c0]`; the `+` forms give `lea ecx,[eax*8+...]` (rotated registers after). Tried: `+` with constant first/last, DWORD cast, `?:`, a named `software` local at the top and in the else block, a `flags` local in the else block (same as baseline), a `flags` local merged over both arms (lea eax in place, but the arm 1 store joins: worse).
  - CheckKey: moving key[16] and key[24] next to key[25] and key[20] (the original store order) = 127 differing bytes; the mismatch is the CSE temps, not the order. InitTrackedAllocator: `memset(g_allocTable, 0, sizeof g_allocTable)` for the table clear gives the same bytes as the loop; cookie and eax zero web unchanged.
- s15: PlaySE (src_od/sound_play.cpp) rebuilt with /Od /Op-: still 245 differing bytes, only the unreferenced 4-byte slot (frame 0x110 vs 0x114); no source change.
- T4: SoundChannel::Open (27 bytes, class (c) scratch registers): the three description stores in the other five orders (bytes/format/flags) are 390-398 diffs, `CHANNEL_SECTION_COUNT * nAvgBytesPerSec` is identical (27), flags written `A | B | C | (mode == 1) * LOCSOFTWARE` is 339. MmioFile::Open (10 bytes, class (c) stack slots): swapping the archive-name compare operands gives 12 (cl keeps `wanted` in the register whatever the source order: in the original the register holds the slot at 0x38, so wanted/entry sit in the other order), declaring `entry` before `wanted` is unchanged (10), comparing `lookup.name` directly is worse (555). Path buffers 0x140/0x340 still swapped.
- P2W3: PlaySEExtended with PlaySE+Leave+return -1 inside the loop (the original's two tails) compiles to the same 192 bytes (cl merges the tails); the guard layout (first xor/ret kept) is unchanged. MmioFile::Open: swapping the wanted/entry declarations or the `==` operands does not change which operand sits in the register (original loads entry.word[0] into edx and compares with memory wanted; ours loads wanted); path buffers: original datPath/arcPath slots swapped (0x340/0x140) relative to ours.
- P2W4: InitTrackedAllocator: no new lever (cookie needs an array whose uses vanish; zero web in eax vs rematerialised edx); BuildWavHeader: the 16 bit `mov dx,[edi+4]; mov ax,[edi]` + movzx pair appears in toys only when a WORD local is live across several uses (then it sits in si/di); with single-use WORD values cl folds the cast into `movzx r, word ptr`; the original's pair has no local that survives, so the source form is unknown (not applied); SoundChannel::Init: not retried (documented spill/schedule wall).
- P3P4: InitTrackedAllocator: `char label[8] = "Unknown"; memcpy(g_allocUnknownLabel, label, sizeof label);` reproduces the /GS cookie frame and the two-dword label load (160 bytes, 45 diffs at best over all 120 orders of table/names/label/counters/flag); still the zero web (original keeps zero in eax through the names loop `mov [edx],al`, ours an immediate store and a rematerialised edx) and 7 extra bytes; not kept (a dummy copy source). SoundChannel::Init and FindOrLoadSound: no lever.
- P3P3 (pass 3): PlaySEExtended: two more layouts (`if (muted == 0) { if (ready) {...; return -1;} return 0; } return 0;` and `if (muted != 0) return 0; if (ready) {...; return -1;} return 0;`) both give 176 bytes but keep the xor/ret LAST (85 diffs); the original keeps the first xor/ret and the ready test jumps back to it, as before (source restored, 9 diffs). BuildWavHeader: WORD locals for channels/bitsPerSample, `(WORD)bits * (WORD)channels` operand order and `dataBytes` first all compile to the same 272 bytes (cl commutes the product and folds the casts into movzx loads; the original loads dx/ax with 16-bit moves and computes dataBytes before the format loads); not matched, source restored. SoundChannel::Open: reviewed, the 27 diff bytes are still scratch-register choices (lea eax vs ecx, vtable edx vs ecx); no lever, not recompiled.
- K2 (2026-12-03): PlaySEExtended: `if (muted == 0) { if (!ready) return 0; ...; return -1; } return 0;` = 176 bytes, 85 diffs (xor/ret last); ready-test-only nesting and a `while` loop form keep 9 diffs; toys (/tmp-style scratch, same flags) show every guard shape (two early returns, `||`, do/break, nested, result variable) puts the merged `xor eax,eax; ret` AFTER both tests, while the original keeps the first inline copy (ISetSEVolume keeps its first guard inline only because its second guard has a different tail: pop esi). CheckKey: tail as separate ifs 82 diffs, nested ifs 49, original asm order of the last 12 key stores 127, named name-byte locals n0..n7 538, key[0] moved after key[5] 314: the 42 diffs (name[6]/name[3] spill slots 0x17/0x18 swapped plus the tail stores) are unchanged. SoundChannel::Open: shift form `((mode == 1) << 3) + C` 27 (same), `?:` form 353, separate `+` terms 27, constant first 27, `|` mixes 335: the lea destination (eax vs ecx) stays. MmioFile::Open: all three path buffers declared at function scope after `directory` (plain, arc, dat): still 10 diffs, slots stay in first-use order.
- Round U1: BuildWavHeader (diffs 204, size 272 vs 270, unchanged): an inline helper with WORD parameters (channels, bits) or (rate, channels, bits) in right-to-left order, a byteRate local computed before the header stores (store order then matches the original: bytesPerSecond after 'R','I'), WORD locals bits/channels, a sampleRate local before or after dataBytes: the `mov dx,[edi+4]; mov ax,[edi]; mov ebx,[edi+8]` loads still fold into `movzx r,word ptr [mem]` and no ebx is used (the original's ebx holds the rate, then the constant 2 for both channels stores). Wall kept, source restored.
K3 (2026-12-16): PlaySEExtended 0x100096c0 MATCH: `if (g_seMuted != 0) return 0; if (!g_ready) return 0; else { lock; loop; unlock; return -1; }` (an explicit `else` after the second guard keeps the FIRST xor/ret copy; the plain guard form, nesting, `&&` and a switch give 176 bytes / 85 diffs). Lever for other 'original keeps the first tail copy' walls: write `else { rest }` after the last early return. Not closed: CheckKey (tail as `else { return 0; }`, result variable, else-if chains: 42-84 diffs, unchanged best 42), SoundChannel::Open (local `memoryMode` copy, braces around the else arm, flag spellings: 27 unchanged), MmioFile::Open (still plain/dat swapped, 10), ExecPack (not retried), SoundChannel::PlaySE (slot -0x98 is an unreferenced local; not added, dummy local rule).
- BL1: InitTrackedAllocator: names loop as a char pointer walk, do-while, one shared loop variable, one combined loop, flat offset loop: 62-67 diffs, loop stays index form (jb, not the original's pointer form with jl); counters/flag before the label copy: 128 bytes, 48 diffs but the cookie frame is still missing. No change kept.
