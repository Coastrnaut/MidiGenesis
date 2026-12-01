# Tasks: MG-533 Contrast validation

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/theme-palette.md, quickstart.md
**Tests**: requested (test-first). Red phase: audit of the pre-change palettes recorded before applyTheme changes.

## Phase 1: Setup

- [X] T001 Record the source revision and the baseline in .autonomy/evidence/MG-533/README.md

## Phase 2: Foundational

- [X] T002 Implement contrastAudit and contrastAuditMarkdown (ContrastRow: theme, foreground, background, kind text|nontext|exempt, ratio unrounded, target 4.5|3.0|0, pass) in src/gui/theme_palette.h and src/gui/theme_palette.cpp
- [X] T003 Write tests/gui/test_contrast_audit.cpp (per theme: studio window, applyTheme, audit w.palette(): 0 non-exempt failures; document table equals contrastAuditMarkdown; exceptions section present; no conformance claim; planted failing palette reported) and register it RUN_SERIAL in tests/CMakeLists.txt
- [X] T004 Run the audit on the pre-change applyTheme palettes; save .autonomy/evidence/MG-533/red-phase.log with the failing pairs

## Phase 3: User Story 1 and 2 - Readable text, visible focus (P1)

- [X] T005 [US1] Implement tokenPalette (token file, qt mapping, Highlight = focus, HighlightedText = textOnAccent, borders = border, disabled text = textDisabled) in src/gui/theme_palette.cpp
- [X] T006 [US1] MainWindow::applyTheme in src/gui/mainwindow.cpp uses tokenPalette

## Phase 4: User Story 3 - Audit document (P2)

- [X] T007 [US3] docs/round3/ux/contrast-audit.md with the generated table between markers, exceptions with reasons, method and the design-target statement

## Phase 5: Polish

- [X] T008 [P] Source S692 (Understanding 1.4.3); S389 and S395 informs MG-533; docs/round3/research/mg-533-contrast-validation.md; research checks
- [X] T009 Release build; targeted ctest (contrast_audit, test_studio, focus_traversal, accessible_naming, keyboard_action_map, ux.*, design.*, docs.*, governance.*); UX inventory regenerate if needed; logs in .autonomy/evidence/MG-533/

## Optional real validation (owner)

- Accessibility Insights Color Contrast Analyzer on the running studio in each theme; not automated, not claimed.

## Dependencies

T002-T004 before T005; T005 before T006; T007 after T006; T009 last.
