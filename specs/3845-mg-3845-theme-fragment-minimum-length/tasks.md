# Tasks: Theme fragment search needs a longer minimum fragment (MG-3845)

**Input**: Design documents from `specs/3845-mg-3845-theme-fragment-minimum-length/`
**Tests**: requested (AC-1, SC-001..004).

## Phase 1: Setup

- [ ] T001 Register `core.mg3845_theme_fragment_minimum` (mg_core_tests, program theme_fragment_minimum_check, PASS_REGULAR_EXPRESSION "mg3845_theme_fragment_minimum_check: OK") next to the MG-3046 check in tests/generators/CMakeLists.txt

## Phase 2: Foundational

- [ ] T002 Add `kThemeSearchReportSchemaV2`, `themeFragmentMinimumV2(themeNotes, callerMinimum)` (= min(n - 1, max(3, ceil(3n/4), m)), at least 2), `ThemeSearchReport::version` (1 default) and `minFragmentNotes`, and the overload `searchTheme(song, theme, options, reportVersion)` in include/midigenesis/analysis/theme_search.h

## Phase 3: User Story 1 - Fragments that mean something (P1)

- [ ] T003 [US1] Implement version 2 (`development.bad_version` for any version other than 1 or 2; direct and inverted searches with the larger minimum) and the v2 JSON (schema v2, report_version, min_fragment_notes, changes) without touching the v1 path, in src/analysis/theme_search.cpp
- [ ] T004 [US1] Write the check's song (copy of the MG-3046 song) with a planted direct 4-note fragment and a planted inverted 4-note fragment, and the oracle: v2 has 0 hits in the 6 distractor spans, both planted fragments found, the 3 returns found, in tests/core_standalone/theme_fragment_minimum_check.cpp

## Phase 4: User Story 2 - Old reports stay as they are (P1)

- [ ] T005 [US2] The check makes the v1 report of the unplanted MG-3046 song: 15 fragment hits, schema v1, no v2 keys, JSON hash equal to the constant written into the check, in tests/core_standalone/theme_fragment_minimum_check.cpp
- [ ] T006 [US2] The check reads the v2 report's schema, min_fragment_notes (4 for the five-note theme) and the `changes` entry naming MG-3845 and the v1 minimum 2; an unknown version is refused, in tests/core_standalone/theme_fragment_minimum_check.cpp

## Phase 5: User Story 3 - A planted bad run is caught (P2)

- [ ] T007 [US3] The oracle rejects a v2 report with a planted fragment hit inside a distractor span and one with a planted fragment removed, naming each, in tests/core_standalone/theme_fragment_minimum_check.cpp

## Phase 6: Polish

- [ ] T008 Regenerate the interface index for the new schema literal (tests/resources/generated/reference/interfaces/interface-index.json), then run `^core\.(mg3845_theme_fragment_minimum|theme_search\..*)$` and `^governance\.(interface_index|r6_test_honesty)$`

## Dependencies

T002 before T003; T003 before T004..T007 (one file, sequential); T008 last.

## Implementation strategy

MVP: T002, T003, T004. Then the v1 proof, the naming and the planted runs.
