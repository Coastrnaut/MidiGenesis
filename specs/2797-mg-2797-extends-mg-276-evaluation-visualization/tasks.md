# Tasks: Evaluation dock plots follow the studio theme (MG-2797)

**Input**: specs/2797-mg-2797-extends-mg-276-evaluation-visualization/ (spec.md, plan.md, research.md, data-model.md, contracts/plot-colours.md)
**Tests**: requested by the ledger (backlog.r8_524.ac01).

## Phase 1: Setup

- [X] T001 Write RESUME.md in specs/2797-mg-2797-extends-mg-276-evaluation-visualization/ (state, next step; deleted in the last commit)

## Phase 2: Foundational

- [X] T002 Add `struct PlotColours {bool dark; QColor background, frame, tension, energy, ink;}` and `static PlotColours coloursFor(const QPalette&)` plus `QColor heat(const PlotColours&, double v)` to EvaluationPlot in src/gui/evaluation.h ("dark when base lightness < 128"; light: background = base, frame #A0A0A0, tension `tensionColor()`, energy `energyColor()`, heat = `SimilarityHeatmapModel::heatColor(v)`; dark: background = base, frame = palette mid, ink #96C8FF, tension #FF7878, energy #6EDC8C, heat = base + (ink - base) * clamp(v, 0, 1) per channel, rounded)

## Phase 3: User Story 1 - The plot matches a dark studio (P1)

**Independent test**: render with tokenPalette("dark") and tokenPalette("high-contrast"): background equals base, no white, contrast >= 3:1.

- [X] T003 [US1] Write tests/gui/test_evaluation_dark_theme.cpp (offscreen): fixture song as in tests/gui/test_evaluation.cpp; for dark and high-contrast: corner and gap pixels equal base, heat(0) equals base and cell lightness rises with similarity, tension/energy pixels found on the curves with WCAG contrast >= 3:1 and distinct, empty song renders base everywhere
- [X] T004 [US1] Make EvaluationPlot::paintOn in src/gui/evaluation.cpp use `coloursFor(palette())` for background, heatmap cells, frame and curves
- [X] T005 [US1] Register `backlog.r8_524.ac01` (COMMAND mg_studio_tests test_evaluation_dark_theme, RESOURCE_LOCK qt-offscreen, TIMEOUT 300, offscreen ENVIRONMENT) in tests/qt/CMakeLists.txt

## Phase 4: User Story 2 - The light theme is unchanged (P1)

**Independent test**: render with tokenPalette("light") and a default QPalette; every pixel equals an image drawn with today's fixed colours.

- [X] T006 [US2] Add a light-theme case to tests/gui/test_evaluation_dark_theme.cpp comparing the render pixel for pixel with an image painted by today's constants (white background, heatColor, #A0A0A0 frame, tensionColor, energyColor)
- [X] T007 [US2] Run the unchanged MG-276 test `test_evaluation`

## Phase 5: Polish

- [X] T008 Reconfigure through msvc_env, build test_evaluation_dark_theme and test_evaluation, run backlog.r8_524.ac01, test_evaluation, governance.interface_index, governance.r6_test_honesty; plant a white background (ac01 fails, test_evaluation passes) and restore
- [ ] T009 Mark tasks [X], delete RESUME.md, commit

## Dependencies

T001 -> T002 -> T003/T004 -> T005 -> T006 -> T007 -> T008 -> T009. US2 depends on T002/T004 (same paint function).

## Parallel examples

T003 (test file) and T004 (paint function) touch different files and can be written together after T002.

## Implementation strategy

MVP is US1 plus the US2 guard in the same test file; both ship together because they share the paint function.
