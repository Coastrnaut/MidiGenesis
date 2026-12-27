# Tasks: A project import goes on when its journal holds no complete snapshot (MG-4054)

**Input**: specs/4054-mg-4054-import-continues-without-journal/ (spec.md, plan.md, research.md, data-model.md,
contracts/import-journal.md, quickstart.md)

**Tests**: requested by the spec (FR-006): one command-line test with a planted fault.

## Phase 1: Setup

- [x] T001 Read tests/workspace_qt/test_ws_cli.cpp importProjectAndJournal and src/cli_ws/ws_cli.cpp cmdImport (:1027-1040) and record in a tasks.md note: the journal is written with mg::RecoveryJournal, which code an unreadable journal gives (readFail in src/workspace/legacy_import.cpp), and which code a 0-byte journal gives (readText then RecoveryJournal::recoverLatest); if it is not `ws.import.journal`, T003 (c) expects the refusal and the spec edge case is corrected before T002
  Note: Done 2026-12-22 (read): importProjectAndJournal writes the journal with mg::RecoveryJournal::append. A missing or unreadable journal fails through readFail as ws.import.read (src/workspace/legacy_import.cpp:73-75); a 0-byte journal reads as empty text and RecoveryJournal::recoverLatest fails journal.empty (src/core/project.cpp:316), which readLegacy reports as ws.import.journal, so case (c) expects the warning as planned.

## Phase 2: User Story 1 - The project is imported and the report names the empty journal (P1)

**Goal**: project plus a journal with no complete snapshot ends 0 with one warning. **Independent Test**: T003 parts (a)-(c).

- [x] T002 [US1] In src/cli_ws/ws_cli.cpp cmdImport, at the journal read: when `primary` is set and `r.error().code == "ws.import.journal"`, leave `journal` empty and keep the warning `fileName(journal path) + ": the journal holds no complete snapshot; only the project was imported"` in a local `journalWarning`; append it to `warnings` after the primary's warnings (both the text and the `--json` report); every other failure keeps `return refuse(c, r.error());`
  Note: Done 2026-12-22: ws_cli.cpp cmdImport journalWarning when primary is set and the code is ws.import.journal; appended to warnings after the primary's (text and --json). Built in q-try-9ad061f557 (integ/w1-batch-q-try, built by a77).
- [x] T003 [US1] [US2] Add the slot `importTornJournalBesideProject` to tests/workspace_qt/test_ws_cli.cpp beside importProjectAndJournal: write a project (scoreWith(60)) and a torn journal (the bytes of a one-snapshot mg::RecoveryJournal file cut in the middle of its record) and a 0-byte journal; (a) `import old.mgproj --into a --journal torn.mgj`: code 0, out has "warning: torn.mgj: the journal holds no complete snapshot; only the project was imported" exactly once, `history a` has 2 revisions, `history a --branch recovered-journal` is refused (no such branch); (b) the same with `--json` into a2: ok true, recovered null, the warning in warnings; (c) the 0-byte journal beside the project: code 0 and the warning; (d) [US2] `import --into b --journal torn.mgj`: code 5 (kExitValidation) and folder b does not exist; (e) [US2] `import old.mgproj --into c --journal missing.mgj`: code not 0 and folder c does not exist; (f) the journal and project hashes are unchanged; (g) planted `journal-blocks-project`: a verdict function given code 5 for case (a) fails
  Note: Done 2026-12-22: slot importTornJournalBesideProject, cases (a)-(g); passes in backlog.mg_4054.ac01 from q-try-9ad061f557 (integ/w1-batch-q-try, built by a77); the whole test_ws_cli passes 25/25 run by hand (importProjectAndJournal included).

## Phase 3: User Story 2 - A journal alone still has to hold a snapshot (P2)

**Goal**: the refusals stay. **Independent Test**: T003 parts (d)-(e).

- [x] T004 [US2] Register `backlog.mg_4054.ac01_import_continues_without_journal COMMAND mg_qt_tests test_ws_cli importTornJournalBesideProject` in tests/workspace_cli.cmake with TIMEOUT 300 and the ENVIRONMENT of the neighbouring registrations (PATH with MG_QT_BIN_DIR, QT_QPA_PLATFORM=offscreen, QT_PLUGIN_PATH)
  Note: Done 2026-12-22: registered in tests/workspace_cli.cmake with TIMEOUT 300 and the offscreen environment; passed in the pool run.

## Phase 4: Polish

- [x] T005 [P] docs/cli/README.md, the `--journal` paragraph (about line 4138): add that a journal with no complete snapshot beside a SOURCE gives a warning and only the SOURCE is imported, while a journal alone is refused (exit 5); name specs/4054-mg-4054-import-continues-without-journal/contracts/import-journal.md
  Note: Done 2026-12-22: docs/cli/README.md --journal paragraph names contracts/import-journal.md.
- [x] T006 Build mg_qt_tests' test_ws_cli and midigenesis_ws through the build token (targets only); run `^(backlog\.mg_4054\.|test_ws_cli$)` and the touched-area tests (the workspace command-line tests registered in tests/workspace_cli.cmake) through the test token with QT_QPA_PLATFORM=offscreen (the `test_ws_cli` run includes importProjectAndJournal, the MG-333 case of SC-003); plant the product fault once (the new branch in cmdImport switched off), see the new test fail, restore, rebuild, rerun; run governance.r6_test_honesty and add an honesty entry if it asks; record outcomes in tasks.md notes
  Note: Done 2026-12-22: clean run from q-try-9ad061f557 (backlog.mg_4054.ac01 passed; test_ws_cli 25/25 run by hand, importProjectAndJournal included). Planted product fault (the new branch in cmdImport switched off, MG_PLANT_4054) in the slot-5 build of plant/recheck-import-1 92d62c1d3e (one temporary commit on 083f2c1e21 putting each fault behind an environment switch; never merged); logs plant_*.log: backlog.mg_4054.ac01 failed at goesOn(text) with today's refusal 'ws.import.journal ...'; with no switch all 4 passed. No honesty entry needed (a qtest).

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 [P] -> T006.

## Parallel Example

T005 (doc) beside T003 (different files).

## Implementation Strategy

MVP is User Story 1 (T002, T003 (a)-(c)); User Story 2 needs no product change, only its cases and the registration.
One build and one test run at the end (T006).

## Phase 5: Convergence

- [X] T007 (2026-12-24, group 2: test_ws_cli and backlog.mg_4054.ac01 passed, C:/GIT/MidiGenesis-tmp/group-logs/g2/test-1.log and test-3.log; planted-4054-t007-warning-first.patch turned both red, spec-handover/MG-4054-plants-run-2026-12-24/) Add to importTornJournalBesideProject: a project that brings its own warning (for example a .mid with a dropped event) beside the torn journal, checking the journal warning comes after it in the text and --json reports; and a missing journal with no project, refused with nothing created per spec Edge Cases and FR-004 (partial)
  Note (2026-12-23, group 2): the cases of T007 are in tests/workspace_qt/test_ws_cli.cpp importTornJournalBesideProject
  ((e2) missing journal without a project, (e3) a project with its own warning, text and --json); the box stays open
  until the joint build runs `^backlog\.mg_4054\.` and test_ws_cli.
