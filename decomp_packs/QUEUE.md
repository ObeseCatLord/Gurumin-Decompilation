# Packs.dll queue

Lanes are disjoint by file. Sizes are real extents (bytes). "fp" = x87 instruction count.

## Status after round H11 (34 of 51 matched)

Matched: PackFile ctor/dtor/Tell/Seek/Open/Read/Write, BMPLoad, BMPSave, ExecUnpack, PutZeroBit, PutOneBit, EncodeStart,
PackBlocks, PackLevels, EmitBit, EncodeBit, ConvertBgrToPlanes, EncodeBandPlanes, DecodeSignedValue, DecodeJpegRgb, GetBit,
AdvanceOverToken, StoreCoefficient; batch 399: GetBits (unsigned short accumulator), PackPlanesToWords (carry bits kept
in unsigned short locals), ReadStreamHeader (declaration position of `consumed`); batch 400: PutBits (the original
inlines PutZeroBit but calls PutOneBit), UnpackRecords (no byte-typed `moreChunks` local); batch 401: MMV3 (block-scoped blockOffset), DequantizeBand
(scaledLevel hoisted), DecodeChunk (`while (true)` outer loop: see NOTES "Inline sites"); batch 402: BMPPack
(LevelModelSet is one 288-byte array: the /GS cookie; one-pass attempt loop kept by the original).

