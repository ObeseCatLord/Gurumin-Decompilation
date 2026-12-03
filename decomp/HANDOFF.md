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
- **Order of work (user, 2026-12-02):** smallest unmatched functions first (app, packs, sound3d by code size), cheap
  Sonnet lanes, a few compiles per function, note and move on.

## Full sweep done (2026-12-03, batches 429-440)
Every unmatched function in app, packs and sound3d has had at least one cheap Sonnet pass, smallest first: the
small sweep (batches 429-434, 4 matches), a near-miss round on the 43 closest functions (batch 435, none; closest:
DrawQuad 1 diff, Node::UpdateWorld 1 (EH state 1 vs 5), Npc_PushCart 3 (fsubr)) and all 35 functions of 10 KB and up
(batches 436-440, none; drafts much closer in size and call sequence, residue in each open.tsv row). Levers that
worked on large drafts: `__forceinline` for helpers the original expands; write each if/else with the arm the
original emits first as the if-body; compare call-target sequences (scratchpad tools `cs.py`, `calls.py`).

## Progress (batch 440, `progress/jp/report.json`)
| Measure | Value |
|---|---|
| Matched | 26.27% of code, 1221 of 1514 functions (APP + Packs + SoundArc + sound3d) |
| Matched under the rules | 26.24% of code, 1220 of the 1221 matched functions |
| Fuzzy match | 54.29% |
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
1. Every function has been tried at least once; cheap passes now yield about nothing. Options (the user decides):
   a second pass on the converging large drafts (game frame 2239/2246 calls, Bs006 1384/1385, Bs005 534/534,
   MoveWithCollisions 526/529, SceneCommand, fighter), Opus deep-dives on the 1-4 diff near-misses, or pausing JP.
2. Large drafts: close the residue in each open.tsv row, measured by size and call sequence (fuzzy is positional).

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
