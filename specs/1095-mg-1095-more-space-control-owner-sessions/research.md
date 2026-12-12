# Research: MG-1095

## R1 - Proposal computation
- Decision: `computeMoreSpace(score, selection, factor=0.75)` returns removed notes per track and before/after counts;
  it reuses the existing lane thinning (notes above the per-beat budget removed, lowest-priority first as today), only
  in the selected bars, skipping locked tracks and notes. Budget per beat uses the time map, so meter changes count.
- Ownership: `rhythm_arrangement.cpp` is not edited (FR-012); drift is guarded by a parity test.
- Alternatives: a new thinning heuristic with no parity test (rejected: two rules would drift).

## R2 - Approval gate
- Decision: CMake reads the approval JSON at configure time and defines `MIDIGENESIS_MORE_SPACE_APPROVED` with the
  label; without the file the control code is compiled out of the menu and palette registration.
- Alternatives: runtime read (rejected: product would read docs/lab at runtime).

## R3 - Shell placement
- Studio 2.0 selection context menu and command palette at Standard and Pro; diff shown in a modal list with Accept
  and Discard; Accept submits the staged proposal; stale revision shows the existing message.

## R4 - Owner sessions
- Markdown with a front block of `key: value` lines; `mg_repo_check owner-sessions` checks fields and the
  `recorded_by: person` rule and refuses "simulated"/"generated" text; README lists paths and "not run".

## R5 - Oracle comparison
- The GUI test exports before/after MIDI and reads them with the independent SMF oracle; the removed set must equal
  the shown list.
