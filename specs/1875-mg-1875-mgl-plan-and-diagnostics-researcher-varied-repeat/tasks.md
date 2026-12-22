# Tasks: Varied-repeat planting with a stated varied fraction (MG-1875)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/varied-repeat.md

## Phase 1: Setup

- [X] T001 Add RESUME.md to specs/1875-mg-1875-mgl-plan-and-diagnostics-researcher-varied-repeat/ (removed in the last commit)

## Phase 2: User Story 1 - plant a repeat with a known share of varied notes (P1)

**Independent test**: `ctest -R "^core\.r6_varied_repeat_levels$"`

- [X] T002 [US1] Write tests/r6/metamorphic/levels/varied_repeat_check.cpp: a fixture song built in the test (two 4-bar sections, a pitched lead and a drum track); at fractions 0, 0.25, 0.5, 1 and one seed, recount varied notes independently (pair each target note with the source note at the same section offset, track, length and velocity; differing pitch = varied; drum notes never differ) and compare with params.varied_notes, params.repeat_notes and params.achieved_fraction; V = floor(f*N + 0.5); same request twice gives identical label and output; refusals transform.bad_fraction (-0.1, 1.1) and transform.no_source (a song with one section); a planted label with varied_notes + 1 is reported by the recount
- [X] T003 [US1] Declare `VariedRepeatRequest {songId, variedFraction, seed}`, `kVariedRepeatVersion = 1` and `plantVariedRepeat` in include/midigenesis/analysis/transform_suite.h
- [X] T004 [US1] Implement src/analysis/transform_suite_varied.cpp: plantCopy section_transplant at the seed; pitched added notes found in the output; seeded partial Fisher-Yates over RandomStream(seed).substream("varied") (one rng call per statement); +2 semitones (-2 above 125); label transform "varied_repeat", params {varied_fraction, repeat_notes, varied_notes, achieved_fraction}, changes.varied_notes [{before, after}], added_notes updated, output_sha256 recomputed
- [X] T005 [US1] Add the source to the mg_core list and register core.r6_varied_repeat_levels (mg_test_program in tests/core/CMakeLists.txt, linked to mg_core only)

## Phase 3: Polish

- [X] T006 Build mg_core_tests, run the test and the construct-level and E32 regressions (`^core\.r6_construct_levels|^research\.r6_e32`), write evidence/run.md and delete RESUME.md

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006 (single story; shared files).

## Implementation strategy

One story; MVP is the whole feature.
