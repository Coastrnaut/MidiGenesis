# Tasks: MG-4880

**Input**: spec.md, plan.md, research.md, quickstart.md in this folder

**Tests**: required (builder rules 2026-12-25: a test and a plant per acceptance point). A task is ticked only from a build or test log.

## Phase 1: User Story 1 - A late write by another program survives (P1)

- [ ] T001 [US1] In src/platform/platform.cpp a new checkedPlace (the hold: detail::holdWithoutWriters in src/platform/platform_windows.cpp and src/platform/platform_posix.cpp; checkedReplace unchanged for the plan writes): move the target aside (no replace), run the check on the moved file (Windows: held without write or delete sharing), place tmp with a no-replace move, delete the set-aside file; on a refusal put it back without replacing or name it; `io.changed` when a file took the name (FR-001..FR-003)
- [ ] T002 [US1] In include/midigenesis/core/checked_replace.h: declare checkedPlace, whose check receives the path to read; document io.changed and the empty-name moment (FR-001)
- [ ] T003 [US1] In tools/ledger/ledger.cpp: refuseStale reads the path it is given; a new writeLedgerFile (declared in tools/ledger/ledger.h) maps io.changed to a `stale ledger` refusal naming the files; saveLedger refuses, after the lock, when a set-aside file of a stopped save lies beside the ledger (FR-002, FR-005)
- [ ] T004 [US1] In tools/ledger/ledger.cpp: test switch MG_LEDGER_TEST_FAULT=after-check-race (test copies only) copies MG_LEDGER_TEST_RACE_FROM to the ledger's name right after the last check (FR-006)
- [ ] T005 [US1] In tests/ledger_cpp/planning/stale.cmake: after-check race -> exit 1, the ledger holds exactly the other writer's bytes, the checked old ledger stays under its set-aside name and no temporary file is left; a planted leftover set-aside file -> refused naming it; a clean save is byte-identical to today's case; AS2 stays the existing late-race case; one planted run covers AS1 and AS4 (US1 AS1-AS4)
- [ ] T006 [US1] Plants C:/GIT/MidiGenesis-tmp/w-4780/plants/4880-replace-after-check.patch (today's order), C:/GIT/MidiGenesis-tmp/w-4780/plants/4880-no-leftover-check.patch and C:/GIT/MidiGenesis-tmp/w-4780/plants/4880-reader-missing.patch; each turns governance.r8_ledger_stale red
- [ ] T008 [US1] In tools/ledger/ledger.cpp loadLedger: a missing ledger beside a set-aside one is read again for about two seconds, then refused with "a save was stopped; the ledger is kept as ..." and the step that puts it back, never FileNotFoundError; MG_LEDGER_TEST_FAULT=stop-after-set-aside (test copies only) ends the save between its two steps (FR-007, US1 AS5)
- [ ] T009 [US1] In tests/ledger_cpp/planning/stale.cmake: the killed save leaves no ledger under its name and the whole old ledger under the set-aside name; `summary` names the stopped save and the step; after the rename it reads as before (US1 AS5, SC-003)
- [ ] T007 [US1] Shared build (after the lead's yes): build mg_ledger; run governance.r8_ledger_stale and governance.r8_ledger_roundtrip clean and with each plant

## Dependencies

- Code tasks before the test task of the same story; the plant after the test; the build after all code and plants.
- No [P] tasks: each story touches one or two files in sequence.

## Implementation Strategy

US1 is the whole MVP.