Open, closest first (diffs from build output; all register/slot residues unless noted):
- 10005a40 EncodeJpegRgb (40: ours biases srcRow by +2; rowBuffer/stride swap ebx/ebp), 10005470 SaveJpeg (130, same loop)
- 100060a0 ExtractBaseName: MATCH (round 30 U1), 10003490 ToRgbBytes (231)
- 10003bb0 QuantiseBands (96 lines: original frame 0x30 vs 0x2c, band offsets spilled to dead argument slots) P2W2: QuantiseBands: not retried this pass (known wall: right band derived from the diagonal's run-time difference); no new lever applies. U2: `rightBand = (BandModel *)models` (no change), and one band taken from `models->bandModel(levels - level, k)` per iteration while the other two step as pointers (496/480/480 bytes, 381/375/371 diffs, all worse than 464/311). The original keeps three unfolded invariants (models - bottom0, +0x18, scales/widths minus heights) in spill slots F+0..8; cl folds every spelling of bandModel(0, k) into constants. No lever.
- 10004540 EncodeBand (180 lines: consumed/position on the stack, count in edx), 100019d0 QuantiseBand (frame 0x4c vs 0x48) S6: ours also keeps count in ebx before the loop (original loads it from the stack for the call and the first test: no web); position/zeroRun slots swapped (0x3c vs 0x10); operand order of the offset expression and local declaration order change nothing. P2W2: EncodeBand: not retried this pass (count/position in memory, model in edi); no new lever applies. P2Y4 (100019d0): declaring errorSum* before count* (857 -> 863 diffs, sums stay at 0x1c; slot order follows reference counts, not declaration order here) not kept. Left unchanged.
- 100015c0 WriteStream (register rotation), 10004e50 EncodeStream (119 instr; band[1] is the induction pointer) S6: the original computes the first quality byte index (inc [length]) before the `quality == 0x10000` branch (the register rotation starts at edi); a ternary value moves the inc but becomes branchless (sete/and), the original is a jne over xor eax,eax. P2W2: WriteStream / 10004e50 EncodeStream: reviewed against the original again (EncodeStream keeps bottom band in ebx, right/diagonal as models-ebx run-time offsets); not retried, no new lever applies.
- 10001000 BandStatistics (1488 vs 1470: ebx scratch then re-zeroed; previous in edi) P2W2: BandStatistics: not retried this pass.
- 10002180 TransformLevel: transcribed in the original's shape (23 named window locals, 12 column pointers), behaviour P2Y4: stride multiples as named locals declared after halfWidth/before it (2355 -> 2413 diffs) and as inline `N * stride` expressions (2416 bytes, cl no longer hoists them all; 2304 diffs) both worse; the original computes strides in the order 3,9,10,11,13 (spilled) then 6,7,5 and loads stride (5th arg) first. Left unchanged.
  checked against the loop version on 400 random planes; 2576 vs ~2976 bytes, register/slot allocation differs; s13: re-read only (frame 0xa0 original with spilled column offsets; no cheap lever)
- 10003e60 DecodeBand: MATCH (round H11, see below)
- 10006e90 ExecPack (403: reload block before the loop top, two epilogues), 10006a40 EncodeChunk (510: the original
  also expands PutOneBit once at the match flag; run length in eax)
- 10004a70 BMPUnpack (761: original caches the GetTickCount import in edi, data in ebp)
- 10004120 DequantizeLevels, 10004830 DecodeLevels (original frames larger, hoisted address temps)
- 10002d20 InverseWaveletLevel: transcribed as two hand-expanded passes (checked on 60000 random planes); 1296 vs 1338
  bytes, frame 0x34 vs 0x40
- 10006a40 EncodeChunk: all but the candidate-search loop identical once PutOneBit expands at the match flag (only an
  open-coded copy does that honestly-looking; not adopted); 10003bb0 QuantiseBands / 10004e50 EncodeStream: the original
  keeps three hoisted pointer differences, ours folds right and diagonal

Notes: encoder globals (0x1003afe0..) and decoder globals (0x1003b008..) are separate variables; the scan tables
`g_scanColumn/g_scanRow` (0x10038040/440, packer) and `g_blockScanX/Y` (0x10038848/c48, unpacker) are separate too.
Globals are extern only (relocations are masked). Helpers need external linkage for compare_obj to see them.
Declaration position of a later-initialised local changes register assignment; try it before expression rewrites.
A permuter adapter for this tree: compile.cmd/score.py pointed at decomp_packs (see ../tools/gurumin_permuter).

Round H9 (duplicated tails / in-place reads / inverted tests applied to the open functions; none newly matched):
- ToRgbBytes: the original's three low-clamp stubs (`mov reg,0x10000; jmp tail`) sit after the ret and the high-clamp
  path falls into one shared store tail. Tried: `<=` first with else-if, nested ternary, early returns, a store helper
  that puts `out[(*pos)++]` in each branch: the layout stays "else arm inline after a jmp", so the stub placement is not
  reachable by arm order. Register residue as before (outPosition ebx vs esi).
- EncodeJpegRgb: the original copies from[0], from[1], from[2] without a bias; ours biases srcRow by +2 (ecx-2,-1,0)
  whatever the inline loop spelling (for/while/countdown/indexed/end pointer, const source, store order of srcRow/row).
- DecodeBand: in-place dx/dy reads (133 diffs), local for by, unsigned i, do-while: all worse or equal; the scan index
  stays in edx (original ecx) and blockY/i swap slots.
- ExecPack: loop-exit return written inside the loop (`if (chunksLeft == 0) return packedSize;` with `while (true)`) and
  150 random orders of the stream setup statements do not change the first difference: the original stores
  `stream.reserved = 8` as an immediate after `mov eax,8` (packedSize) while ours shares eax.
- EncodeStream: one induction `band` with band+1/band+2 shortens the code (352 -> 320, original 345) but diverges more;
  original keeps two hoisted band differences plus the width/height difference, with an 8 byte frame.
- DecodeLevels: reordering the three offset/width/height statements changes nothing.
- Method note: store/statement order was searched with an instruction-level metric (sbs `*` lines); only the sound3d
  key/header functions respond to it.

Round H11 (named-local-vs-temporary rule, early-return tails, parameter reuse):
- DecodeBand MATCH (34 of 51). Two levers: (1) `dy` is not a named local: `blockY + g_blockScanY[i]` is written in the
  bounds test and in the store index (a named dy was the "i/blockY slot" swap); (2) the clamp tail of the inlined
  ProbabilityFromScale is `if (probability > ARITH_PROB_MAX) return ARITH_PROB_MAX; return probability;` (early return,
  not an assignment). With the assignment form the compiler reloads the scan offset `i` after the clamp; with the early
  return it reloads it right after the division, as the original does. Also `magnitude` is its own local instead of
  negating `coefficient` in place (neutral for the bytes, no reused meaning). Same trick did nothing for ToRgbBytes
  (SampleToByte: else-arm early return folds 0x10000>>7 to a constant and moves further away), BiasByte,
  RoundingOffset or QuantiseCoefficient.
- QuantiseBand: `scale *= QUANT_DIVISOR_PER_SCALE` reuses the parameter (the original keeps the divisor in the dead
  `scale` argument slot, [esp+0x7c]); 1248 -> 929 differing bytes. Still open: the original frame is 0x4c (ours 0x48),
  the error sums sit at 0x10..0x18 and the counts at 0x1c..0x24 (ours the other way round), 1954 vs 1904 bytes.
- No effect: ToRgbBytes without the named sample/plane locals, EncodeJpegRgb/SaveJpeg with `row` in the loop, inline
  stride, `src` advanced directly (the +2 bias comes with srcRow being merged with the inner loop pointer);
  BandStatistics second slope as its own local (worse); DequantizeLevels record lookup by `levels - level`;
  QuantiseBands without `right`, with scales built through a `half` local.

## Round H12 (QuantiseBand frame, early returns)
- QuantiseBand: frame is now 0x4c as in the original (was 0x48) and the double slots (divisor 0x44, strength/sharpness
  0x4c, temporaries 0x3c/0x54) match. Lever: the strength `divisorValue / 20.0` and the sharpness derived from it are
  one `double` (`sharpness = divisor / 20.0; sharpness = (16 - log(sharpness) / log(2)) / 16;`); a separate named
  `scaleValue` let the sharpness take the dead plane-pointer slot 0x34 and cost 4 bytes of frame. Unnamed (inline
  `log(divisorValue / 20.0)`) is worse (the division result is pushed with `fstp [esp]`, the original uses a named
  slot). 929 -> 863 differing bytes.
- Still open there: (1) roundOffset/reconstructionOffset swap ebp/ebx (original: roundOffset ebp, reconstructionOffset
  ebx; declaration order, init order and unnamed expressions do not move it); (2) the error sums sit at [esp+0x1c..]
  and the counts at [esp+0x10..] in ours, the other way round in the original (declaration order of the six
  variables has no effect; `int errorSum[3]; int count[3]` puts both groups at the top of the frame, worse);
  (3) the original zeroes the quantised level in ONE shared stub (`xor ecx,ecx` after the final jmp, reached by
  value == 0, level < 0 and level > 0), ours emits three stubs; early returns, `level = 0` first and arm order did not
  merge them. BiasByte results assigned straight to model->plane[].bias (no reuse of errorSum) is shorter than the
  original (1888 against 1954), so the reuse stays.
- ExecPack: unchanged (the original keeps `stream.reserved = 8` as an immediate after `mov eax,8`).

## Round H13

- No new matches (34 of 51). EncodeBand, WriteStream, TransformLevel, InverseWaveletLevel, QuantiseBand(s) and the rest were not reworked this round.

## Round H14

- Inventory check (same method as H13 on sound3d): no function start is missing (every 16-aligned address after padding that is not listed sits inside a function, after loop-alignment nops, none after a ret), no gaps between listed functions and the next start, and every compared symbol of the five objects is one of the 51 listed functions. The objects also hold unlisted static helpers (LowPassSum, PutByte, CopyRowRgb, ...); the original expands them, so they are not extra functions. No module.json change.
- EncodeStream: the three band pointers (right/bottom/diagonal) as declared in the source; the original keeps the bottom band in ebx and holds the other two as spilled offsets from it (-0xc and +0xc, computed at run time as models-ebx...) plus the heights-widths difference, in an 8-byte frame (sub esp,8 after the coder setup; ours push ecx first). All six declaration orders of the three pointers, with the increments in the same or the source order, change the length (352 or 320 bytes against 345) but not the shape: 244-271 diffs. No match.
- EncodeBand, WriteStream, TransformLevel, InverseWaveletLevel, QuantiseBand: not changed (no new idea; behaviour harnesses not needed since no source was touched). 34 of 51.

## Round H15 (EncodeBand, WriteStream, QuantiseBand and others; no new matches, 34 of 51)

- WriteStream: the Put* helpers are macros (value expressions such as `widths[0]` are re-read through the pointer after every char store, as in the original; the inline-function form cached them in a register). Differing lines against the original 286 -> 97 (code 880 -> 896 bytes, original 907). Left: the first PutByte sits in edi (the original rotates the scratch registers one step earlier), `length` takes the quality slot 0x24 where the original uses the widths slot 0x1c, and the model loop (codedModels and the loop count in memory, the scale byte spilled; a `scale` local gave 113 lines, worse) and the byte copy loops (original keeps the new length in edx across the iteration, stream pointer reloaded from the stack).
- EncodeBand: `if (level != 0) {...} else EncodeBit(0, ...)` (the original tests the non-zero level first and jumps to the zero arm) and the final flush as `if (g_coderLow < g_coderHalf) EmitBit(0, out); else EmitBit(1, out);` (the original branches on the comparison instead of materialising it with sbb): 149 -> 84 differing lines. Left: the original loads count/words/model fresh into eax/ecx/edi for the BandStatistics call and keeps position and consumed in memory with count reloaded into edx; ours enregisters count in ebx and pushes ebx/esi (original pushes edi first). Swapping operands of `position == count` / `count > position` and the declaration order of position/consumed did nothing.
- QuantiseBand: declaring the three counts before the three error sums puts the sums at [esp+0x10..0x18] and the counts at [esp+0x1c..0x24] as in the original (the H12 note said declaration order had no effect; it does when the counts come first and the sums second, with `int countA = 0, countB = 0, countC = 0;` above `int errorSumA = 0, ...`). 863 -> 857 differing bytes. roundOffset/reconstructionOffset still swap ebp/ebx (declaring reconstructionOffset first is worse, 232 lines), and the three zero stubs stay. `double average = 0.5;` then `if (count != 0)` instead of the else arm is worse (1936 bytes).
- EncodeStream: indexing the band models by a loop counter (`models->bandModel(index, 0/1/2)`) gives 320 bytes (original 345) and 82 differing lines against 86 for the pointer form; neither has the original's run-time `models - bottom` differences. Not adopted.
- ToRgbBytes: unchanged; the clamp stubs after the ret still do not come from any arm order or early-return form tried so far. TransformLevel, InverseWaveletLevel and BandStatistics were not touched (the behaviour harnesses were not needed).

## Round H17 (register-role walls; no new matches, 34 of 51)

- QuantiseBand: roundOffset/reconstructionOffset (ebx/ebp) are a near tie; one extra reference to reconstructionOffset
  flips them to the original's roles (round ebp, recon ebx). Natural spellings tried without the flip: unnamed expressions
  (hoisting, 1665 diffs), early-return Measure helper, nested `else if (value < 0)`, reconstructionOffset declared first
  (same roles, other computation order), declaration orders of sums and counts (slot order of the address-taken sums and
  counts does not follow either). See sound3d round H17 for the lever that closed GetParam/SetParam (drop a named local
  that only names a CSE'd expression, one shared failure check); QuantiseBand has no such local whose removal helps.
- EncodeBand: the original keeps `model` in edi from the entry (pushed first, so the early `estimate == 0` return pops
  only edi) and `count`/position/consumed in memory; ours holds count in ebx for the first test and model in esi. count's web
  is short in ours (call argument and the first loop test) and is reloaded from its slot in the original.
- WriteStream, EncodeStream: not changed (EncodeStream's band pointers are already one local per band; the original's
  run-time `models - ebx` differences come from three separate pointer webs strength-reduced into one induction pointer).

## Round H18

- New MATCH: EncodeJpegRgb, SaveJpeg (row source as `src + rowOffset` / `bgr + rowOffset` int offset instead of a running pointer), BMPUnpack (coarse raw level uses `rowStart + x` indexing, tables read at each use). Lever: cl 13.00 rebases a user-written running pointer merged with the loop IV; an int offset/index expression gives the original's unbiased code.
- BandStatistics: 1186 -> 711 diffs with an index (`words[wordIndex++]`) instead of a running pointer. Not a match yet.
- Tried without success: EncodeBand word/level/run local spellings (599-604 diffs), ToRgbBytes, DequantizeLevels, DecodeLevels, EncodeStream, WriteStream, ExecPack, EncodeChunk. Not attempted: TransformLevel, InverseWaveletLevel.

## Round H19

- No new MATCH (37 of 51); no source change kept in this tree. Tried the index-expression lever on the remaining pointer walks: BandStatistics (index stepped after `run` reproduces the original's schedule but the pointer and `run` still swap ebx/ecx), DequantizeLevels (`records[index][..]` = byte-identical to `rec++`; the original hoists nine record displacements in a 0x54 frame, so it uses several record pointers), EncodeStream (`bandModel(index,k)` 320/336 bytes against 345), InverseWaveletLevel/TransformLevel (already index based). See sound3d round H19 for details.

## Round R3

- No new MATCH (37 of 51), but ExecPack (0x10006e90) is now structurally identical: 403 -> 51 differing bytes (compare is shifted by one 7-byte padding difference, see below). Lever: `while (chunksLeft != 0) { chunksLeft--; ...; if (g_cancelled != 0) break; packedSize++; } return packedSize;` instead of an explicit `if (chunksLeft == 0) return packedSize;` ahead of a do/while with `return packedSize;` inside the loop. With `break` the loop gets the original's layout: the entry `je END; jmp top`, the register reload block just before the loop top, `jne reload` at the bottom, and two epilogues (loop exit and cancel/empty). Using `return` inside the loop, `for (;;)`, `do { } while` with `break` or `while (chunksLeft > 0)` do not (do/while + break 137, return forms 403-404).
- ExecPack residue: the original stores `stream.reserved = 8` as an immediate after `mov eax,8` (packedSize) while ours shares eax (8 appears once as CSE temp); the type of the constant (8u, sizeof, unsigned packedSize), packedSize first/last, remaining/chunkCount positions all leave it. The reload block falls through into the loop top in the original (`lea ebx,[ebx+0]` padding); ours emits `jmp top` plus 5 bytes of padding, which shifts the rest of the function (the 51 bytes are that shift plus the eax constant).
- EncodeBand: moving `if (probability > 0xfffe)` right after its computation (before or after `offset`) changes 599 -> 594/597 bytes only; defining BandStatistics, EmitBit and EncodeBit after EncodeBand (callee bodies not visible) gives the same bytes, so callee visibility is not the lever there. The original keeps `count` in memory (loaded fresh into eax for the BandStatistics call, into edx for the loop test) and puts `model` in edi, level in ebx; ours enregisters count in ebx for the first call and loop-entry test.
- ExtractBaseName: same shape as sound3d GetBaseFileName (see its Round R3); no change.

## Round R6 (library/sample origin survey; no new matches, 37 of 51)

- Origins checked. libjpeg 6b usage (EncodeJpegRgb, SaveJpeg) already matches in the `example.c` structure; the arithmetic coder (EmitBit/EncodeBit/EncodeBand's final flush) is the Witten-Neal-Cleary CACM coder (bit_plus_follow, done_encoding with First_qtr -> Half here); the 23-tap wavelet (TransformLevel/InverseWaveletLevel), the ExecPack LZ77 (16-bit flag words, hash chains head/tail/next) and BandStatistics/QuantiseBand have no public reference found, so they are treated as original code.
- ExecPack: `stream.reserved` and `packedSize` both written as `dest - packedStart` (pointer difference of the header writes), either one alone: 82 / 424 / 425 differing bytes against 51 for the committed form; reverted.
- EncodeChunk: PutOneBit defined as `inline` after PutBits (forward declared, so PutBits calls it out of line and EncodeChunk may expand it): PutBits then stops matching (74 diffs: count lives in memory and the 2 constant is not hoisted) and EncodeChunk grows to 992 bytes (531 diffs); reverted.
- S2: ExecPack 10006e90, cpp_permuter random, 1663 compiles: best 4 (base 7) is a dummy `ExecPackStream tmp = stream; tmp.reserved = 8;` (steering, not applied); plain reorderings of reserved/packedSize/afterToken gave 8-9.

## Round 28 (S3, constants in registers)
- ExecPack: our `stream.reserved = 8` reuses eax because a register known to hold a constant is reused for a later store of that constant (toys: any type mix, inline constructor/Init); 2 uses of 8 with no call already share a register. Tried without effect: packedSize defined first/last/before reserved, the `size` parameter reused as the running packed size, reserved written last. See NOTES 'Constants in registers (round 28)'.

## Round 30 U1 (constants in registers)
- ExtractBaseName MATCH (224 bytes), the same helper as sound3d GetBaseFileName: the 8-byte clear is one 64 bit store
  (`*(__int64 *)baseName = 0`) instead of the memset call, `nameStart = 0; dotIndex = 0;` come first and `i` is set in
  the for header only (the old `i = nameStart = dotIndex = 0` chain gives 2 differing bytes). EncodeChunk was looked at
  and is unrelated to a zero register (candidate loop and PutOneBit expansion, see above); not touched.

## Round V5 (ToRgbBytes, QuantiseBands, EncodeStream, EncodeChunk; no change kept, 38 of 51)
- ToRgbBytes (231 diffs, unchanged): the clamp as a separate `unsigned ClampSample()` with early returns and the shift at the call site puts outPosition in ebx like the original (the original's register for the output counter) but grows to 368 bytes and moves first@[7] to [30] (244 diffs). Also tried: `<=` first with else-if (231), `if (> LOW) {if (>= HIGH) return HIGH; return s;} return LOW;` (255), result local (247), `>= HIGH` tested first (241), a single nested ternary (244), returns with the shift inside (237). None moves the three low-clamp stubs after the ret; the original's high clamp falls into the shared `shr` tail without a jmp.
- EncodeChunk (510 diffs, unchanged): the original stores the run length through a copy (`cmp ebp,0xe; mov eax,ebp; mov [g_matchLength],eax; jae; xor eax,eax; mov [..],eax; cmp eax,0x40`), ours stores and tests ebp directly, then keeps g_matchLength cached in ebp through the candidate loop (the original reloads it from memory there: its cache register is eax). A run scanner as `static inline CountRun(scan, limit)` (542 diffs, no copy), a named `length` local (557, gives the `mov eax,edi` but still stores edi) and `g_matchLength = length = run` (557) do not reproduce it.
- EncodeStream / QuantiseBands (271 / 311 diffs, unchanged): `bottomBand = rightBand + 1; diagonalBand = rightBand + 2` and `bottomBand = firstBand + 1` (first call's local) compile to the same bytes as bandModel(0, k); pointer steps moved into the for header: same bytes; QuantiseBands with `models->bandModel(index, k)` per iteration: 448 bytes, 303 diffs (original 471). The remaining difference is that ours derives the right band from the diagonal's run-time difference (`lea edx,[edx+ebp-0x18]`) while the original computes `models - bottom` for the right band separately (own spill slot) and `models - bottom + 0x18` for the diagonal, which gives its frame 0x30 (ours 0x28).
- P2W3: ToRgbBytes clamp toys (if/else chains, ternaries, order variants, 7 forms in a loop) never put the low-clamp stubs after the ret; DecodeLevels/DequantizeLevels/InverseWaveletLevel not changed.
- P2W4: ExecPack and EncodeChunk: not retried, no new lever (constant 8 shared in eax; candidate-search loop).
- P3P4: ToRgbBytes, DecodeLevels, DequantizeLevels, InverseWaveletLevel: no lever (clamp stubs after the ret, record pointers and frames as before); sources unchanged.
- P3P3 (pass 3): EncodeStream, QuantiseBands, EncodeBand, WriteStream, BandStatistics, QuantiseBand reviewed against the lever list (missing final return, block scope, signed remainder, arm order, forceinline, kept stores, loop shapes): none applies to the recorded residues (register webs and spill slots); not recompiled, sources unchanged.
- K2 (2026-12-03): ExecPack: `stream.reserved = packedSize = 8` / `packedSize = stream.reserved = 8` give 48 / 47 diffs (packedSize's store moves ahead of the cmp and the reserved store is still a copy of eax; order of the stores changes), loop `return packedSize` inside the loop 404; the committed form (51) is kept.
- Round U1: ToRgbBytes (231 diffs, unchanged): `if (s <= LOW) s = LOW; if (s >= HIGH) s = HIGH;` makes cl thread the low clamp past the high test like the original (`mov eax,0x10000; jmp tail`), but the stub stays inline (236 diffs); ClampSample() with early returns again 368 bytes (244). The stubs after the ret remain unreproduced. Source restored.
