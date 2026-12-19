# Tasks: occurrence join by position, and a hook gate that is always measured (MG-3718)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/ in `specs/3718-mg-3718-occurrence-join-by-position/`
**Tests**: requested by the spec (SC-001..005).

## Phase 1: Setup

- [ ] T001 Reuse the MG-3716 fixtures `tests/fixtures/target/gate-matching/{v1,add,repitch}.mgchart` (no new fixture files)

## Phase 2: Foundational (position matcher)

- [ ] T002 Add PositionNote, PositionMatch, positionNotes, matchByPosition and positionTolerance ("ticks per quarter / 8, at least 1") to include/midigenesis/mgl/occurrences.h and src/mgl/occurrences.cpp; pair per lane with onset and duration each within tolerance, same pitch first then any, ties by onset, duration, pitch, index

## Phase 3: User Story 1 - join by position and lock-check (P1)

**Independent test**: cli.occurrences_join_position (join and lock-check part)

- [ ] T003 [US1] Implement joinByPosition in src/mgl/occurrences.cpp: refuse occurrences.schema, occurrences.midi_mismatch (sha256 of each MIDI vs its sidecar's midi_sha256), occurrences.lineage_missing; write mg.occurrences.join/1 with match "position", trace_sha256 null, counts, and changed/removed/added occurrences with section "bar N" and occurrence_id "position:LANE@ONSET/PITCH"
- [ ] T004 [US1] Add `occurrences join --by-position --before --after --before-midi --after-midi [--out]` to src/cli/main.cpp (option table, usage line, handler; exit 2 on a missing option or with --trace)
- [ ] T005 [US1] Write tests/cli/occurrences_join_position.cmake (join counts 8 added / 4 removed / 0 changed in the bass lane only, identical bytes, lock-check pass on the edit, exit 5 chart.lock.occurrence_changed on the re-pitch, refusals) and register it in tests/cli/CMakeLists.txt

## Phase 4: User Story 2 - measured hook gate (P1)

**Independent test**: analysis.fault_hook_measured and the target check part of cli.occurrences_join_position

- [ ] T006 [US2] Extend include/midigenesis/analysis/v4_target.h and src/analysis/v4_target.cpp: SongInput positions/ppq/chartText/dialect; Plan hook key `{"lead", "ids"}` (non-empty, no other keys); CheckInputs hookNotes/hookSource/hookLockSha256; hookFromIds and hookFromLock over v1's own default-credit sidecar; measuredHook; parentRows fails "hook not measured" for checkTarget only; inputs gain hook_lock
- [ ] T007 [US2] Add `--hook-lock` to src/cli/target_cli.cpp (usage; refuse with --hook-check or on score; resolve the lock or the plan's hook ids; target.hook.invalid exit 3)
- [ ] T008 [US2] Add the hook case and give the existing checkTarget cases a measured hook in tests/analysis/v4_target_check.cpp; register analysis.fault_hook_measured in tests/analysis/CMakeLists.txt
- [ ] T009 [US2] Give tests/cli/fault_check.cmake a plan hook (first clavinet note of v1's sidecar) and assert a check without one fails "hook not measured"
- [ ] T010 [US2] Add the target check part (--hook-lock pass on add, fail on repitch, no definition fails, foreign lock exit 3) to tests/cli/occurrences_join_position.cmake

## Phase 5: Polish and evidence

- [ ] T011 Document the join command and the hook rule in docs/cli/README.md
- [ ] T012 Build midigenesis and mg_core_tests and run the targeted tests (analysis.fault_*, cli.fault_check, cli.occurrence*, cli.midi_export_occurrences); all pass
- [ ] T013 Copy midigenesis.exe and its Qt DLLs to C:/GIT/MidiGenesis-tmp/chart2/lock-fix-<sha>/bin with SHA256SUMS, and rescore the 165 v1 parents (165/165 unchanged)

## Dependencies

T002 before T003 and T006; T003 before T004 and T005; T006 before T007 to T010; T012 after all code and test tasks; T013 after T012.
Parallel: T005 and T008 touch different files; T009 and T011 likewise.

## Implementation strategy

US1 first (the join the lock-check needs), then US2 (the gate rule research 16a requires); one targeted run, then the evidence.
