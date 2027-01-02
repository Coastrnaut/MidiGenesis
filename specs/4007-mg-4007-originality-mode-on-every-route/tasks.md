# Tasks: The originality check searches every voice on every route (MG-4007)

**Input**: Design documents from `/specs/4007-mg-4007-originality-mode-on-every-route/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/screen-mode.md; MG-5009 and MG-4009 below on the same branch

**Tests**: every requirement has a test and a planted fault. A task is marked done only from a build or test log.

## Phase 1: Setup

- [x] T001 Register `mcp.screen_mode` and `export.bundle_screen_mode` in tests/originality_screen.cmake with the new program tests/core_standalone/mg4007_screen_mode_check.cpp

## Phase 2: Foundational

None: the core has the modes, and MG-4009 gives a reference its grid.

## Phase 3: User Story 1 - An assistant finds a copied inner voice (P1)

**Goal**: `score.screen` takes a mode and searches every note on both sides.

**Independent Test**: `mcp.screen_mode`

- [x] T002 [US1] Write the case `tool` in tests/core_standalone/mg4007_screen_mode_check.cpp: the inner line in the song and in the reference, all three modes, an unknown mode, the published result form, the note beside the error numbers (FR-001, FR-002, FR-006, FR-007, SC-001, SC-004) [planted: the mode is accepted and ignored; the form of the call accepts any word; only the top line of the reference is kept; the form doesn't list the mode; the note is left out]
- [x] T003 [US1] Add the optional field `mode` ("one of `top`, `all_voice`, `combined`"), the whole song of a reference in the last two modes and the result form in src/mcp/tools/inspection_tools.cpp; leave the tool's own sentence as it is (overtaken: the approved sentence is in, T36 decision 505)

## Phase 4: User Story 2 - The exported file says what the window said (P1)

**Goal**: the file has the mode that the page shows.

**Independent Test**: `backlog.mg4007.window_export_mode`

- [x] T004 [US2] Write the case `bundle` in tests/core_standalone/mg4007_screen_mode_check.cpp: for each mode the file is the report of that mode with the baseline and names it (FR-003) [planted: the export doesn't pass the mode on]
- [x] T005 [US2] Add `BundleOptions::screenMode` (default `top`) in include/midigenesis/export/package.h and pass it on in src/export/package.cpp
- [x] T006 [US2] Write the slot `exportMode` in tests/gui/test_originality_panel.cpp, registered as `backlog.mg4007.window_export_mode` in tests/qt/CMakeLists.txt: clear in Top line and hit in All tracks together, on the page and in the file; a choice changed after the run; the sentence of the page (FR-004, FR-008, SC-002) [planted: the file stays on Top line; the page still says "always in the mode Top line"]
- [x] T007 [US2] Add `mode()` to src/gui/originality_panel.h and .cpp, use it in src/gui/mainwindow.cpp where the references are filled, and change the sentence of the page

## Phase 5: User Story 3 - Everything else stays (P1)

**Goal**: no byte changes without a mode.

**Independent Test**: both core tests

- [x] T008 [US3] In both cases of tests/core_standalone/mg4007_screen_mode_check.cpp: without a mode the bytes are those of `top`, with a reference in chords too, and the result is the stated one (FR-005, SC-003) [planted: the default of the tool, and that of the export, is `combined`]

## Phase 6: Polish

- [x] T009 [P] Name the mode in the row of `score.screen` in docs/mcp/README.md
- [x] T010 (decision 494: planted runs not made; the quickstart run has no log) Run quickstart.md and every planted fault, one build each, from logs
- [x] T011 Renew tests/fixtures/mcp/interop/tools.catalog.txt, tests/cli/studio/toolsafety/census.golden.json and the lists of tests in a last commit of their own

## Dependencies

T001 first. T002 before T003; T004 before T005; T006 before T007; T007 needs T005. T008 needs T003 and T005. T011 is last and needs a build.

**Parallel**: story 1 and story 2 touch different product files; their tests share one file. T009 at any time.

## Implementation Strategy

Story 1 alone helps assistants. All three join together with MG-5009 and MG-4009, and the tool's sentence is approved (T36, decision 505).
