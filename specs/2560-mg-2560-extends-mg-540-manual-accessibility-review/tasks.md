---
description: "Task list for MG-2560 Extends MG-540 Manual accessibility review"
---

# Tasks: MG-2560 Extends MG-540 Manual accessibility review

**Input**: specs/2560-mg-2560-extends-mg-540-manual-accessibility-review/ (spec.md, plan.md, research.md, data-model.md, contracts/)
**Tests**: required (ledger tests `backlog.r8_287.ac01`, `backlog.r8_287.ac02`); written first in each story.

**Feature CTest regex**: `^(backlog\.r8_287\.ac0[12]|test_accessibility_review|governance\.accessibility_review(_negative)?|gui\.menu_letters_free)$`

**Planted faults** (each must make its test fail):
- PF-1 (`backlog.r8_287.ac01`, slot `plantedLowContrastFails`): a QLabel `color:#777; background:#888` on the Edit page; the walk must name it. With the palette-only audit (the MG-540 state) the label is missed and the slot fails.
- PF-2 (`backlog.r8_287.ac01`, slot `emptyWalkFails`): the walk is run over a widget tree with no visible text widgets (an empty hidden QWidget); the helper must report an empty walk as a failure.
- PF-3 (`governance.accessibility_review_negative`): self-test case "Surfaces section removed" (the MG-540 document) must be refused.
- PF-4 (same): self-test cases "catalogue dock missing from Surfaces", "unknown id", "duplicate id", "new surface without AX script", "empty reason", "script name with no heading", "AX script with a URL" must each be refused.

**Split**: Phase 3 = **MG-2560a** (Edit-page contrast walk); Phase 4 = **MG-2560b** (Surfaces section and scripts).

## Phase 1: Setup

- [x] T001 Read tests/gui/test_theme_tokens.cpp (systemContrastPairs, line 107), tests/gui/test_accessibility_review.cpp (opts at line 59, compare at line 77), src/gui/theme_palette.cpp:100-115, tools/repo_check/checks/accessibility_review.cpp (kSections line 36, selfTestRun line 409) and the review document docs/lab/engineering/rounds/round3/evaluation/accessibility-review.md; no change

## Phase 2: Foundational

- [x] T002 Register `backlog.r8_287.ac01` as `mg_studio_tests test_edit_contrast_walk` (both slots, ENVIRONMENT offscreen as the neighbouring entries, RESOURCE_LOCK qt-offscreen, TIMEOUT 300) in tests/qt/CMakeLists.txt; the new file is picked up by the tests/gui glob at line 440
- [x] T003 Register `backlog.r8_287.ac02` with `mg_add_repo_check(NAME backlog.r8_287.ac02 CHECK accessibility-review PASS_REGULAR_EXPRESSION "accessibility review: OK")` in tests/repo_check/batches/r6-271.cmake

## Phase 3: User Story 1 - Edit-page text readable in every theme (P1, 2560a) MVP

**Independent test**: `backlog.r8_287.ac01`

- [x] T004 [US1] Write tests/gui/test_edit_contrast_walk.cpp: build the studio shell (Professional level, temporary settings, two-track fixture song written to a QTemporaryDir), switch to Edit (Ctrl+2); slot `editTextContrast` loops themes light, dark, high-contrast (`MainWindow::applyTheme`) and text scales default and largest, collects WalkRows and fails on any failing row or an empty theme; slot `plantedLowContrastFails` adds PF-1 and expects exactly that object in the failures; slot `emptyWalkFails` (PF-2)
- [x] T005 [US1] Implement the walk helper in the same file: widgets per research.md R2 (QLabel, QAbstractButton, QTabBar tabs, QHeaderView sections, QLineEdit, QComboBox, item views one sample), `isVisibleTo(window)` only, disabled exempt; colours per research.md R1 (`ensurePolished`, foregroundRole vs background of the nearest filling ancestor, `roll::blendOver` then `roll::contrastRatio`); large = "at least 18 pt, or at least 14 pt and bold" with target 3.0, else 4.5; failure line `theme scale object fg bg ratio target`
- [x] T006 [US1] Fix each real failing pair the walk finds, preferring the widget's own style sheet in src/gui; change a token in resources/design/tokens.json only when the token itself fails, and then state the token change and any changed fixture hash explicitly in the commit and quickstart.md and rerun `test_theme_tokens` (`backlog.cap_0192.ac03_roll_uses_system_contrast_palette`)

