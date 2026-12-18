# Tasks: Library export batch counts (MG-1511)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/cli.md
**Tests**: requested by the acceptance (one planted CTest).

## Phase 1: Setup

- [X] T001 Confirm the slot branch feat/w1-g004-evidence and the build tree build/windows-msvc-ninja/Release (no CMake option change) in tools/evidence/CMakeLists.txt

## Phase 2: Foundational

- [X] T002 Create tools/evidence/musician/song_folder.h and song_folder.cpp: list song folders from --song/--songs (byte order, skip sub-folders without record.json, refuse a repeated folder name), and scan a song record (checkRecord state and problems, events in order, last result outcome and failure, last `midi` step file path and sha256), shared by MG-1511/1512/1515/1516
- [X] T003 Add the musician sources to mg_evidence_lib in tools/evidence/CMakeLists.txt and the factories to tools/evidence/commands.h and tools/evidence/commands.cpp
- [X] T004 Create the test program tests/evidence/musician/test_musician.cpp (planted factory song folders through mg::factory::writeHeader/appendEvent, a case per acceptance test, runs mg_evidence through runCli) and register mg_evidence_musician_test in tests/evidence/CMakeLists.txt

## Phase 3: User Story 1 (P1) — the whole feature

**Independent test**: CTest `backlog.cap_0169.ac03_export_batch_counts`.

- [X] T005 [US1] Implement `library-export` in tools/evidence/musician/library_export.cpp: classes and reasons by spec FR-002 precedence; reason codes exactly `delivered, replied, held, provider_refused, uncertain_send, not_sent, failed_failed, failed_timeout, no_midi, midi_changed, record_unreadable, record_broken`
- [X] T006 [US1] Write the batch in `LIB/.<name>.partial`, copy completed MIDI as `<song>.mid`, write batch.json (`mg.evidence.library_batch/1`, counts {completed, refused, interrupted, ambiguous, total}), re-hash the copies, rename to `LIB/<name>`; refuse an existing name with `evidence.library.batch_exists` and remove the partial folder on any failure, in tools/evidence/musician/library_export.cpp
- [X] T007 [US1] Add case export_batch_counts to tests/evidence/musician/test_musician.cpp (five planted songs: delivered with MIDI, held, open send, failed result, never sent; counts 1/1/2/1, total 5, sha256 equal to the copied file; second export with the same name refused and the batch unchanged) and register CTest backlog.cap_0169.ac03_export_batch_counts in tests/evidence/CMakeLists.txt

## Phase 4: Polish

- [ ] T008 Build Release through the build token and run `ctest -R "^backlog[.]cap_0169[.]ac03_export_batch_counts$"` plus the evidence suite for tools/evidence (evidence.*) in build/windows-msvc-ninja/Release
- [ ] T009 Add the command to the CLI reference if the reference check requires it (tests/resources/generated/reference/cli/cli-reference.md)

## Dependencies

Setup → Foundational → US1 → Polish. MG-1512/1514/1515/1516 depend only on MG-1511's foundation (T002-T004 there).

## Parallel opportunities

The five command files are disjoint; their test cases are separate functions of one program.

## Implementation strategy

MVP = US1 (the only story). Commit after each task group.
