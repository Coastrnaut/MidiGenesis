# Tasks: Album arc suggested order and recorded rerun (MG-2673)

**Input**: Design documents from `specs/2673-mg-2673-extends-mg-702-album-arc-check-command-and-order-profile-cat/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/studio-album-arc-suggestion.md

Tests are requested by the spec (FR-008), so the story phases include them.

## Phase 1: Setup

- [ ] T001 Write `RESUME.md` in the spec folder (done, next step, commands) and delete it in the last commit of MG-2673

## Phase 2: Foundational

- [X] T002 Add `std::vector<std::size_t> bestOrder` (0-based album positions, "empty when no order was compared or no profile was chosen") to `ArcBaseline` in include/midigenesis/composer/album_metrics.h
- [X] T003 In `arcBaseline` in src/composer/album_metrics.cpp record the first permutation whose score is strictly lower than the best so far (exhaustive walk from the identity, sampled walk in seed order); leave `arcBaselineToJson` unchanged

## Phase 3: User Story 1 - suggested order (P1)

**Goal**: `--suggest-order` adds the advisory `result.suggestion`.
**Independent test**: falling6 under rise-v1 gives score 0, rising order, `applied` false; the album token is unchanged.

- [X] T004 [US1] In src/cli/studio/studio_album_arc.cpp read the boolean `suggest_order`; when scored with orders > 0 add `result.suggestion` {`order` (track ids from bestOrder), `score` (= `best_score`), `applied` false, `same_as_album`, `statement` per contracts/studio-album-arc-suggestion.md}
- [X] T005 [US1] Document `suggest_order` (boolean) in the params schema and `suggestion` in the output schema of the `album arc` catalogue in src/cli/studio/studio_album_arc.cpp
- [X] T006 [US1] Add the story 1 scenarios (falling6 rise-v1, nine sampled, classic-v1 and arch-v1 score = best_score, album token unchanged, same_as_album on rising6) to tests/r6/album_arc/album_arc_recorded_rerun.cmake

## Phase 4: User Story 2 - profile off, default output unchanged (P1)

**Independent test**: no profile + flag gives exit 0 and no suggestion; MG-702 golden unchanged.

- [X] T007 [US2] Add to tests/r6/album_arc/album_arc_recorded_rerun.cmake: `--suggest-order` without profile (exit 0, `no_profile_chosen`, no `suggestion`), unknown profile with the flag (exit 5 `ws.album.order_profile`), empty album with the flag (no `suggestion`), and without the flag no `suggestion` anywhere and result.arc equal to tests/r6/album_arc/golden/rising6-rise-v1.json

## Phase 5: User Story 3 - recorded execution and clean rerun (P2)

**Independent test**: CTest `cli.album_arc_recorded_rerun`.

- [X] T008 [US3] In tests/r6/album_arc/album_arc_recorded_rerun.cmake record falling6 classic-v1 `--suggest-order` (`result.arc` and `result.suggestion`) to `recorded.json` in the work folder, build a fresh project from the same import and fixture, rerun, compare both parts byte for byte; assert 720 orders with distribution sum 720 on a six-track album
- [X] T009 [US3] Register `cli.album_arc_recorded_rerun` in tests/cli/CMakeLists.txt next to `cli.r6_studio_album_arc` (same inputs, PASS_REGULAR_EXPRESSION "album_arc_recorded_rerun: OK", TIMEOUT 600) and list it in tests/r6/album_arc/README.md

## Phase 6: Polish

- [X] T010 Add the gate-core dropped-list row for `cli.album_arc_recorded_rerun` in tests/governance/gate_core_step/core-step-dropped-tests.tsv if the core filter drops it, and a test-honesty entry in tests/r6/end_user_paths/honesty-reasons.json if needed (result: no row needed; the CLI test is not in the core build and governance.gate_core_step_dropped_list passes)
- [X] T011 Regenerate tests/resources/generated/reference/interfaces/interface-index.json (new parameter) and check it prints 0 defects
- [X] T012 Build `midigenesis_ws` `midigenesis_core_cli` `mg_core_tests` `mg_repo_check` through the token and run `ctest -R "^(cli\.album_arc_recorded_rerun|cli\.r6_studio_album_arc|governance\.r6_order_profiles_frozen|core\.r6_album_arc_shuffle|governance\.(interface_index|r6_test_honesty))$"`

## Dependencies

T002 -> T003 -> T004 -> T005; T006..T008 need T004; T009 after T006..T008; T010..T012 last. US2 and US3 depend on US1's code only for the flag.

## Parallel opportunities

T005 and T006 touch different files once T004 is in. Tests T006..T008 are one file, so sequential.

## Implementation strategy

MVP: T002..T006 (suggestion). Then US2 assertions, then the recorded rerun and polish.