## Phase 4: User Story 2 - Review covers surfaces added since MG-540 (P1, 2560b)

**Independent test**: `backlog.r8_287.ac02`, `governance.accessibility_review_negative`, `test_accessibility_review`

- [x] T007 [US2] Add the PF-3 and PF-4 self-test cases to selfTestRun in tools/repo_check/checks/accessibility_review.cpp (each built from the base document plus one change, as the existing cases at line 367)
- [x] T008 [US2] Add "## Surfaces" to kSections and the Surfaces rule in tools/repo_check/checks/accessibility_review.cpp per contracts/surfaces-section.md: read resources/ux/ia-catalogue.json items of kind page, dock, panel, dialog; each "id: must exist in resources/ux/ia-catalogue.json; listed once"; scripts must be `### NRn|HCn|AXn` headings; surfaces not covered by NR1..NR5 or HC1..HC3 need one NR, one HC and one AX script, or a non-empty reason; AX script bodies contain no `http`
- [x] T009 [US2] Write the Surfaces section and the new scripts (NR6.., HC4.., AX1..; preconditions, numbered steps with keys, expected results, evidence class owner-walkthrough, status pending; one script may cover several surfaces) in docs/lab/engineering/rounds/round3/evaluation/accessibility-review.md; AX scripts name the owner's own Axe.Windows install and no link
- [x] T010 [US2] Add Expected announcements rows for the controls the new NR scripts reach in the same document; `test_accessibility_review` (tableIsComplete, announcementsMatchStudio2) covers them unchanged
- [x] T011 [US2] Add a Remaining limitations row: no automated screen-reader or Axe.Windows run; Windows contrast theme owner-only

## Phase 5: Polish

- [x] T012 Run `governance.accessibility_claims` and the forbidden-claims rule over the edited document (no "WCAG compliant", "fully accessible", "Narrator verified")
- [x] T013 Add rows for new tests dropped by the gate core filter to tests/governance/gate_core_step/core-step-dropped-tests.tsv (sorted), if the filter drops them
- [x] T014 Run the feature CTest regex through the test token; record the results in quickstart.md (the results are not copied into quickstart.md: all passed in C:/GIT/MidiGenesis-tmp/handover/wf-final.log, sha256 0f2a88a667551733, 2027-01-02 00:21 EST)

## Dependencies

- T002 before T004; T003 before T008. US1 (2560a) and US2 (2560b) are independent (different files).

## Parallel examples

- T004/T005 (tests/gui) with T007/T008 (tools/repo_check) and T009 (docs).

## Implementation strategy

MVP = Phases 1-3 (2560a). Then Phase 4 (2560b) and the polish.

## Phase 6: Convergence

- [x] T015 Write and register the Edit-screen contrast walk `tests/gui/test_edit_contrast_walk.cpp` as `backlog.r8_287.ac01` (labels tier_gate; light, dark and high-contrast themes at default and largest text scale; drawn colours after polish; 4.5:1 / 3:1 targets; disabled exempt and listed; empty walk fails; planted grey-on-grey label PF-1 named) — none of it exists at fc642405e1, per FR-001, FR-002, FR-003, SC-001, SC-005 (missing)
- [x] T016 Add the "## Surfaces" section, the per-surface Narrator, high-contrast and Axe.Windows scripts (NR6.., HC4.., AX1..; no URL) and their Expected announcements rows to docs/lab/engineering/rounds/round3/evaluation/accessibility-review.md, per FR-004, FR-005, FR-007, FR-008, SC-002, SC-003, SC-004 (missing)
- [x] T017 Add the Surfaces rule and the PF-3/PF-4 self-test cases to tools/repo_check/checks/accessibility_review.cpp (kSections and kScripts still list only the MG-540 sections and NR1..NR5, HC1..HC3 at lines 35-39) and register `backlog.r8_287.ac02` in tests/repo_check/batches/r6-271.cmake, per FR-006, SC-005 (missing)
- [x] T018 Fix each real failing pair the new walk finds (src/gui style sheets first; any token change stated with its fixture hash), per FR-002, SC-001 (missing)
