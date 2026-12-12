# Tasks: Commonness-weighted overlap in the screen report (MG-1242)

**Input**: design documents in `specs/1242-mg-1242-commonness-weighted-overlap-in-the-screen-report/`
**Tests**: requested by the spec (planted pass and fail cases per acceptance row).

## Phase 1: Setup

- [X] T001 Add case `weighted` to tests/screen_modes_core.cmake and tests/cli/CMakeLists.txt (core.screen_weighted, cli.screen_weighted)

## Phase 2: Foundational

- [X] T002 Add `std::vector<ScreenSource> background` to `ScreenOptions` in include/midigenesis/analysis/originality_screen.h with its rules: "at most 64 pieces" (`screen.background`), labels "1..128 bytes, unique within the background" (`screen.label`), provenance "`original` | `approved:<note>`" (`screen.provenance`)

## Phase 3: User Story 1 - commonplace run weighs less (P1)

- [X] T003 [US1] In src/analysis/originality_screen.cpp: document frequency of every MG-085 n-gram over the background pieces' screened lines; weight "1 + ln((N + 1) / (df + 1))"; per match `weighted_overlap` (6 decimals) from the candidate line of the match's track and the reference line; `weighting` block (status weighted, rule, pieces, background labels with provenance and identity)
- [X] T004 [US1] Case `weighted` in tests/core_standalone/screen_modes_check.cpp: synthetic reference (scale run + distinctive phrase), synthetic background of scale-run pieces, scale-run quote gives weighted < unweighted (planted failure: weights all 1 would give equality)

## Phase 4: User Story 2 - distinctive quote weighs more (P1)

- [X] T005 [US2] Same case: distinctive-phrase quote gives weighted > unweighted (planted failure: inverted weights would give less)

## Phase 5: User Story 3 - absent without a corpus; CLI (P1)

- [X] T006 [US3] Without background: `weighting.status` "absent", reason "no background corpus declared", no `weighted_overlap` in any match; outcome and match order equal with and without a corpus; bad background provenance and duplicate label refused
- [X] T007 [US3] Manifest `background` in src/cli/studio/studio_screen.cpp (same loader as sources; more than 64 -> studio.usage.references; provenance -> studio.validation.source)
- [X] T008 [US3] Fixtures tests/fixtures/screen_modes/refs_background.json, bg_scale_a.mgl, bg_scale_b.mgl, bg_bad.json and CLI case `weighted` in tests/cli/studio/screen/screen_modes.cmake: identical reruns, status weighted, pieces 2, every match has weighted_overlap; a background entry with provenance `scraped` exits 5

## Phase 6: Polish

- [X] T009 (FR-006: background files are reported by last path component and sha256 only; no network call) Regenerate tests/fixtures/r6_screen/golden_screen.json (adds `weighting` absent block); run core.r6_screen, cli.r6_studio_screen, mcp.r6_screen, core.screen_*, cli.screen_*, governance.qt_free_core

## Dependencies

T001, T002 -> T003 -> T004..T006; T007 -> T008; T009 last.

## Parallel opportunities

T007/T008 (CLI and fixtures) beside T004..T006 (core case) once T002 exists.

## Implementation strategy

MVP = US1+US2 in the engine; then the absent case and CLI.
