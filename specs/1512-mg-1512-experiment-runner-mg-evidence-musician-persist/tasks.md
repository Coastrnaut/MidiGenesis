# Tasks: Issue report keeps heard excerpt (MG-1512)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/cli.md
**Tests**: requested by the acceptance (one planted CTest).

## Phase 1: Setup

- [X] T001 Confirm the shared foundation of MG-1511 (tools/evidence/musician/song_folder.h, the test program tests/evidence/musician/test_musician.cpp and its CMake registration) is in place

## Phase 2: Foundational

- [X] T002 Add the command factory to tools/evidence/commands.h and tools/evidence/commands.cpp and the source to tools/evidence/CMakeLists.txt

## Phase 3: User Story 1 (P1) — the whole feature

**Independent test**: CTest `backlog.cap_0170.ac01_issue_report_keeps_excerpt`.

- [X] T003 [US1] Implement `issue-report add` in tools/evidence/musician/issue_report.cpp: required --song, --author, --text (1..2000 characters), --from, --to, --renderer (1..200 characters); optional --heard-utc (`YYYY-MM-DDTHH:MM:SSZ`) and --where (<= 200 characters); revision from the last recorded `midi` step (`evidence.issue.no_revision`, `evidence.issue.revision_changed`); 0 <= from < to <= song length from readSmf + smfToComposition + timeMap (`evidence.issue.range`); append a person `listen` event through mg::factory::appendEvent (`evidence.issue.record` on its refusal)
- [X] T004 [US1] Implement `issue-report list` in tools/evidence/musician/issue_report.cpp: every listen event in record order with seq, author, recorded_utc, text, where, excerpt, renderer, heard_utc, revision; missing fields as `absent`
- [X] T005 [US1] Add case issue_report_keeps_excerpt to tests/evidence/musician/test_musician.cpp (report 4.5-9 s with a renderer and time, list it back exactly, record still checks clean; missing range, missing renderer, range past the end and a changed MIDI refused with the event log byte-identical) and register CTest backlog.cap_0170.ac01_issue_report_keeps_excerpt

## Phase 4: Polish

- [ ] T006 Build Release through the build token and run `ctest -R "^backlog[.]cap_0170[.]ac01_issue_report_keeps_excerpt$"` plus the evidence suite for tools/evidence (evidence.*) in build/windows-msvc-ninja/Release
- [ ] T007 Add the command to the CLI reference if the reference check requires it (tests/resources/generated/reference/cli/cli-reference.md)

## Dependencies

Setup → Foundational → US1 → Polish. MG-1512/1514/1515/1516 depend only on MG-1511's foundation (T002-T004 there).

## Parallel opportunities

The five command files are disjoint; their test cases are separate functions of one program.

## Implementation strategy

MVP = US1 (the only story). Commit after each task group.
