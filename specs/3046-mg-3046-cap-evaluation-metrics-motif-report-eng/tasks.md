# Tasks: Motif report returns and distractors (MG-3046)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/returns-and-distractors.md

## Phase 1: Setup

- [X] T001 Register `core.theme_search.returns_and_distractors` (program theme_search_distractors_check) beside core.theme_search.transforms_and_roles in tests/generators/CMakeLists.txt

## Phase 2: Foundational

- [X] T002 Build the planted song (theme in the lead, transposed +7 return in the lead, inverted return in the strings, rhythm-altered return in the bass, six distractors of research R2 on keys and guitar tracks in their own bars) in tests/core_standalone/theme_search_distractors_check.cpp

## Phase 3: User Story 1 - Returns among look-alikes (P1)

- [X] T003 [US1] Add `analysis::themeReturns` (whole-theme hits, source excluded) in include/midigenesis/analysis/theme_search.h and src/analysis/theme_search.cpp, and write the oracle over it ("exactly one matching hit required" per expected return; "no hit may start in [start, end)" per distractor) and run it on the report of the planted song in tests/core_standalone/theme_search_distractors_check.cpp
- [X] T004 [US1] Require a byte-identical report JSON on a second run in tests/core_standalone/theme_search_distractors_check.cpp

## Phase 4: User Story 2 - Planted failures rejected (P1)

- [X] T005 [US2] Add the three planted runs (inverted return removed; retrograde replaced by a transposed copy; rhythm-altered return reordered) and require the expected problem from each in tests/core_standalone/theme_search_distractors_check.cpp

## Phase 5: Polish

- [X] T006 Build mg_core_tests, run `ctest -R "^core\.theme_search\."`, record the hits in research.md; confirm no product file or golden changed

## Dependencies

T001-T002 first; US1 then US2 (US2 reuses the oracle).

## Implementation notes

- `analysis::themeReturns` added (whole-theme hits, source excluded); detector, hits and report JSON unchanged
  (core.theme_search.transforms_and_roles still passes).
- First run: 19 hits = source + 3 returns + 15 two-note fragments; 0 returns in any distractor; 3/3 planted runs rejected.
- ctest `^core\.theme_search\.`: 2/2 passed. Follow-up for the lead: MG-680's two-note minimum fragment marks every
  distractor as a fragment (new id if changed).
