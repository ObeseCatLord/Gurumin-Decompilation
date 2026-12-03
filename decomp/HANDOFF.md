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
  when a lane reports). 5-hour limit >= 95%: finish running lanes, gate, commit, push, start nothing new, then wait
  (one timer) until its resetsAt. Weekly (all models) >= 98%: finish current tasks, rewrite this file and wait for
  the user.
- **Nonstop JP (user via orchestrator, 2026-12-03):** focus all tokens on JP, choose the next strategy yourself,
  report each batch in 1-2 lines.
- **Order of work (user, 2026-12-02):** smallest unmatched functions first (app, packs, sound3d by code size), cheap
  Sonnet lanes, a few compiles per function, note and move on.

## Lever rounds (2026-12-03, batches 441-443, +9)
- **Standing order (user via orchestrator, 2026-12-03):** "Focus all tokens on JP. Work nonstop." Pick the next
  strategy yourself, report each batch to the orchestrator in 1-2 lines, keep the usage rule.
- Compiler question closed (NOTES "Compiler"): all game code is 13.00.9466; no flag change helps any near-miss.
- New levers (each a NOTES section): missing final return (T3); out-param block scope (U3); float cast blocks the
  x*-K+y rewrite, and `(float)(-x)` keeps fchs (W4/X1); /Od frame order follows a hash of local names (Y2; /O2 does
  not, toy-checked); countdown do-while / word loop instead of memset; shared tail for a store every arm ends with.
- Ruled out: original TU grouping (U1: callees are far away; padding gaps are only alignment); EH "empty states"
  from deleted code (U4: cl numbers states after optimisation).
- Done: wall triage of the top 34 near-misses, pass 2 on every function under 5 KB, block-scope sweep (16).

## Progress (batch 443, `progress/jp/report.json`)
| Measure | Value |
|---|---|
| Matched | 26.96% of code, 1230 of 1514 functions (APP + Packs + SoundArc + sound3d) |
| Matched under the rules | 26.93% of code, 1229 of the 1230 matched functions |
| Fuzzy match | 54.92% |
| Packs / SoundArc / sound3d | 38 of 51 / 11 of 11 / 148 of 159 |

"Matched under the rules": a matched function counts only when its file declares no struct/class/union and no
`extern` global of its own (`tools/rule_check.py`). Only npc_greet.cpp (1 matched function) and node_world.cpp (0)
still break rule 2.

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
State at batch 446: 1233 of 1514, 27.36% of code, fuzzy 55.17%. Pass 3 below 2.5 KB and pass 2 on everything are done;
cheap levers are exhausted on small functions. The EN-twin round gave no helpers.
1. MeshData::DrawLit: complete the ~27 missing calls (23 FUN_1013ef90, 4 FUN_10004650, ~20 [edx+0x178]); past ~2200
   blocks cl stops sharing slots (NOTES "Slot sharing switches off in very large functions") and the frame should flip.
2. Frame-size list (open.tsv P3F notes, F1 scan): missing locals in RunScriptFrames, UpdateWorldWithIk, Camera_Update,
   Script_ValueCommand; Char_HikariWarp landing-block overlay; FUN_10093cc0 and Script_GameBuiltin (ours larger).
3. Large drafts closest in size and calls: SceneCommand (605/603 calls), Bs004 (30160/30154 bytes), Bs001 (521/525),
   Bs006 (1385/1385), MoveWithCollisions (529/529), Bs005 (534/534).
4. Offsets-only drafts: LiftProbes 28 (slots follow reference counts), Enemy_StalkAndDashSlash 12, WanderNearHome 43.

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
