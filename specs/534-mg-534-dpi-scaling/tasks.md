# Tasks: MG-534 DPI scaling

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/clip-scan.md, quickstart.md
**Tests**: requested (test-first). Red phase: the first run's findings are logged before any fix.

## Phase 1: Setup

- [X] T001 Record the source revision in .autonomy/evidence/MG-534/README.md

## Phase 2: Foundational

- [X] T002 Implement ClipFinding and clipFindings (visible buttons, combo boxes, line edits, spin boxes, tab bars, non-wrapping non-elided labels, menu bar; scroll-area contents skipped) in src/gui/clip_scan.h and src/gui/clip_scan.cpp
- [X] T003 Write tests/gui/test_dpi_scaling.cpp (scaleIsApplied, noClippedControls at font x1 and x1.5 with every tabbed panel raised, legacyRollHitTest, keyStripHitTest, timelineHitTest with rendered pixel probes, plantedClipIsReported) and register test_dpi_scaling_100/125/150/200 with QT_SCALE_FACTOR in tests/CMakeLists.txt (RUN_SERIAL)
- [X] T004 Run the four registrations; save .autonomy/evidence/MG-534/red-phase.log with the findings

## Phase 3: User Story 1 - Everything fits (P1)

- [X] T005 [US1] Fix each clipping finding in its owning editable src/gui file (fixed pixel sizes to font-relative sizes, layouts that do not honour minimum sizes); record exclusions for concurrent piano-roll files, if any

## Phase 4: User Story 2 - Hit tests (P1)

- [X] T006 [US2] Fix any hit-test or rendering offset found at fractional scales in the editable editors (src/gui/editors.cpp, src/gui/key_audition.cpp, src/gui/timeline_view.cpp)

## Phase 5: Polish

- [X] T007 [P] docs/round3/ux/dpi-scaling.md (method, scales, findings and fixes, owner-pending real monitors); docs/round3/research/mg-534-dpi-scaling.md; sources S693, S694; S428 and S424 informs MG-534
- [X] T008 Release build; ctest test_dpi_scaling_* plus the studio, focus, naming, contrast and timeline suites; UX inventory regenerate if needed; logs in .autonomy/evidence/MG-534/

## Optional real validation (owner)

- Real monitors at 125/150/200% and Windows "Make text bigger"; moving the window between monitors of different scale. Not automated, not claimed.

## Dependencies

T002-T004 before T005/T006; T008 last.

## Phase 6: Convergence

- [X] T009 Add rendered pixel probes for the piano key strip rows and the arrangement timeline section markers at every scale in tests/gui/test_dpi_scaling.cpp per FR-004 (partial)
- [X] T010 Record in .autonomy/evidence/MG-534/README.md that the clip scan judges scroll-area contents (only item-view viewports are skipped), stricter than plan step 1, because the docks now sit in scroll areas per plan: clip scan (contradicts)
