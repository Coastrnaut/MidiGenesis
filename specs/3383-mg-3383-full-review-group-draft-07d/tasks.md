# Tasks: Common patterns are labelled common, apart from near-copies (MG-3383)

**Input**: [spec.md](spec.md), [plan.md](plan.md), [data-model.md](data-model.md), [contracts/classification.md](contracts/classification.md)
**Tests**: requested by the spec (SC-001..SC-004).

CTest regex: `^(core\.screen_common_label|core\.screen_weighted|core\.screen_.*|core\.r6_screen|cli\.r6_studio_screen|backlog\.r8_360\..*|cli\.screen_common_label)$`
Planted fault (a patch file outside the repository): "common when any shared sequence is common" labels the distinctive motif `common_pattern`; the US2
assertion (`near_copy`) fails on it.

## Phase 1: Setup

- [X] T001 Read the background block (document frequencies) and the match-row loop of src/analysis/originality_screen.cpp on main, and the MG-1242 `weighted` case of tests/core_standalone/screen_modes_check.cpp. (reader tick02, 2026-12-24: the named files exist; reading task, its result is T002-T003)

## Phase 2: Foundational

- [X] T002 In src/analysis/originality_screen.cpp keep, beside `docFreq`, each background piece's label and distinct sequence set (a piece holds a sequence when any of its screened lines contains it, each piece once); when `weighted`, each Row keeps its distinct shared sequences (song line and reference line, the ones the overlap counts). No output change yet. (reader tick02, 2026-12-24: src/analysis/originality_screen.cpp:364, :450-466)

## Phase 3: User Story 1 - a common pattern is labelled common with its source (P1)

**Independent test**: the blues fixture gives `common_pattern`, share 1, sources the three pieces (SC-001).

- [X] T003 [US1] In src/analysis/originality_screen.cpp, after the final hit flags (after the MG-3806 minimum-span rule), write `m["classification"]` only when `weighted`: `label` "`common_pattern` | `near_copy` | `no_hit`" (`no_hit` when neither `hit` nor `run_hit`; otherwise `common_pattern` when `common_share` >= 0.8, else `near_copy`); `common_share` (shared sequences held by at least 2 pieces / distinct shared sequences, 0 when none); `sources` (hit rows only: pieces holding at least one shared sequence, {label, sequences}, at most 8 by sequences descending then label; empty on `no_hit`); `sources_dropped`; `rule` = the FR-006 text word for word. Add a one-line MG-3383 note to the background comment in include/midigenesis/analysis/originality_screen.h. (reader tick02, 2026-12-24: src/analysis/originality_screen.cpp:251-288, :570; include/midigenesis/analysis/originality_screen.h:77-78)
- [X] T004 [US1] Add case `common_label` to tests/core_standalone/screen_modes_check.cpp with the US1 blues fixture (12-bar walking bass, chords I I I I IV IV I I V IV I V, song and reference in C, three background pieces in other keys, two unrelated pieces): label, share 1, the three sources with their counts; hit, run_hit, max_overlap, outcome and row order equal to the same screen without a background (SC-003). (reader tick02, 2026-12-24: core.screen_common_label Passed)
- [X] T005 [US1] Register `core.screen_common_label` in tests/screen_modes_core.cmake (PASS_REGULAR_EXPRESSION "screen_modes_check common_label: OK", TIMEOUT 300). (reader tick02, 2026-12-24: tests/screen_modes_core.cmake:7; core.screen_common_label Passed)

## Phase 4: User Story 2 - a near-copy is never hidden as common (P1)

**Independent test**: the distinctive motif gives `near_copy` with its two sources; the planted fault fails (SC-002).

- [X] T006 [US2] In the `common_label` case: the distinctive 16-note motif whose first 6-note sequence only is held by two pieces gives `near_copy` and those two sources. (reader tick02, 2026-12-24: tests/core_standalone/screen_modes_check.cpp:1115; core.screen_common_label Passed)
- [X] T007 [US2] In the same case: an unrelated row is `no_hit` with empty sources and `sources_dropped` 0; a hit row with 5 distinct shared sequences, 4 of them common, has share 0.8 and `common_pattern`; a background piece equal to the reference counts as one piece. (reader tick02, 2026-12-24: tests/core_standalone/screen_modes_check.cpp:1120-1135; core.screen_common_label Passed)

## Phase 5: The person's way and the page

- [X] T010 [US1] Case `common_label` of tests/core_standalone/screen_labels_cli_check.cpp, registered as `cli.screen_common_label` in tests/screen_modes_core.cmake: `studio screen` on a song file and a references manifest with a `background` list gives `common_pattern` with its sources, `near_copy` and `no_hit`; without the list no row has a classification (SC-005). (reader tick02, 2026-12-24: cli.screen_common_label Passed)
- [X] T011 [US1] Name `classification` in the output description in src/cli/studio/studio_screen.cpp and, with the background list and the sentence that 2 and 0.8 are not calibrated, in docs/cli/README.md (FR-008); regenerate the command catalog after the build. (reader tick02, 2026-12-24: src/cli/studio/studio_screen.cpp:217, docs/cli/README.md:4708, tests/resources/generated/reference/cli/command-catalog.md:10410)

## Phase 6: Polish

- [X] T008 Byte identity (FR-005, SC-004): the case asserts no `classification` key without a background; `cli.r6_studio_screen` keeps tests/fixtures/r6_screen/golden_screen.json byte-identical (never run with UPDATE); a rerun of the case's reports is byte-identical (FR-007). (reader tick02, 2026-12-24: tests/core_standalone/screen_modes_check.cpp:1082-1085; core.screen_common_label, cli.r6_studio_screen Passed)
- [X] T009 Run `ctest -N -R` with the regex above (not empty), then the regex through the test token; apply the planted-fault patch once and record that the case fails. (reader PL, 2026-12-24: plant log spec-handover/MG-3383-plants-run-2026-12-24/planted-3383-any-common-sequence.log: core.screen_common_label and cli.screen_common_label fail; baseline-3874cf45.log 21 of 21 passed)

## Dependencies

T001 → T002 → T003 → T004/T005 → T006/T007 → T010/T011 → T008 → T009.
