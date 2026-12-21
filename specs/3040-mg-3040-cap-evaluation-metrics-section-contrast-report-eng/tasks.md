# Tasks: Section contrast contributions listed apart (MG-3040)

## Phase 1: Setup

- [x] T001 Write RESUME.md in specs/3040-mg-3040-cap-evaluation-metrics-section-contrast-report-eng/

## Phase 2: User Story 1 (P1)

Independent test: core.section_contrast_parts

- [x] T002 [US1] Declare the report, its JSON and checkSectionContrastParts in include/midigenesis/analysis/section_contrast_parts.h (schema "mg.section_contrast_parts/1"; every contribution in [0, 1] or null with a reason)
- [x] T003 [US1] Implement in src/analysis/section_contrast_parts.cpp with songContrastSegments; onset on a 16-step bar grid, voicing, dynamics, density, material; skipped segments with reason "no onset"
- [x] T004 [US1] Write tests/core_standalone/section_contrast_parts_check.cpp and tests/section_contrast_parts.cmake (core.section_contrast_parts), include from tests/CMakeLists.txt; planted songs per contribution, a silent section, a drum-only side, the 8-bar fallback, song.section_contrast unchanged; planted reports rejected (merged field, unflagged skipped segment)

## Phase 3: Polish

- [x] T005 Build mg_core_tests through the token; run the quickstart regex; record results
- [x] T006 Delete RESUME.md

## Dependencies

T002 -> T003 -> T004 -> T005.
