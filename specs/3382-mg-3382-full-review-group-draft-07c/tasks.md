# Tasks: A local match is reported with its maximum run and places, under the global threshold (MG-3382)

**Input**: [spec.md](spec.md), [plan.md](plan.md), [data-model.md](data-model.md), [contracts/local-summary.md](contracts/local-summary.md)
**Tests**: requested by the spec (SC-001..SC-005).

CTest regex: `^(core\.screen_.*|core\.r6_screen|cli\.r6_studio_screen|backlog\.r8_360\..*|cli\.screen_local_summary)$`
Planted fault "total only" as a patch file outside the repository (the maximum run is taken from `total_equal_notes`): R1
and R2 get the same maximum run and the US2 assertion fails.

## Phase 1: Setup

- [X] T001 Read `findSpans` and the combined branch of `originalityScreenJson` on main (src/analysis/originality_spans.cpp, src/analysis/originality_screen.cpp) and note the order of `spans.entries` and the shared 64-entry counter. (reader tick01, 2026-12-24: noted in plan.md:32; used at src/analysis/originality_spans.cpp:387-393)

## Phase 2: Foundational

- [X] T002 Add per-reference counts to `SpanReport` in include/midigenesis/analysis/originality_spans.h and fill them in `findSpans` in src/analysis/originality_spans.cpp: for each reference, `places` = `kept.size()` (after one-per-place, before the cap), `total_equal_notes` = sum of `equal` over `kept`, the maximum run = the first passage with the most equal notes in `kept` order (as JSON with `notes_equal`, `notes_changed`, `beats` counted in the reference, `song_bars`, `reference_bars`), and the listed places = the kept passages that got an entry under the shared cap (`song_bars`, `reference_bars`, `notes_equal`). No existing field changes. (reader tick01, 2026-12-24: include/midigenesis/analysis/originality_spans.h:40-50, src/analysis/originality_spans.cpp:379-396; core.screen_local_summary Passed)

## Phase 3: User Story 1 - a local match under the global threshold is stated (P1)

**Independent test**: the one-motif song gives `local_under_global`, maximum run 8, both places right (SC-001).

- [X] T003 [US1] In src/analysis/originality_screen.cpp (combined branch only) build `local_summary`, one entry per reference in source order: `source`; `global` {`value` = largest `overlap` of that reference's match rows, or 0 with `note` "no top-line rows"; `threshold` = the report's value; `threshold_status` = the report's status}; `status` by "global = value >= threshold; local = places > 0" (local_under_global | global_and_local | global_only | no_local_match); `maximum_run` (absent without passages); `places`; `total_equal_notes`; `places_listed`; `places_dropped` = places minus listed; `statement` by status as in FR-004 ("1 place" in the singular; changed notes named). Modes top and all_voice untouched. (reader tick01, 2026-12-24: src/analysis/originality_screen.cpp:216-247, :720-723; core.screen_local_summary Passed)
- [X] T004 [US1] Add case `local_summary` to tests/core_standalone/screen_modes_check.cpp (synthetic material only): one-motif song (SC-001); the 0.8 tempo copy found with maximum run 8 notes and 8 beats (SC-003); song equal to a reference gives `global_and_local`; overlapping 7-note pieces (notes 1-7, 3-9, 5-11 and so on, set apart by unrelated notes) whose overlap reaches the threshold give `global_only` with no maximum run; an unrelated reference gives `no_local_match` (SC-005); a tie of two passages picks the first in passage order; statements equal the FR-004 lines. (reader tick01, 2026-12-24: tests/core_standalone/screen_modes_check.cpp:948-1002, tie :1024; core.screen_local_summary Passed)
- [X] T005 [US1] Register `core.screen_local_summary` in tests/screen_modes_core.cmake (PASS_REGULAR_EXPRESSION "screen_modes_check local_summary: OK", TIMEOUT 300). (reader tick01, 2026-12-24: core.screen_local_summary registered and Passed)

## Phase 4: User Story 2 - disjoint and contiguous matches read differently (P1)

**Independent test**: R1 (8, 8, 64) and R2 (64, 1, 64), both `local_under_global` (SC-002).

- [X] T006 [US2] In the `local_summary` case of tests/core_standalone/screen_modes_check.cpp build R1, R2 and the song as in US2 (320 quarter notes each, pairwise different 8-note passages each followed by 4 unrelated notes, one 64-note passage) and assert the two summaries. (reader tick01, 2026-12-24: screen_modes_check.cpp:1004-1027; core.screen_local_summary Passed)
- [X] T007 [US2] In the same case, a song with more than 64 passages over two references: `places` counts all, `places_listed` follows the shared cap, `places_dropped` the rest. (reader tick01, 2026-12-24: screen_modes_check.cpp:1028-1037; core.screen_local_summary Passed)

## Phase 5: The person's way and the page

- [X] T010 [US1] Write tests/core_standalone/screen_labels_cli_check.cpp (case `local_summary`), registered as `cli.screen_local_summary` in tests/screen_modes_core.cmake (links mg_studio_cli): `studio screen --mode combined` on a song file and a references manifest gives the summary, and a passage with one changed note says "longest N equal notes with 1 changed between them" (SC-006). (reader tick01, 2026-12-24: tests/core_standalone/screen_labels_cli_check.cpp:116-121; cli.screen_local_summary Passed)
- [X] T011 [US1] Name `--mode combined` and `local_summary` in the output description in src/cli/studio/studio_screen.cpp and in both `studio screen` rows of docs/cli/README.md (FR-008); regenerate the command catalog after the build. (reader tick01, 2026-12-24: studio_screen.cpp:189, :201, docs/cli/README.md:4708, command-catalog.md:10401; governance.r6_studio_catalog_docs Passed)

## Phase 6: Polish

- [X] T008 Byte identity (SC-004, FR-006, FR-007): the `local_summary` case reruns the combined report and compares bytes, and asserts that the top and all_voice reports of its fixture hold no `local_summary` key; `cli.r6_studio_screen` keeps its top-mode golden tests/fixtures/r6_screen/golden_screen.json byte-identical (never rewritten with UPDATE); `core.r6_screen`, `core.screen_*` and `backlog.r8_360.*` stay green. (reader tick01, 2026-12-24: screen_modes_check.cpp:973-974; cli.r6_studio_screen, core.r6_screen, core.screen_*, backlog.r8_360.* Passed)
- [X] T009 Run `ctest -N -R` with the regex above (the list must not be empty), then the regex through the test token; apply the planted-fault patch once and record that the case fails. (reader PL, 2026-12-24: plant log spec-handover/MG-3382-plants-run-2026-12-24/planted-3382-total-only.log: core.screen_local_summary fails; baseline-1bd45a01.log 21 of 21 passed)

## Dependencies

T001 → T002 → T003 → T004/T005 → T006/T007 → T010/T011 → T008 → T009. US2 reuses T002/T003.
