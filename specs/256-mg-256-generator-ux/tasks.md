# Tasks: MG-256 Generator UX

**Input**: Design documents from `specs/256-mg-256-generator-ux/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/generator-ux.md, quickstart.md
**Tests**: requested (test-first, constitution V).

## Phase 1: Setup

- [X] T001 Register `strategy_browser_check` (CTest `core.strategy_browser`, PASS `strategy_browser_check: OK`, every preset) and CLI tests `cli.strategies_search`, `cli.strategies_pins`, `cli.preview_export`, `cli.preview_pins`, `cli.preview_reject` in tests/CMakeLists.txt; add pins fixtures tests/fixtures/pipeline/pins.json and tests/fixtures/pipeline/pins_bad.json (FR-007, FR-009)

## Phase 2: Foundational (test-first)

- [X] T002 Write tests/core_standalone/strategy_browser_check.cpp (query semantics with an independent brute-force filter, preview = MG-254 one-stage pipeline result, document untouched, export composition, pins round trip and negatives, a disabled strategy on a custom registry is listed only with include-disabled and cannot be previewed) and tests/gui/test_generator_browser.cpp (panel, filters, keyboard flow, accessibility walk, preview/keep/compare/apply/undo/lock refusal/export/pins persistence, filter latency); record the failing builds in .autonomy/evidence/MG-256/red-phase-build.log
- [X] T003 Declare the Qt-free API in include/midigenesis/generators/strategy_browser.h ("words split on whitespace; each must occur case-insensitively in id, name, category, description or provenance"; startBar 0..1023; bars 1..64; pins closed keys, registered ids, non-negative integer seeds)

## Phase 3: User Story 1 - Find a strategy (P1) MVP

- [X] T004 [US1] Implement `findStrategies`, `strategyCategories`, `parseSeedPolicy` in src/generators/strategy_browser.cpp (FR-001)
- [X] T005 [US1] Implement `StrategyTableModel` and the panel's search/filter/table/details widgets in src/gui/generator_browser.h and src/gui/generator_browser.cpp (FR-002)
- [X] T006 [US1] Add CLI `midigenesis strategies` with `--search`, `--category`, `--role`, `--seed-policy`, `--include-disabled`, `--pins` in src/cli/main.cpp (FR-009)

## Phase 4: User Story 2 - Preview and compare (P1)

- [X] T007 [US2] Implement `previewPipeline`, `previewStrategy`, `previewComposition` in src/generators/strategy_browser.cpp (FR-004)
- [X] T008 [US2] Implement bounded parameter controls with reset, seed, role/target/region controls, Preview, Keep A/B and the comparison table (MG-276 `CandidateDiffModel`) in src/gui/generator_browser.cpp (FR-003, FR-004, FR-005)

## Phase 5: User Story 3 - Apply (P1)

- [X] T009 [US3] Implement Apply through `StudioDocument::apply` + `applyPipeline` (one undo step; lock refusal shown in the status line) in src/gui/generator_browser.cpp (FR-006)

## Phase 6: User Story 4 - Pins and export (P2)

- [X] T010 [US4] Implement `parsePins`/`pinsJson` in src/generators/strategy_browser.cpp and pin persistence (settings key `generators/pins`) plus Export (single-track MIDI) in src/gui/generator_browser.cpp (FR-007, FR-008)
- [X] T011 [US4] Add CLI `midigenesis preview ID` with `--param`, `--seed`, `--pins`, `--role`, `--start-bar`, `--bars`, `--out` in src/cli/main.cpp (FR-008, FR-009)

## Phase 7: User Story 5 - Accessible and keyboard-operable (P1)

- [X] T012 [US5] Set accessible names on every interactive control (including table corner buttons and headers), Alt+key action shortcuts, Ctrl+F, Enter-to-preview, tab order in src/gui/generator_browser.cpp; dock "Generators" (`dockGenerators`) and accessor in src/gui/mainwindow.h and src/gui/mainwindow.cpp (FR-010)

## Phase 8: Polish & Cross-Cutting

- [X] T013 [P] Write docs/guides/generator-browser.md (panel, keyboard map, CLI, pins format, preview/apply semantics, no quality claims)
- [X] T014 Build Debug/Release (/W4 /WX), run targeted tests, catalog/baseline/studio regressions and the core-only preset; save .autonomy/evidence/MG-256/feature-check.log with the measured filter latency (FR-011, SC-005)

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006 -> T007 -> T008 -> T009 -> T010 -> T011 -> T012 -> T013 -> T014.

## Parallel Opportunities

T013 can be written alongside T012. Core, CLI and GUI touch different files but share the API, so they follow the API order.

## Implementation Strategy

MVP = US1 (find and inspect). Then preview/compare (US2), apply (US3), pins/export (US4), accessibility hardening (US5).

## Phase 9: Convergence

- [X] T015 Add two more studio-vs-headless query comparisons (category + text, role + seed policy) in tests/gui/test_generator_browser.cpp per SC-001 (partial)
- [X] T016 Add CLI tests for `--category` with `--seed-policy` and for an invalid seed policy in tests/CMakeLists.txt per FR-009 (partial)
- [X] T017 Test that malformed pins in the settings file are ignored with a status message and that preview without a selection is refused with Apply disabled, in tests/gui/test_generator_browser.cpp per spec Edge Cases (partial)
