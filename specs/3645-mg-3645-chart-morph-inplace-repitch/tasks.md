# Tasks: In-place re-pitch mode for voice-leading and search ops in chart-morph (MG-3645)

**Input**: specs/3645-mg-3645-chart-morph-inplace-repitch/ (spec.md, plan.md, data-model.md, contracts/)
**Tests**: requested by the spec (FR-008, FR-009).

## Phase 1: Setup

- [X] T001 Declare `repitchIds()`, `repitchEditor(id)` and `repitchInPlace(registry, id, notes, input, rng)` in include/midigenesis/generators/inplace_repitch.h

## Phase 2: Foundational

- [X] T002 Implement the 29-id list (spec FR-001) and the guide run (register = edited notes' min..max widened to 12, half below and half above, extra semitone above, clamped 0..127; op parameters and seed passed through; op refusal or empty guide -> `edit.repitch` naming the op) in src/generators/inplace_repitch.cpp
- [X] T003 Implement onset-group mapping (note r of k takes guide index round(r*(m-1)/(k-1)); k = 1 nearest guide pitch, ties lower; guide group = sounding at onset, else latest earlier onset, else first later onset), scale snap (nearest, ties lower), same-onset collision move (nearest free scale pitch, above first; none -> `edit.repitch`) and later-onset overlap trim in src/generators/inplace_repitch.cpp
- [X] T004 Wire the adapter in src/generators/performance_edit.cpp: `editorFor` returns {"pitch","repitch",...} for repitch ids after every existing table, `editorSource` returns "repitch", `transform` dispatches, `editPerformance` accepts pitch changes and duration trims only for repitch ids

## Phase 3: User Story 1 - re-voice in place (P1, MVP)

- [X] T005 [US1] In src/mgl/chart_writer.cpp: for repitch ids pass the chart's chords in the section input, skip the figure subset path, keep the original pitch and duration of a note that would overlap a locked note on its new pitch, and add `repitch_trims` (index, duration_before, duration_after) to the answer
- [X] T006 [US1] Write tests/core_standalone/inplace_repitch_check.cpp case `fields` (29 ops x 2 synthetic lanes x seeds 1..3: count, order, onset, velocity equal; durations only shortened by trims; pitches in key; no same-pitch overlap) and case `chart_morph` (synthetic funk chart with CLAV stabs and ORGAN chords: vl_register_aware and vl_spacing_targets change at least one pitch, in key; all 29 ops succeed or refuse `edit.repitch`); register CTests in tests/catalog/CMakeLists.txt

## Phase 4: User Story 2 - contracts and replay (P2)

- [X] T007 [US2] Add case `replay` (per op, combined fingerprint over 2 lanes x seeds 1..3, run twice, pinned) to tests/core_standalone/inplace_repitch_check.cpp
- [X] T008 [US2] Add `in_place` rows (fp on chord lane and line lane, effect) to `effectTable` in tests/tools/catalog_verify_tool.cpp; regenerate tests/catalog/parameter-contracts.tsv, metadata.json, verification-matrix.json and the catalogue/MCP goldens

## Phase 5: User Story 3 - explain the no-ops (P2)

- [X] T009 [US3] Add case `clavinet_noops` to tests/core_standalone/inplace_repitch_check.cpp: run ot_register_partition and comp_block on a synthetic clavinet lane (short single-note stabs on sixteenth positions) and print the fields changed; record cause and resolution in specs/3645-mg-3645-chart-morph-inplace-repitch/research.md (both editors change velocity only; not a contract no-op, so no extra contract row)

- [X] T011 [US1] Report `no_op` (op, code, reason, message) for any unchanged morph, and the policy-only mode (input_policy without a strategy, or strength 0), in src/mgl/chart_writer.cpp; test case `policy_noop` in tests/core_standalone/inplace_repitch_check.cpp (FR-014, FR-015)

## Phase 6: Polish

- [X] T010 Run targeted tests (mg3645, ^catalog\., chart_writer, MCP chart tests, agent-ninja-product) after `git merge origin/cand/gate-1217`; fix failures; push feat/mg-3643-seq-recurrence

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006; T007-T009 after T004; T010 last. T009 is independent of T005.

## Phase 7: Convergence

- [X] T012 Reconcile SC-001 with FR-005 in specs/3645-mg-3645-chart-morph-inplace-repitch/spec.md: vl_contrary_outer refuses the CLAV fixture section with edit.repitch and a named reason (57 of 58 runs accepted), so SC-001 must count accepted-or-named-refusal per op, with vl_register_aware and vl_spacing_targets always accepted, per SC-001 (partial)
- [X] T013 Make case `clavinet_noops` in tests/core_standalone/inplace_repitch_check.cpp assert the measured cause (both editors change velocity on at least one note and change no pitch, onset or duration) so the resolution has a regression test, per SC-004 (partial)
- [X] T014 Add a chart-morph case combining an in-place op with `indices` and with `input_policy` (transpose) in tests/core_standalone/inplace_repitch_check.cpp: unselected notes unchanged, and the policy applied before the re-pitch, per FR-012 (partial)

## Phase 8: Prototype 6 follow-ups (lead, 2026-12-17)

- [X] T015 [US2] `morph.params` checked against the catalogue contract with named refusals, passed to the op, listed in `--catalog`, CLI `--params`, MCP schema, in src/mgl/chart_writer.cpp, src/cli/main.cpp, src/mcp/tools/mgl_tools.cpp (FR-016)
- [X] T016 [US1] `repitch_reverted` (index, from, to, reason locked_overlap) in src/mgl/chart_writer.cpp (FR-017)
- [X] T017 [US2] Interior values in `effectTable` in tests/tools/catalog_verify_tool.cpp; regenerate tests/catalog/parameter-contracts.tsv (FR-018)
- [X] T018 [US2] Case `params` (Music's T1-T4) in tests/core_standalone/inplace_repitch_check.cpp, CTest catalog.mg3645_params (FR-016)
