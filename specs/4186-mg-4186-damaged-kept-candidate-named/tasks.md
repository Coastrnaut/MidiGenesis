# Tasks: A damaged kept candidate is named and the rest stay usable (MG-4186)

**Input**: specs/4186-mg-4186-damaged-kept-candidate-named/ (spec, plan, research, data-model, contracts, quickstart)
**Tests**: required (ruling line 38: each AC a test on the person's way, each with its planted fault).

## Phase 1: Setup

- [X] T001 Add `struct DamagedCandidate {int number; std::string id, code, reason;}` `const std::vector<DamagedCandidate>& damaged() const` with `damaged_`, and `int keptNumber(const std::string& id) const` (0 when unknown) to include/midigenesis/orchestration/candidate_flow.h

## Phase 2: Foundational

- [X] T002 In src/orchestration/candidates/candidate_flow.cpp CandidateFlow::reload: number kept events per branch (1-based, first keep of an id; kept for every id, readable or damaged, for keptNumber), set aside fetch/JSON/record/id-mismatch failures with codes per research R5 ("number" never reused); a readable later copy clears the id's damage; discarded ids are not named
- [X] T003 In the same reload, a failing `store_.restore` sets the record aside (its own code, fixed words) instead of returning; store-wide failures still return (FR-008)
- [X] T004 [P] Core check tests/core_standalone/damaged_candidate_check.cpp: planted not-JSON-candidate record, a record naming another id, a child of a damaged parent (assert whichever the store does: named with its code, or listed), all-damaged, discarded damaged, re-kept; codes, numbers, words without bytes, event and blob counts unchanged; registered as backlog.mg_4186.ac03_nothing_deleted in tests/privacy_provider.cmake

## Phase 3: User Story 1 - the tab (P1)

- [X] T005 [US1] src/gui/candidate_flow_panel.{h,cpp}: damaged rows after the readable rows (cells "kept candidate N", "-", "-", code, "damaged"; kDamagedRole), Apply/Confirm/Discard disabled while a damaged row is selected with the status naming number, code and words, status count, `int damagedCount() const`
- [X] T006 [US1] Studio window test tests/gui/test_damaged_candidate.cpp: song folder with candidates 1, damaged 2, 3; MainWindow (studio2) → composer tab kept_candidates → panel lists 1 and 3 and the damaged row; apply 3 and confirm changes the song; damaged row: buttons disabled, requestApply/discardSelected false, song unchanged; slots tabNamesDamaged, damagedNotApplied

## Phase 4: User Story 2 - command line (P1)

- [X] T007 [US2] src/cli_ws/ws_cli.cpp: `candidates DIR [--branch B] [--json]` (option table, dispatch, usage), read-only open, text and JSON per contracts/candidates-command.md, exit 0
- [X] T008 [US2] tests/cli/ws_provider/test_mg4186_candidates_cli.cpp (mg_qt_tests, in process): planted song → exit 0, 2 candidates, damaged line and JSON entry; no-damage song → empty damaged; registered as backlog.mg_4186.ac04_command_line_names_damaged in tests/cli/CMakeLists.txt

## Phase 5: Polish

- [X] T009 Register backlog.mg_4186.ac01_tab_names_damaged;tabNamesDamaged and ac02_damaged_not_applied;damagedNotApplied in tests/qt/CMakeLists.txt
- [X] T011 [US1] Recheck q-read-saving 2026-12-22: tests/core_standalone/damaged_candidate_check.cpp `fetchAndRestore`: a parent whose blob is corrupted (ws.blob.corrupt) and a record blob never stored (ws.blob.not_found), both "cannot be fetched"; a record under its own id whose content does not match it (the restore refuses, candidate.altered); the child of the damaged parent (keepEdit) is listed; nothing written. Planted behind switches in candidate_flow.cpp: MG_PLANT_4186_FETCH and MG_PLANT_4186_RESTORE (the old stop).
- [X] T010 Build only the targets, run `^backlog\.mg_4186\.` and core.candidate_flow / gui candidate flow tests, plant each fault and record the failing test (done 2026-12-23 on 64b271354a: C:/GIT/MidiGenesis-tmp/spec6-logs/studio-faults-2/sf2-clean.log 18/18; planted-4186-fetch and planted-4186-buttons-enabled fail ac03 (damaged_candidate_check) and ac02_damaged_not_applied/test_damaged_candidate (sf2-plant1.log), planted-4186-restore fails ac03 line 179 (sf2-plant2.log), planted-4186-old-stop fails ac03 line 139 and ac04 namesDamaged/branchScoped (sf2-plant3.log))

## Dependencies

T001 → T002 → T003 → (T004, T005, T007); T005 → T006 → T009; T007 → T008; all → T010.
MVP: T001-T006.

## Phase 6: Convergence

- [X] T012 Test `midigenesis_ws candidates DIR --branch B --json` on a song whose damaged record is on a second branch: only that branch's candidates and damaged entries are listed, exit 0, in tests/cli/ws_provider/test_mg4186_candidates_cli.cpp per FR-007 (partial: only the default branch is tested) (done 2026-12-23: slot branchScoped passes in C:/GIT/MidiGenesis-tmp/spec6-logs/studio-faults-2/sf2-verbose.log; the old-stop plant fails it, C:/GIT/MidiGenesis-tmp/spec6-logs/studio-faults-2/sf2-plant3.log)
- [X] T013 Test that a failure to read the store as a whole (not one record) still fails CandidateFlow::open and `midigenesis_ws candidates` with its code and exit value, in tests/core_standalone/damaged_candidate_check.cpp and the command-line test, per FR-008 (missing: no test) (done 2026-12-23: core storeWideFailure (damaged_candidate_check: OK) and slot storeUnreadable pass in C:/GIT/MidiGenesis-tmp/spec6-logs/studio-faults-2/sf2-verbose.log)

## Phase 7: Reader W (2026-12-23, rechecks/read-w-studio.md)

- [X] T014 (2026-12-24, MidiGenesis-tmp/spec-handover/g4-batches-plants-run-2026-12-24/B03-red.log: with planted-4186-old-stop.patch, the only candidate plant of that batch, ac01_tab_names_damaged, ac02, ac03 and ac04 failed) planted-4186-old-stop.patch also stops at a record that is valid JSON but no candidate (flowCandidateFromJson fails), so ac01_tab_names_damaged can fail; run it once and name the log, per US1/AC1 and SC-005
- [X] T015 (2026-12-24, group-logs/g4/mg4186-t015-contract.log: contract line 8 and the code agree; Assumptions hold the wording note and no internal names; the checklist boxes stay for the reader) contract sample: the summary line says "(they stay stored and cannot be applied)" as the code does; Assumptions without internal names and with the wording note on "listened to, compared"; two requirements boxes reopened for the reader; CHK018 public page (open)

## Phase 8: Convergence

- [X] T016 (2026-12-24: quickstart.md:11 names both patch files and no define switch, group-logs/g4/mg4186-t016-quickstart.log) quickstart.md row "cannot be fetched ...": name the patch files spec-handover/planted-4186-fetch.patch and planted-4186-restore.patch instead of the define switches, per SC-005 and the rule that plants are patch files (partial)
- [x] T017 The lead records an mg_ledger wording note for AC-1 "listened to, compared and applied": the tab offers preview text, Apply, Confirm, Discard and Undo, all unchanged (FR-003), per US1/AC1 (partial) (gate 4c review 2026-12-25: the lead's wording note of 2026-12-23 for AC-1 (the tab keeps preview text, Apply, Confirm, Discard, Undo unchanged) stands in MG-4186's ledger notes)
