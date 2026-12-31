# Tasks: Theme fragment search needs a longer minimum fragment (MG-3845)

**Input**: Design documents from `specs/3845-mg-3845-theme-fragment-minimum-length/`
**Tests**: requested (AC-1, SC-001..004).

## Phase 1: Setup

- [X] T001 Register `core.mg3845_theme_fragment_minimum` (mg_core_tests, program theme_fragment_minimum_check, PASS_REGULAR_EXPRESSION "mg3845_theme_fragment_minimum_check: OK") next to the MG-3046 check in tests/generators/CMakeLists.txt

## Phase 2: Foundational

- [X] T002 Add `kThemeSearchReportSchemaV2`, `themeFragmentMinimumV2(themeNotes, callerMinimum)` (= min(n - 1, max(3, ceil(3n/4), m)), at least 2), `ThemeSearchReport::version` (1 default) and `minFragmentNotes`, and the overload `searchTheme(song, theme, options, reportVersion)` in include/midigenesis/analysis/theme_search.h

## Phase 3: User Story 1 - Fragments that mean something (P1)

- [X] T003 [US1] Implement version 2 (`development.bad_version` for any version other than 1 or 2; direct and inverted searches with the larger minimum) and the v2 JSON (schema v2, report_version, min_fragment_notes, changes) without touching the v1 path, in src/analysis/theme_search.cpp
- [X] T004 [US1] Write the check's song (copy of the MG-3046 song) with a planted direct 4-note fragment and a planted inverted 4-note fragment, and the oracle: v2 has 0 hits in the 6 distractor spans, both planted fragments found, the 3 returns found, in tests/core_standalone/theme_fragment_minimum_check.cpp

## Phase 4: User Story 2 - Old reports stay as they are (P1)

- [X] T005 [US2] The check makes the v1 report of the unplanted MG-3046 song: 15 fragment hits, schema v1, no v2 keys, JSON hash equal to the constant written into the check, in tests/core_standalone/theme_fragment_minimum_check.cpp
- [X] T006 [US2] The check reads the v2 report's schema, min_fragment_notes (4 for the five-note theme) and the `changes` entry naming MG-3845 and the v1 minimum 2; an unknown version is refused, in tests/core_standalone/theme_fragment_minimum_check.cpp

## Phase 5: User Story 3 - A planted bad run is caught (P2)

- [X] T007 [US3] The oracle rejects a v2 report with a planted fragment hit inside a distractor span and one with a planted fragment removed, naming each, in tests/core_standalone/theme_fragment_minimum_check.cpp

## Phase 6: Polish

- [X] T008 Regenerate the interface index for the new schema literal (tests/resources/generated/reference/interfaces/interface-index.json), then run `^core\.(mg3845_theme_fragment_minimum|theme_search\..*)$` and `^governance\.(interface_index|r6_test_honesty)$`

## Dependencies

T002 before T003; T003 before T004..T007 (one file, sequential); T008 last.

## Implementation strategy

MVP: T002, T003, T004. Then the v1 proof, the naming and the planted runs.

## Phase 7: research's sentences of 2026-12-25 (built 2026-12-31 on feat/night-group-4)

- [ ] T009 [US1] Rows {3,2,3} and {2,2,2} and the unrelated line D F A G B A C B against the theme C E G (version 1 has fragment hits, version
  2 none) in tests/core_standalone/theme_fragment_minimum_check.cpp. Wrong program it catches: the cap n - 1 for three notes. After the first
  run also {5,5,4} and {8,20,7}: a caller's minimum as long as the theme or longer (a program without the cap for it). Not built.
- [ ] T010 [US2] The change text names the caller's minimum (7 on an eight-note theme) and says that a three-note theme has no fragments. Wrong
  program it catches: a fixed "version 1: 2".
- [ ] T011 `themeFragmentMinimumV2`, `ThemeSearchReport::callerMinFragmentNotes` and the change text in src/analysis/theme_search.cpp.
- [ ] T012 Run the feature regex in a build. Generated lists to renew: none (no schema name, command or tool changes). Way in: MG-3970.

T009 to T011 are in the code; no gate has run them yet, and they stay open until an outside reader has read them.

First run 2026-12-31 (logs C:/GIT/MidiGenesis-tmp/group-logs/g4p1/): test-1.log green.
