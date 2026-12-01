# Tasks: MG-314 Usability baseline

**Input**: Design documents from `specs/314-mg-314-usability-baseline/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/ux-baseline-cli.md, quickstart.md

**Tests**: required (constitution V, test-first). Python checker and negative suite precede the harness; the
red-phase log is recorded before implementation.

## Phase 1: Setup

- [X] T001 Record sources S430..S434 in docs/research/sources.json (records + feature_map MG-314) and docs/research/source-register.md, then run `python -I scripts/research_check.py`
- [X] T002 [P] Write the research note docs/round3/research/mg-314-usability-baseline.md (source, section, paraphrase, hypothesis, alternative, test per source)

## Phase 2: Foundational (blocking)

- [X] T003 Write scripts/ux_baseline.py skeleton per contracts/ux-baseline-cli.md: `render`, `verify`, `check`, `write`, `run` subcommands; label constant "automated measurement - not user research"; MG-303 table parser for docs/round3/ux/task-analysis.md (step id, refs, primary) and summary table; inventory id loader for docs/round3/ux/inventory.json
- [X] T004 Write tests/scripts/test_ux_baseline.py negative suite against a small synthetic baseline built in the test: changed count, missing label (JSON and MD), stale Markdown, unknown inventory ref, step id/ref mismatch with MG-303, primary mismatch with MG-303 summary, timing over 30 000 ms ceiling, user-profile path leak, script_error outcome, missing environment field, unstable counts across runs
- [X] T005 Register CTest `ux.usability_baseline_negative` in tests/round3_ux.cmake and record the red-phase run (checker without committed baseline) in .autonomy/evidence/MG-314/red-phase.log

## Phase 3: User Story 1 - Measured interaction cost (P1)

**Goal**: J1..J6 novice and experienced plans replayed on the real MainWindow with counts and outcomes.
**Independent test**: `ux_baseline --plan tests/fixtures/mgl/workbench/plan.mgl --runs 1` exits 0 with 12 plans.

- [X] T006 [US1] Create tests/tools/ux_baseline.cpp: offscreen guard (exit 2), isolated `MainWindow::Options` per run (temp settings/journal/library/extensions, `autosaveMs=0`, `audioDevice=false`, empty memory credential store), consent prompter denying, network-object guard (exit 1)
- [X] T007 [US1] Implement the Recorder in tests/tools/ux_baseline.cpp: click/dclick/chord/type/menu/mnemonic helpers via QTest, gesture string (P, B, K; modifiers as own K), per-step counts {clicks, points, button_presses, command_keys, text_keys, klm_keys, dialogs, steps, primary}, dialog Show filter, modal-dialog handler queue polled every 5 ms, unexpected dialog => rejected + script_error, bounded waits (30 s)
- [X] T008 [US1] Implement J1 novice/experienced (wizard prompt, Apply prompt, OK, job wait, Play, Save dialog with file name) with oracle: notes > 0, transport started, project file exists and loads, document clean
- [X] T009 [US1] Implement J2 novice/experienced (track row click, piano-roll double-click add note, chord cell edit, Play, Undo) with oracle: roll track switched, note added, chord changed, undo reverted
- [X] T010 [US1] Implement J3 novice (View menu workbench, paste plan, Load plan, Proposals tab, Generate, select proposal, Compare, Audition candidate, revise fields, Apply revision, Compare, Approve) and experienced (raise workbench tab, Generate, select, Compare, Audition, Approve) with oracle: fingerprint changed by approve
- [X] T011 [US1] Implement J4 novice/experienced (Start from brief / running session, Cancel, review, Reject, Start again / Start from MGL plan, restart studio) with oracle: 0 session proposals after restart => not_possible
- [X] T012 [US1] Implement J5 novice/experienced (journal written by window A, window B recovery prompt Yes, Save) with oracle: recovered score equals journaled score, project saved
- [X] T013 [US1] Implement J6 novice (File menu, Export production MIDI, choose folder) and experienced (Alt+F, M, choose folder) with oracle: output folder named after the title holds song and stem MIDI files
- [X] T014 [US1] Emit raw JSON (data-model.md) with environment {qt_version, platform, compiler, build_type, cpu, logical_cores, os}; verify identical counts and outcomes across runs (else exit 1); refuse output containing temp/user paths
- [X] T015 [US1] Add target `ux_baseline` (AUTOMOC, mg_apply_flags, links mg_gui Qt6::Widgets Qt6::Test Qt6::Network) in tests/CMakeLists.txt next to ux_inventory

## Phase 4: User Story 2 - Timing with variance and provenance (P1)

- [X] T016 [US2] Time each plan run with QElapsedTimer (first input to post-condition) and window setup separately in tests/tools/ux_baseline.cpp
- [X] T017 [US2] In scripts/ux_baseline.py `write`: run tool with N runs, add source revision and date, compute timing {samples, min, median, max, stdev} and KLM {seconds, operators} with constants K 0.28, P 1.10, B 0.10, H 0.40, M 1.20 (S430, S431), render Markdown with label, environment, per-plan table, per-step discoverability, probes, section 7 targets and "what automation cannot show"

## Phase 5: User Story 3 - Discoverability and probes (P2)

- [X] T018 [US3] Record discoverability at step start {visible, via_menu, hidden, accessible_name, shortcut} and assists in tests/tools/ux_baseline.cpp
- [X] T019 [US3] Implement probes J1-F5, J3-F1, J4-F2, J5-F1, J6-F3 in tests/tools/ux_baseline.cpp with {id, action, observed, reproduced}

## Phase 6: User Story 4 - Repeatable check (P2)

- [X] T020 [US4] Implement `check` in scripts/ux_baseline.py: rerun tool (3 runs), compare counts/outcomes/discoverability/assists/probes with committed JSON, plus every `verify` rule; success line `usability baseline: 12 plans, 5 probes, N runs, 0 defects`
- [X] T021 [US4] Register CTest `ux.usability_baseline` in tests/CMakeLists.txt (RUN_SERIAL, TIMEOUT 300, offscreen env, PASS_REGULAR_EXPRESSION on the success line)
- [X] T022 [US4] Generate docs/round3/ux/usability-baseline.json and docs/round3/ux/usability-baseline.md with `write --runs 10` on the Release build

## Phase 7: Polish and verification

- [X] T023 Build Release (`cmake --preset windows-msvc`, `cmake --build --preset windows-msvc-release -j 16`), run `ctest --preset windows-msvc-release -R "^ux\." -j 16` and related governance/docs checks; save logs in .autonomy/evidence/MG-314/
- [X] T024 Qt-free core build (`cmake --preset windows-msvc-core`, `cmake --build --preset windows-msvc-core-debug -j 16`, targeted core ctest incl. `ux.usability_baseline_negative`); save log
- [X] T025 Cross-link docs/round3/ux/usability-baseline.md to task-analysis.md and inventory.md (the MG-303 document stays unchanged so its checker is not disturbed)

## Optional real validation (not part of this feature's gate)

- Owner walkthrough of the same journeys with a stopwatch would be human evidence; it is not performed or claimed here (MG-315 plans it).

## Dependencies

Setup -> Foundational (T003-T005) -> US1 (T006-T015) -> US2 (T016-T017) and US3 (T018-T019) -> US4 (T020-T022) -> Polish.
T001/T002 are parallel with T003-T004. Within US1, T008-T013 touch the same file and run sequentially.

## Implementation strategy

MVP: US1 with J1 and J6 first (shortest), then the remaining journeys, then timing, probes and the check.

## Phase 8: Convergence

- [X] T026 Disclose the harness adjustments (main-window reactivation after a modal dialog on the offscreen platform; J2 N4 select-and-type instead of double-click on the chord cell) in the rendered docs/round3/ux/usability-baseline.md via scripts/ux_baseline.py render per FR-001, FR-010 (partial)
