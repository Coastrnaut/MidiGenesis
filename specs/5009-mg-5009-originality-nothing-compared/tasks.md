# Tasks: The originality screen doesn't say "clear" when nothing could be compared

**Input**: Design documents from `specs/5009-mg-5009-originality-nothing-compared/`

**Tests**: required; each stands before its code and names the planted fault that must turn it red.

A box is ticked only from a build or test log.

## Phase 1: Setup

- [x] T001 (decision 494: planted runs not made) Register `core.mg5009.nothing_compared`, `.limits`, `.some_compared`, `.same_bytes` and `.readers` in tests/screen_modes_core.cmake with the new program tests/core_standalone/mg5009_nothing_compared_check.cpp

## Phase 2: Foundational

**Purpose**: E32 must know the new words before the screen can write them.

- [x] T002 (research.r7_equiv_e32 passed, c43-logs/e32b.log sha256 04a2ca7e57c7942870c25c94fbeabfcbf0a10a2f02426c1c753c8f41845a21f2; decision 494: planted runs not made) Test `evidence.mg5009.e32_only_hit` in tests/evidence/entries/test_e32_not_compared.cpp, registered in tests/evidence/entries/CMakeLists.txt, and `not_compared_cases` in tests/r6/e32/test_e32_entry.py, which runs `mg_evidence entry analyze --entry E32` on planted records: a copy with `not_compared` on both sides, a copy and a negative pair without any value, an unknown word; it checks n and hits of the screen and of the guard (FR-008, FR-009) [planted: every word except "clear" is found; a pair without a value is left out; an unknown word counts as not found]
- [x] T003 `screenWord` and `countNotCompared` in tools/evidence/entries/e32_guards.h and e32.cpp, used where a pair is scored (FR-008)
- [x] T019 Write FR-011 at the head of tools/evidence/entries/e32.cpp: a recorded run is checked with the version that recorded it

## Phase 3: User Story 1 - Nothing could be compared (P1)

**Goal**: no false "clear". **Independent test**: a drums-only song against one good reference.

- [x] T004 (decision 494: planted runs not made) [US1] Test `core.mg5009.nothing_compared` in tests/core_standalone/mg5009_nothing_compared_check.cpp: drums-only song, drums-only reference, a reference without tracks and six short notes, in all three modes, each with word and reason; no reference and an empty bar range stay `not_screened`; with chosen bars or tracks the sentence says "the chosen part of the song" (FR-002, FR-005, FR-004, SC-001) [planted: "clear" whenever nothing hit]
- [x] T005 (decision 494: planted runs not made) [US1] Test `core.mg5009.limits` in the same file: six notes over eight beats against itself hit in Top line; seven quarter notes against itself hit in Top line and are not compared in All tracks together; two pitches; two short tracks that form one long line; rhythm alone in Every voice; `no_common_rule`; a line whose latest end is not that of its last note (FR-001) [planted: 6 notes are always too short; All tracks together uses the limits of Top line; rhythm alone counts]
- [x] T006 [US1] Say in include/midigenesis/analysis/originality_spans.h and src/analysis/originality_spans.cpp whether the song and each reference have a line that can reach the minimum
- [x] T007 [US1] Decide the reason per reference and the outcome in src/analysis/originality_screen.cpp; describe both in include/midigenesis/analysis/originality_screen.h
- [x] T008 [US1] Change the expectations that the spec names in tests/core_standalone/r6_screen_check.cpp and tests/core_standalone/screen_modes_check.cpp, each with its reason

## Phase 4: User Story 2 - Only some references could be compared (P1)

**Goal**: the reference that was left out is named. **Independent test**: one good reference and one with drums only.

- [x] T009 (decision 494: planted runs not made) [US2] Test `core.mg5009.some_compared` in tests/core_standalone/mg5009_nothing_compared_check.cpp: no hit, a hit, two left out in the given order; listed plus compared is the number given (FR-003, FR-005, SC-002) [planted: the drums-only reference isn't named; a left-out reference turns a hit into `not_all_compared`]
- [x] T010 (decision 494: planted runs not made) [US2] Test `core.mg5009.same_bytes` in the same file: with every reference compared there is no `left_out` and the report has exactly the top-level keys of before, in all modes; the stored hashes of older tests cover the bytes (SC-003) [planted: an empty list is written]
- [x] T011 [US2] Write `left_out` in src/analysis/originality_screen.cpp

## Phase 5: User Story 3 - Every reader knows the new words (P2)

**Goal**: no reader turns the word back into a false one. **Independent test**: each reader gets a report in which nothing was compared.

- [x] T012 (decision 494: planted runs not made) [US3] Test `core.mg5009.readers` in tests/core_standalone/mg5009_nothing_compared_check.cpp: the comparison of detectors says "unknown"; the album pair passes the word on; the published lists of `studio screen` and `score.screen` hold the five words; with `eligible_sources` in the report, it equals the number compared (FR-006, FR-007, FR-009, FR-010); the bundle export and the search for varied songs copy the word, which the existing test of the exported file and a run of the search show [planted: the comparison says "no match"; the tool's list holds only hit and clear]
- [x] T013 (the sentence is approved since, T36, decision 505) [P] [US3] Widen the lists in src/cli/studio/studio_screen.cpp and src/mcp/tools/inspection_tools.cpp and describe `left_out`; leave the sentence that describes `score.screen` as it is
- [x] T014 (decision 494: planted runs not made) [P] [US3] Test `backlog.mg5009.window_not_compared` (case `notCompared`) in tests/gui/test_originality_panel.cpp, registered in tests/qt/CMakeLists.txt: both sentences and the list (FR-006) [planted: "not screened" is shown]
- [x] T015 [US3] Show both in src/gui/originality_panel.cpp

## Phase 6: Polish

- [x] T016 [P] Describe the five results in docs/cli/README.md, the page of the window and include/midigenesis/analysis/album_duplicates.h
- [x] T017 (research.r7_equiv_e32 in c43-logs/e32b.log; decision 494: planted runs not made) Run the tests of quickstart.md and every planted fault from a build log
- [x] T018 Renew tests/fixtures/mcp/interop/tools.catalog.txt, tests/cli/studio/toolsafety/census.golden.json tests/resources/generated/reference/cli/command-catalog.md and the lists of tests in a last commit of their own

## Dependencies

T002-T003 before the rest. T006 before T007, T007 before T011. US2 needs US1; US3 needs US1 and US2. T018 is last and needs a build.

## Parallel work

T013, T014 and T016 touch different files.

## Implementation strategy

US1 alone already removes the false "clear". US2 names what was left out. All three join together, with MG-4007 and the owner's sentence for `score.screen`.
