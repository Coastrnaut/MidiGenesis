# Tasks: The status bar settles when it is narrow

**Input**: Design documents from `specs/5287-mg-5287-status-bar-settles/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/status-bar-fit.md, quickstart.md

**Tests**: requested (test first; SC-004 asks for a test that fails today and passes after the repair).

**Logs**: `C:/GIT/MidiGenesis-tmp/spec-handover/mg-5287/`. A box is ticked only from its log or a reader's report, the
source named.

**Limits of this run** (lead's brief): no build until a tree is given after gate 12's wide run has started; syntax check
only before that; no planted fault; no push; no ledger write.

## Phase 1: Setup

- [X] T001 Make the log folder `C:/GIT/MidiGenesis-tmp/spec-handover/mg-5287/` and note the branch base (4aab945a0d) in `C:/GIT/MidiGenesis-tmp/spec-handover/mg-5287/base.txt`

Ticks: T001 from `base.txt`; T002 and T004 from `syntax1.log` (both files clean under `cl /Zs`, quick pool, 12-28). T003
and T005 from `red-run-3.log` (slot-4 at a4f1a816e5, today's fit: `test_status_bar_settles` and `backlog.mg_5287.settles` both
registered and red, 6 of 8 failed in each, every failure a count above the bound, 1017 to 3888 layouts a second, and every
text check passed, so the texts of today's code match the rule). Earlier red logs: `red-run.log` (55fafdbce7: also red, but
three test faults, a "wide" of 1600 px that is narrow at the test font, a window width check of 440 px the window can't reach
(least 870 px), a font step that changed nothing) and `red-run-2.log` (e6c4ef1dd4: the font step still too small); the
test was corrected after each, before the repair. T006 from `green-build.log` (fa51d8eba2, repair.patch with the font in
the key, built without a warning); T007 from `syntax-repair-draft.log` (the patch before the font line) and `green-build.log`
(the final file compiled, 0 warnings); T008 from `green-run.log` and `green-run-2.log` (1937c3b4d8: 8 of 8 in both names,
every count 0, the studio window 870 px, its bar compact, 0 layouts of any widget); T011 from `t011-reread.log`. T009 from `area-short-run.log` (the bar's controls, 18 of 18 passed) and `area-run-part1.log` plus
`area-run-2.log` (every test registered from tests/gui at 1937c3b4d8, 1183 selected, test_provider_panel left out by the
E list: 45 passed before a stop for the disk limit, then the other 1138 passed, 100%).

## Phase 2: Foundational

None: the test and the repair touch one source file and one new test file.

## Phase 3: User Story 1 - A narrow window costs no processor time (Priority: P1) 🎯 MVP

**Goal**: a status bar left alone is laid out at most 5 times in one second at every width, with the texts of today.

**Independent Test**: `test_status_bar_settles` offscreen: counts the bar's layout requests in one second, 200 ms after
each show or change, and checks every control's texts against the rule in contracts/status-bar-fit.md.

### Tests for User Story 1 (written first, red before the repair)

- [X] T002 [US1] Write `tests/gui/test_status_bar_settles.cpp`: six slots on a test bar (top-level `QStatusBar`, fixed width) with three ranked label controls, a tool button of equal rank to one of them, a spoken label and one plain label without short text; a layout-request counter; an oracle for the texts from contracts/status-bar-fit.md rules 1-5 using probe widgets of the same type and font; slots `settlesAtSeveralWidths` (fits, a little too narrow, much too narrow, 420 px), `settlesAfterATextChange`, `settlesWithLongerWords`, `settlesBackToWide`, `refitsOnEachTrigger` (a font change, a control hidden and shown again, a rank change, a text set straight on a control, a plain widget's text made longer: each gives the rule's texts and settles), `studioWindowSettles` (MainWindow offscreen at 420 px, temporary settings and workspace, no audio, checks the bar is compact, then counts); bound `<= 5` per counted second (FR-001, FR-002, FR-003, SC-001..SC-003)
- [X] T003 [US1] Add the ledger name `backlog.mg_5287.settles` (runs `test_status_bar_settles`) with `RESOURCE_LOCK qt-offscreen` and `TIMEOUT 300` in `tests/qt/CMakeLists.txt`
- [X] T004 [US1] Syntax check the test file through the quick pool (`cl /Zs` from the tree's compile commands); log `syntax1.log`
- [X] T005 [US1] Red run, when a build tree is given: build `test_status_bar_settles` only, run `^(test_status_bar_settles|backlog\.mg_5287\.settles)$` offscreen with `--timeout 900`; the counting checks fail on today's code with counts above 5 and the text checks pass; log `red-run.log` (SC-004)

### Implementation for User Story 1

- [X] T006 [US1] In `src/gui/status_bar_fit.cpp`: build the fit key (data-model.md: the content width; for each counted widget its address, visibility, size hint width and minimum size hint width; for each opted-in control its address, full text, short text, rank, shown text and shown short); take it at the end of each fit; return at the start of `fit()` when the key is the same as the stored one (FR-004); the texts rule itself unchanged (FR-002)
- [X] T007 [US1] Syntax check `src/gui/status_bar_fit.cpp` and the test through the quick pool; log `syntax2.log`
- [X] T008 [US1] Green run: the same selection as T005 after the repair; every slot passes, each count at most 5; log `green-run.log` (SC-001..SC-004)

## Phase 4: Polish & Cross-Cutting Concerns

- [X] T009 Area tests (cycle-time rule 2b, touched `tests/gui` and `src/gui`): first the tests of the bar's controls (`test_ai_activity_view`, `test_ai_connection_wiring`, `test_connection_status_indicator`, `test_storage_status`, `test_studio_storage`, and the factory batch tests), then every test registered from `tests/gui` (the `mg_studio_tests` programs and their ledger names), offscreen, `--timeout 900`, selected by name, outside the E list; log `area-run.log`
- [x] T010 (gate 14, MG-1807 run 20261228T230637Z, test-product.log sha256 a774eb993d at b8af58b861: 100% tests passed out of 5439, known-flaky empty; `closeout/box-verdicts-g14.md`, third batch, MET) `ctest --preset agent-ninja-product` is the gate's (CMake changed by T003); left to the integration build and the gate, named in the report
- [X] T011 Re-read the places listed in plan.md "Same pattern elsewhere" at the branch tip and correct the table if a line moved or a place was added (FR-005); none of them is changed
- [x] T012 (`closeout/box-verdicts-g14.md`, third batch, outside reader: MET, test names in tests/test-audit.tsv at e0f9d1cc16, AUDIT-06360 and AUDIT-06361, after both code commits; governance.test_audit_selftest and governance.generated_staleness_labels Passed in gate 14, MG-1807 run 20261228T230637Z) Renew the generated lists in a separate last commit, if any list names test programs or ledger test names

## Dependencies & Execution Order

- T001 → T002 → T003 → T004 → T005 (needs a build tree) → T006 → T007 → T008 → T009 → T010 → T011 → T012.
- T005 is the red run: the coordinator is told when the tree can take it; T006 may be written before T005 runs only if it
  stays out of the tree the red run builds (it is committed after the red run's log exists).

## Parallel Opportunities

- None worth splitting: one test file and one source file, in order.

## Implementation Strategy

- MVP is the whole story: the test (T002-T005), the repair (T006-T008), then the area run.
- The list of the same pattern elsewhere is in plan.md (FR-005); T011 keeps it current.

## Phase 5: Convergence

- [x] T013 (`closeout/box-verdicts-g14.md`, third batch, outside reader at b8af58b861: MET, spec.md SC-001 names the narrowest window, its printed and checked width and the short texts; commit 627c9ad767) Correct SC-001's window wording: the studio window is made as narrow as it can be (asked for 420 px; at the Windows test font its least width is 870 px), its real width is printed and checked, and its bar shows short texts; a reader sees the change per SC-001 (partial)
- [x] T014 (`closeout/box-verdicts-g14.md`, third batch, outside reader at b8af58b861: MET, plan.md 17-19 and quickstart.md 11-12) Name the test's stricter checks in plan.md and quickstart.md: the test bar's bound of 1 layout a second, the studio window's count over every widget with its bound of 10 and the busiest receiver printed per FR-001 / plan: test design (unrequested)
- [x] T015 (`closeout/box-verdicts-g14.md`, third batch, outside reader at b8af58b861: MET, quickstart.md 5-7 builds --target mg_studio_tests and names the object library) Correct quickstart.md step 1 to build the runner `mg_studio_tests` (the `test_status_bar_settles` target is an object library) per plan: quickstart (partial)
