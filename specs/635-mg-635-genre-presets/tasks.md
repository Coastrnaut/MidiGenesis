# Tasks: MG-635 Genre presets

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/genre-presets.md, quickstart.md
**Tests**: required (test-first, constitution V). Requirement mapping in brackets.

## Phase 1: Setup

- [X] T001 Configure the slot (`cmake --preset windows-msvc`, `cmake --preset windows-msvc-core`) and build Release once in C:\GIT\MidiGenesis\.claude\worktrees\slot-5\build
- [X] T002 Register the new sources S1250..S1258 (verified fetches, locators) in docs/research/sources.json and docs/research/source-register.md (Round 5 MG-635 subsection and feature-map row) [FR-011]

## Phase 2: Foundational (tests first)

- [X] T003 Write the Qt-free check tests/core_standalone/genre_presets_check.cpp covering: five ids appended in order after 52 [FR-001]; required fields and catalogued engines/instruments [FR-002]; sources name ids present in docs/research/sources.json [FR-003]; bands "0 <= low < high <= 1" over catalogued metrics and seeds 1..8 inside every band, no unknown values [FR-004]; weight profiles exist, sum to 1, catalogued metrics [FR-005]; fixtures lint 0 errors, compile, hard-gate pass with declared registers, tempo in band, metre and key equal, engines subset [FR-006]; compose seeds 1, 2 gate-pass, deterministic, seed-sensitive [FR-007]; forbidden rights words absent from profile text and fixtures [FR-008]
- [X] T004 Register `core.genre_presets` (every preset incl. core-only, PASS_REGULAR_EXPRESSION "genre_presets_check: OK") in tests/CMakeLists.txt
- [X] T005 Build and run the check before implementation; save the failing output as .autonomy/evidence/MG-635/red-phase.log
- [X] T006 Add `struct GenreBand { metricId; low; high; basis; }` and the appended field `std::vector<GenreBand> bands` to include/midigenesis/generators/genre_profiles.h

## Phase 3: User Story 1 - Compose in the five genres (P1)

**Independent test**: core.genre_presets compose section; test_genre_profiles (distinctness, generation, rights).

- [X] T007 [US1] Append profiles pop, rock, lofi_hiphop, rnb, trap at the end of newProfiles() in src/generators/genre_profiles.cpp per data-model.md [FR-001, FR-002, FR-009]
- [X] T008 [US1] Run test_genre_profiles and planner_forms_check; adjust only new-profile fields if distinctness fails [FR-009]

## Phase 4: User Story 2 - Gate-passing MGL fixtures (P1)

**Independent test**: core.genre_presets fixture section; `midigenesis mgl compile` prints no gate failure.

- [X] T009 [P] [US2] Write original fixtures tests/fixtures/mgl/genres/pop.mgl, rock.mgl, lofi_hiphop.mgl, rnb.mgl, trap.mgl (preset tempo band, metre, default key, preset engines, REGISTERs inside instrument ranges, no names of artists or songs) [FR-006, FR-008]
- [X] T010 [US2] Lint/compile/gate each fixture via the CLI and record logs in .autonomy/evidence/MG-635/fixtures.log

## Phase 5: User Story 3 - Cited conventions (P2)

- [X] T011 [P] [US3] Write docs/round5/research/genre-presets.md: per preset, each convention with source id and locator or "general practice convention"; band calibration method and limits [FR-003]
- [X] T012 [US3] Run `python -I scripts/research_check.py` [FR-011]

## Phase 6: User Story 4 - Scoring and bands (P2)

- [X] T013 [US4] Append five weight profiles in genreWeightProfiles() in src/analysis/analysis.cpp [FR-005]
- [X] T014 [US4] Measure seeds 1..8 per preset (calibration print mode of the check), set bands as min-0.05..max+0.05 clamped, two decimals, in src/generators/genre_profiles.cpp; save .autonomy/evidence/MG-635/calibration.log [FR-004]

## Phase 7: Polish & cross-cutting

- [X] T015 [P] Update counts 52 to 57 in README.md, docs/catalog/README.md, docs/guides/engines.md, docs/guides/tutorial.md and the five entries in docs/guides/genre-profiles.md [FR-010]
- [X] T016 Regenerate docs/catalog/integration.md with `catalog_tool integration-report` and confirm only profile counts changed [FR-010]
- [ ] T017 Release build, targeted ctest (core.genre_presets, test_genre_profiles, test_analysis, test_orch_genre, catalog.*, planner_forms, cli.presets, cli.generate*, docs.*, governance.*); core-release build and targeted ctest; logs in .autonomy/evidence/MG-635/
- [ ] T018 Merge main, rebuild, rerun targeted tests, write .autonomy/evidence/MG-635/README.md, commit scoped

## Dependencies

T001 → T003..T005 → T006 → T007 → (T009, T013, T014) → T010 → T015..T018. T002 and T011 are independent.

## Parallel examples

T009 fixtures and T011 research note touch disjoint files; T015 doc counts are independent of code.

## Implementation strategy

MVP: US1 + US2 (presets compose and fixtures gate-pass); then US4 bands and weights; US3 documentation alongside.
