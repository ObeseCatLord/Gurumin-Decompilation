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

## Progress (2026-11-28, batch 421, `progress/jp/report.json`)
| Measure | Value |
|---|---|
| Matched | 25.36% of code, 1208 of 1514 functions (APP + Packs + SoundArc + sound3d) |
| Matched under the rules | 25.33% of code, 1207 of the 1208 matched functions |
| Fuzzy match | 53.15% |
| Packs / SoundArc / sound3d | 37 of 51 / 11 of 11 / 143 of 159 |

"Matched under the rules": a matched function counts only when its file declares no struct/class/union and no
`extern` global of its own (`tools/rule_check.py`). Only npc_greet.cpp (1 matched function) and node_world.cpp (0)
still break rule 2.

## State
- **Workflow:** the Opus session plans rounds of 3-4 Sonnet lanes (self-contained briefs, disjoint files, scratch dirs
  in the session scratchpad), verifies each report, gates with `triage.py` (both trees) + `build_all.py --report` +
  `check_matches.py` + `rule_check.py`, commits only its own `decomp*/`, `progress/`, `NOTES.md` files and pushes.
  Lanes still editing a file at gate time: commit that file from HEAD or a lane backup (`git update-index --cacheinfo`).
  A 45-minute background timer accompanies every round (memory: background-wait-timeout).
- **Inventory (batch 419-420):** game code of APP.dll is 0x10001000-0x101b28df; `gimg.GAME_END` is the single source
  and every tool reads it. `inventory_fixes.tsv` adds pointer-only functions hidden inside Ghidra extents. Compiler
  init/exit stubs, unwind funclets and the sound3d MP3 decoder (0x1000a8a0-0x10018fe0) are not counted.
- **Large drafts (transcribed, not matched; numbers ours/original):** Bs001 21.8/23.3 KB, Bs002 31.8/32.8, Bs004
  29.3/29.9, Bs005 24.3/23.3, NeoGalaxy 25.1/25.2, Prince 31.4/31.7, Enemy_UpdateFighter 24.3/24.3 (call order 0.92),
  effect hit hook 20.0/20.2 (call order 0.99), FieldHud_Draw 98% (fmul operand order wall). Their open.tsv rows list
  the residue. Units that call Game::TestScriptFlag out of line (bosses, fighter) must not include
  `game_script_flag.h`.
- **Settled (round 30 U4):** the SetScriptFlag body is written once, as `StoreScriptFlag(Game &, index, value)` in
  `game_set_script_flag.h`; app_0003.cpp's out-of-line `Game::SetScriptFlag` forwards to it and bs004 expands it inline.
- **Walls that resist source changes:** cross-jumped tail choice, fmul operand order between two plain locals, a pointer
  kept in edx across a known callee (InverseMatrix, LookAt), stack-slot order near ties. See NOTES.

## Next steps
1. New code first: functions with no source yet (scan the inventory against obj_symbols.tsv), the event hook
   World_HandleTouchEvent 10091e10 (drafted, push-ebp shrink-wrap wall), the remaining math library (RotationMatrix,
   InverseMatrix: copy-setup scheduling; KeyTrack::Sample). The math library is one unit: callees defined earlier in
   vec4.cpp decide register/slot choices (NOTES).
2. Large drafts: finish the residue listed in each open.tsv row (per-block Vec4/Matrix4 objects placed by EH states,
   effect counts, out-of-line accessors), measured by size and per-callee call counts (fuzzy is positional).
3. Helper DLLs: Packs (index-expression lever on the remaining pointer walks), sound3d FindOrLoadSound/WaveStream::Read.
4. Near-misses only with a genuinely new idea (read the open.tsv row first).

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
