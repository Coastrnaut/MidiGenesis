# Tasks: Studio lab presents rankings and refines honestly (MG-1551)

Tests are requested (SC-004: three backlog tests with planted negatives).

## Phase 1: Setup

- [x] T001 Confirm the already-met check (research.md) and pick two metric ids from `bench::fitnessMetrics()` for the planted reversal pool

## Phase 2: Foundational

- [x] T002 Add `struct RankReversal {a, b, previousA, previousB, currentA, currentB}` and `rankReversals(previousOrder, currentOrder)` (strict swaps, 1-based, sorted by previous position of a then b) to `include/midigenesis/analysis/ranking.h` and `src/analysis/ranking.cpp`
- [x] T003 Extend `labcmd::rank` in `include/midigenesis/evolution/lab_commands.h` / `src/evolution/lab_commands.cpp` with an options struct: weight profile name, previous weights spec, previous profile name (existing call keeps working)

## Phase 3: User Story 1 - profile disclosure (P1) MVP

- [x] T004 [US1] In `labcmd::rank`: resolve `analysis::weightProfileFor(name)`; objectives = weights > 0, sense more, sorted by metric; add `weight_profile` {name, version, label "developer preference, not a quality score", weights [{metric, weight}] sorted} and `summary` lines; refuse unknown name or profile with --objectives (`studio.usage.weight_profile`)
- [x] T005 [US1] `src/cli/studio/studio_lab.cpp`: `--weight-profile` option passed through, declared in the lab rank input schema; output schema lists the new optional fields
- [x] T006 [US1] Test mode `profile` in `tests/cli/studio/lab/mg1551_lab_present.cmake`: funk and one other profile, every weight shown equal to the objectives used, label present; planted negative: unknown profile exits 2, --objectives plus --weight-profile exits 2, rank without the option has no `weight_profile`

## Phase 4: User Story 2 - rank reversals (P1)

- [x] T007 [US2] In `labcmd::rank`: with `--previous-weights` or `--previous-profile`, rank the same metric values under the previous objectives; add `previous` {source, name, objectives, order}, `current_order`, `rank_reversals` and summary lines ("no pair changed order" when empty); both previous options together or a bad previous are `studio.usage.previous`
- [x] T008 [US2] `src/cli/studio/studio_lab.cpp`: pass and declare `--previous-weights`, `--previous-profile`
- [x] T009 [US2] Test mode `reversals`: rank a 3-song pool under W1 and W2 separately, compute the swapped pairs in the script, then rank W2 with `--previous-weights W1` and require exactly those pairs (at least one); planted negative: the same weights as previous give an empty list and the no-change line

## Phase 5: User Story 3 - zero-change refine (P2)

- [x] T010 [US3] `labcmd::critiqueLoop` a1: `orch::diffNotes(start, run.best)` -> `changed_notes` {added, removed, changed, total}; at total 0 add `regenerate_offer` {message, command with --compile-seed N+1 and --seed S} and summary line; else the changed summary line (needs the compile seed passed in from `src/cli/studio/studio_lab.cpp`)
- [x] T011 [US3] Test mode `refine`: a refine with budget giving 0 accepted proposals reports total 0 with the offer; a refine that changes notes reports total > 0, equal to added+removed+changed, and no offer (planted negative)

## Phase 6: Polish

- [x] T012 Register `backlog.cap_0187.ac01_weight_profile_named_and_shown`, `backlog.cap_0187.ac04_rank_reversals_marked`, `backlog.cap_0187.ac05_zero_change_refine_reported` in `tests/cli/CMakeLists.txt`
- [x] T013 Regenerate any studio command catalogue snapshot the schema change affects; build `midigenesis_ws`, run `-R "cap_0187|studio_lab|lab_rank"` and the cli/studio suites through the test token

## Dependencies

T001-T003 → US1 (T004-T006) → US2 (T007-T009); US3 (T010-T011) only needs T003-free code (independent); T012-T013 last.

## Phase 7: Convergence

- [x] T014 Add the funk genre weight profile to the `profile` mode loop of `tests/cli/studio/lab/mg1551_lab_present.cmake` and check the report names it per SC-001 (partial)
