# Tasks: Song factory per-song listening notes (MG-3663)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/notes.md
**Tests**: requested (AC-3: tests on dev fixtures).

## Phase 1: Setup

- [X] T001 Register `core.factory_notes` (tests/core/test_factory_notes.cpp, PASS "factory_notes_check: OK") in tests/core/CMakeLists.txt and `cli.factory_notes` (tests/cli/factory_notes.cmake) in tests/cli/CMakeLists.txt

## Phase 2: Foundational

- [X] T002 Declare `kNotesFile`, `kNotesSchema`, `renderNotes(dir)`, `writeNotes(dir)`, `checkNotes(dir)` and `qualityPhrase(text)` in include/midigenesis/orchestration/factory_notes.h

## Phase 3: User Story 1 - Notes for a delivered song (P1)

- [X] T003 [US1] Render the layout of data-model.md from record.json and events.jsonl in src/orchestration/factory_notes.cpp: facts keys `bars`, `seconds` (as M:SS), `bpm`, `metre`, `feel`, `lanes_used`, `lanes_total`; empty lists left out; `Facts: none recorded yet.` without a scores step; EST times via `estOf`; LF only
- [X] T004 [US1] `writeNotes` writes notes.txt atomically and returns its sha256, in src/orchestration/factory_notes.cpp
- [X] T005 [US1] Pinned expected text for a planted delivered record, rendered twice, in tests/core/test_factory_notes.cpp

## Phase 4: User Story 2 - Listening is a recorded event (P1)

- [X] T006 [US2] Add kind `listen` in src/orchestration/factory_record.cpp: "author kind person only, data.text 1-2000 characters, optional data.where up to 200 characters, no files"
- [X] T007 [US2] Listening section with author, EST time, text and place in src/orchestration/factory_notes.cpp
- [X] T008 [US2] Tests: a person's listen event is listed and "not listened to yet" goes; tool or agent authors, empty or long text, files and secret text are refused, in tests/core/test_factory_notes.cpp

## Phase 5: User Story 3 - Held songs and staleness (P1)

- [X] T009 [US3] `HELD BACK:` first line from the latest state reasons; `factory.notes_record` and `factory.notes_state` refusals; `checkNotes` with `factory.notes_missing` and `factory.notes_stale`, in src/orchestration/factory_notes.cpp
- [X] T010 [US3] Tests: held record, a tampered file (notes_record), a replied-only record (notes_state), a hand edit (stale) and a missing file, in tests/core/test_factory_notes.cpp

## Phase 6: User Story 4 - No quality claims (P2)

- [X] T011 [US4] `qualityPhrase` with the fixed list of spec.md Clarifications (case-insensitive, word boundaries); `factory.notes_quality` names field and phrase, in src/orchestration/factory_notes.cpp
- [X] T012 [US4] Tests: every listed phrase is refused in tool text; a person's listen text keeps it; "greatest" or "bestow" are not matched, in tests/core/test_factory_notes.cpp

## Phase 7: CLI and polish

- [X] T013 `factory notes write|check|show DIR` in src/cli/factory_cli.cpp (exit 0, 3 or 5 as in contracts/notes.md) and in the usage text
- [X] T014 CLI script tests/cli/factory_notes.cmake: build a dev record, write, check, listen, stale, rewrite, check
- [X] T015 [P] Document the notes commands in docs/cli/README.md
- [X] T016 Build, reconfigure for the new source file, and run `core.factory_notes`, `cli.factory_notes`, `core.factory_record`, `cli.factory_record`, `cli.usage_exit_code` and `cli.help`

## Dependencies

T002 comes before T003-T012. T006 comes before T007 and T008. T013 comes after T004 and T009.

## Implementation strategy

The MVP is US1 plus US3; US2 and US4 land in the same unit.
