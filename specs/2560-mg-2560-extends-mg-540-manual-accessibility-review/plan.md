# Implementation Plan: MG-2560 Extends MG-540 Manual accessibility review

**Branch**: `feat/spec-ahead-6` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Two additions to the MG-540 review. (1) A Qt test walks the visible text widgets of the studio's Edit page in the three studio themes and checks the drawn colour pairs against 4.5:1 or 3:1 (ac01). (2) The review document gains a Surfaces section with Narrator (NR), high-contrast (HC) and Axe.Windows (AX) scripts for the surfaces added since MG-540. The existing `accessibility-review` repo check gains a rule that compares that section with the IA catalogue, and the existing announcement test covers the new rows (ac02).

## Technical Context

**Language/Version**: C++20, Qt 6 Widgets (studio tests); C++ repo check (Qt-free)
**Primary Dependencies**: `mg::roll::contrastRatio` (include/midigenesis/pianoroll/palette.h:32) and `blendOver` (drawlist.h:97); `MainWindow::applyTheme(name)` (src/gui/mainwindow.h:190); `tokenPalette` and `contrastAudit` (src/gui/theme_palette.h); `mg_repo_check accessibility-review` (tools/repo_check/checks/accessibility_review.cpp: kSections at line 36, selfTestRun at line 409); resources/ux/ia-catalogue.json (257 items, of which 6 are pages, 26 docks, 4 panels and 76 dialogs)
**Storage**: none. The review document docs/lab/engineering/rounds/round3/evaluation/accessibility-review.md is edited in place, so no new tracked doc is added and the 40-file cap holds
**Testing**: mg_studio_tests (offscreen, `RESOURCE_LOCK qt-offscreen`); the mg_repo_check self-test
**Target Platform**: Windows x64 primary; the tests run offscreen on any platform
**Performance Goals**: the walk finishes within the test TIMEOUT of 300 s
**Constraints**: nothing downloads or runs Axe.Windows or Narrator (FR-008); no compliance wording (existing forbidden-claims rule); songs and settings are unaffected; no provider calls; no metric registry rows
**Scale/Scope**: about 112 top-level surfaces; the Edit page in 3 themes at 2 text scales

## Constitution Check

- Qt-free core: mg_core is untouched. The repo check is Qt-free C++, and the walk lives in tests/gui. PASS
- Offline by default, no downloads: Axe.Windows is the owner's own tool and is referenced by name only. PASS
- No fabricated human evidence: every script stays pending, using the existing record rule. PASS
- Accessibility (Round 3 rules): this feature only adds checks. PASS
- Docs cap of 40: an existing document is edited. PASS
Re-check after design: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/2560-mg-2560-extends-mg-540-manual-accessibility-review/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/edit-contrast-walk.md
├── contracts/surfaces-section.md
└── tasks.md
```

### Source Code (repository root)

```text
tests/gui/test_edit_contrast_walk.cpp             # new: ac01 walk (slots editTextContrast, plantedLowContrastFails)
tests/gui/test_accessibility_review.cpp           # extended: announcement rows for new surfaces (existing slots)
tests/qt/CMakeLists.txt                           # registers the new test file and backlog.r8_287.ac01
tools/repo_check/checks/accessibility_review.cpp  # extended: "## Surfaces" section rule and self-test cases
tests/repo_check/batches/r6-271.cmake             # adds backlog.r8_287.ac02 as a repo-check run
docs/lab/engineering/rounds/round3/evaluation/accessibility-review.md  # Surfaces section; scripts NR6.., HC4.., AX1..
```

**Structure Decision**: the ac01 walk gets its own test file, so its runtime does not slow down `test_accessibility_review`. ac02 is the repo check (Qt-free and fast) plus the existing announcement comparison. The GUI test code belongs to the studio window slot.

## Complexity Tracking

None. The estimate is about 3.5 h; the split proposal is in the spec Notes (2560a for the walk, 2560b for the surfaces).
