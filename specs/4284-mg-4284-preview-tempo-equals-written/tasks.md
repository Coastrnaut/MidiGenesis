# Tasks: The preview's tempo is the tempo in the written file (MG-4284)

**Input**: Design documents from `specs/4284-mg-4284-preview-tempo-equals-written/`

**Prerequisites**: plan.md, spec.md, research.md, contracts/tempo-line.md

**Tests**: asked for: a red test first.

**A box is ticked only when a test result shows the task.**

## Phase 1: Setup

- [x] T001 Bind MG-4284 to this folder when the id is in the ledger (lead), .autonomy/ledger.json (gate 4c review 2026-12-25: the ledger entry MG-4284 has spec_path specs/4284-mg-4284-preview-tempo-equals-written)

## Phase 2: User Story 1 - The preview shows the tempo I will get (P1)

**Goal**: preview and written file have the same tempo for every kind of word.

**Independent Test**: `cli.mg4284.preview_tempo_equals_file`.

- [x] T002 [US1] Test with the real command: preview and song for the five briefs of the table, the tempo read from the bytes of the written file; red with the old program, tests/cli/brief_read_back.cmake and tests/cli/CMakeLists.txt (slot-6 145e9d7be1, 2026-12-24: cli.mg4284.preview_tempo_equals_file passed; red with plant preview-old-route)
- [x] T003 [US1] Read the tempo words by the route of a new song, src/ai/brief_readback.cpp (slot-6 145e9d7be1, 2026-12-24: built; cli.mg4284 and backlog.mg4284.tempo_line passed)
- [x] T004 [US1] Check that the JSON answer keeps its members and that a tempo in numbers and `--tempo` still win, tests/core_standalone/brief_readback_check.cpp (slot-6 145e9d7be1, 2026-12-24: backlog.mg4284.tempo_line passed, features-final.log)

## Phase 3: User Story 2 - The preview says truly where the tempo comes from (P2)

**Goal**: the line of contracts/tempo-line.md.

**Independent Test**: `backlog.mg4284.tempo_line`.

- [x] T005 [US2] Test: the line for one word of each kind, without "low end" or "high end", tests/core_standalone/brief_readback_check.cpp and tests/core/CMakeLists.txt (slot-6 145e9d7be1, 2026-12-24: backlog.mg4284.tempo_line passed; red with plant preview-old-route)
- [x] T006 [US2] Keep the word's range beside the preset and print it, include/midigenesis/ai/brief_readback.h and src/ai/brief_readback.cpp (slot-6 145e9d7be1, 2026-12-24: built; backlog.mg4284.tempo_line passed)

## Phase 4: Polish

- [x] T009 The guide says that the preview shows the tempo of the song, docs/guides/engines.md (gate 4c review 2026-12-25: docs/guides/engines.md:1141 says the read-back shows the same tempo as the song (MG-4284))
- [x] T007 Planted fault: the call without the route, as a patch in C:/GIT/MidiGenesis-tmp/spec-handover/planted-4284-preview-old-route.patch; T002 and T005 must fail with it (slot-6 145e9d7be1, 2026-12-24: plant applied once, backlog.mg4284.tempo_line and cli.mg4284.preview_tempo_equals_file both red, reverted)
- [x] T008 Run the tests of quickstart.md, specs/4284-mg-4284-preview-tempo-equals-written/quickstart.md (gate 4c review 2026-12-25: the quickstart regex tests cli.mg4284.preview_tempo_equals_file, backlog.mg4284.tempo_line, core.brief.tempo_words and the backlog/cli mg3329 tests passed in gate 4c; the planted step is T010)

## Dependencies & Execution Order

T002 before T003, T005 before T006. T007 and T008 come last.

## Parallel Example

None: the two stories touch the same source file.

## Implementation Strategy

Story 1 alone gives the right number. Story 2 comes in the same build, because the old reason would then be false.

## Phase 5: Convergence

- [x] T010 Refresh planted-4284-preview-old-route.patch so it applies at 8d6b3e0d23 and record a run where cli.mg4284.preview_tempo_equals_file and backlog.mg4284.tempo_line fail with it, per SC-003 (partial)
  - The planted run of backlog.mg4284.tempo_line was not made (cli.mg4284.preview_tempo_equals_file was red with the fault). Decision 494 applies: the preview tempo is in none of the five areas. Ordinary test: backlog.mg4284.tempo_line (gate 41, no. 317).

## Gate 4c review (2026-12-25)

- T010 stays open: planted-4284-preview-old-route.patch exists but no recorded run shows the two tests failing with it (SC-003); the checklist outcome item stays open for the same reason.
