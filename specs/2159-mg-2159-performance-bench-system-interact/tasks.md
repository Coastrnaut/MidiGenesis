# Tasks: Declared style picks the analysis profile (MG-2159)

**Input**: specs/2159-mg-2159-performance-bench-system-interact/ (plan.md, spec.md, research.md, data-model.md, contracts/profile-choice.md)

**Tests**: requested by the ledger AC (backlog.cap_0527.ac01_choose_analysis_profile_declared_sty).

## Phase 1: Setup

- [X] T001 Confirm the callers of the shared rule (src/cli/main.cpp cmdAnalyze, src/cli/studio/studio_album_export.cpp, src/cli/studio/studio_song.cpp) need no change beyond the rule

## Phase 2: Foundational

(none: the rule is self-contained)

## Phase 3: User Story 1 - A song's declared style chooses its analysis profile (P1)

**Goal**: explicit, project, declared style (`mgl.style`), declared genre (`mgl.genre`), default; source `declared_style`.

**Independent Test**: `ctest -R "^backlog\.cap_0527\.ac01_"` prints `declared_profile_check: OK`.

- [X] T002 [P] [US1] Write the planted check tests/analysis/declared_profile_check.cpp: style names a catalogue profile without preset (source `declared_style`, note names `mgl.style`); explicit wins; preset with a profile wins over a different style (`project`); genre only (`declared_style`, note names `mgl.genre`); style unmatched + genre matched (genre chosen, note names the unmatched style); both unmatched (`default`, note names the value); empty/whitespace style ignored; case-different style unmatched; `range-...` and `industrial-v2` declarations "never selected from a declaration"; no declarations unchanged
- [X] T003 [US1] Extend analysis::chooseCompositeProfile in src/analysis/analysis.cpp per contracts/profile-choice.md (catalogue profiles only: genreWeightProfiles, presetWeightProfiles, extraWeightProfiles; exact match after trimming surrounding spaces)
- [X] T004 [US1] Update the CompositeChoice comment in include/midigenesis/analysis/analysis.h (sources explicit | project | declared_style | default)
- [X] T005 [US1] Register the program and test `backlog.cap_0527.ac01_choose_analysis_profile_declared_sty` in tests/analysis/CMakeLists.txt (PASS_REGULAR_EXPRESSION `declared_profile_check: OK`, TIMEOUT 300)

## Phase 4: Polish

- [X] T006 Add the dropped-list row for the new test in tests/governance/gate_core_step/core-step-dropped-tests.tsv (sorted)
- [X] T007 Build mg_core_tests and run the AC test plus `^cli\.r6_studio_analyze_composite` (the shared rule's existing CLI test) through the token wrappers

## Dependencies

T002 and T003/T004 in parallel; T005 after T002; T006 after T005; T007 last.

## Implementation Strategy

Single story = MVP. Commit after T005 and after T007.
