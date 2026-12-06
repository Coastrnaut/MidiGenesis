# Tasks: Album arc check command and order-profile catalogue (MG-702)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/studio-album-arc.md, quickstart.md
**Tests**: required (test-first): `cli.r6_studio_album_arc`, `governance.r6_order_profiles_frozen`

## Phase 1: Setup

- [X] T001 Create tests/r6/album_arc/ with README.md naming both tests, fixtures and the golden file in tests/r6/album_arc/README.md
- [X] T002 [P] Write fixture albums (mg.album/1, tracks without branches, planned energies 0.1..0.6 strictly rising / falling, margin 0.05; a 9-track album; one album with "order_profile": "arch-v1") in tests/r6/album_arc/fixtures/{rising6,falling6,nine,stored-profile}.json

## Phase 2: Foundational

- [X] T003 Check the studio option parser maps `--order-profile` -> params.order_profile and `--album` -> params.album; add the mappings if absent in src/cli/studio_core.cpp

## Phase 3: User Story 1 - score against all orders (P1)

- [X] T004 [US1] Write the failing CLI test tests/r6/album_arc/r6_studio_album_arc.cmake: rising6 rise-v1 -> score 0, orders 720, method exhaustive, percentile >= 99; falling6 -> score 5, percentile <= 1; nine -> method sampled, orders 10000, seed reported; distribution counts sum to orders; two runs byte-identical; result.arc of rising6 equals golden/rising6-rise-v1.json byte for byte; register `cli.r6_studio_album_arc` in tests/cli/CMakeLists.txt (only when midigenesis_ws exists)
- [X] T005 [US1] Implement the `album arc` handler and catalogue row (closed params schema: order_profile string checked against the catalogue so an unknown profile gives ws.album.order_profile, album token maxLength 128; outcomes scored|no_profile_chosen; side effect read; exit codes {0,1,2,3,4,5,7}) in src/cli/studio_album_arc.cpp, declare `addAlbumArcCommand` in src/cli/studio_core.h and register it in the builtin registry
- [X] T006 [US1] Write the golden tests/r6/album_arc/golden/rising6-rise-v1.json from a reviewed first run and add its pins-manifest entry (tests/fixtures/pins-manifest.json)

## Phase 4: User Story 2 - no profile chosen (P1)

- [X] T007 [US2] Extend r6_studio_album_arc.cmake: no option -> exit 0, outcome no_profile_chosen, text `no profile chosen`, no score/percentile/distribution/orders; stored-profile album -> still no_profile_chosen with album_order_profile arch-v1; unknown profile -> ws.album.order_profile with its table exit; empty project -> ws.album.none exit 7; unknown --album token -> ws.album.token; an album with no tracks (fixture tests/r6/album_arc/fixtures/empty.json) -> orders 0 and percentile null; midigenesis_studio_core --input refused
- [X] T008 [US2] Handler: clear the stored profile before calling the baseline, report album_order_profile, percentile null for 0 orders in src/cli/studio_album_arc.cpp

## Phase 5: User Story 3 - frozen catalogue (P1)

- [X] T009 [US3] Write the failing governance script with 5 self-test cases (changed hash without deviation, complete deviation accepted, incomplete deviation refused, guarded experiment manifest before the freeze, catalogue/program profile mismatch) in tests/r6/album_arc/order_profiles_frozen.cmake; register `governance.r6_order_profiles_frozen` in tests/governance/CMakeLists.txt
- [X] T010 [US3] Write the catalogue docs/lab/engineering/rounds/round6/contracts/order-profiles.md (classic-v1, rise-v1, arch-v1 with rules, percentile rule, limit 8, 10,000 samples, seed 20261203)
- [X] T011 [US3] Record the freeze docs/lab/engineering/rounds/round6/contracts/order-profiles.frozen.json (sha256 of the catalogue, recorded_utc, guarded_experiments E31 E32, deviations [])

## Phase 6: Polish

- [X] T012 Regenerate docs/lab/reference/cli/command-catalog.md (`mg_core_tests r6_studio_catalog_check docs ... --write`) and the studio action audit (tests/cli/studio/audit/studio_action_audit.cmake MODE=write); add honesty-reasons entries if required (tests/r6/end_user_paths/honesty-reasons.json)
- [X] T013 Test-count check: `ctest --preset agent-ninja-release -N -R "^(cli\.r6_studio_album_arc|governance\.r6_order_profiles_frozen)"` gives Total Tests: 2; run both tests green
- [ ] T014 Write evidence under .autonomy/evidence/MG-702/ (command, exit code, log sha256, revision, catalogue sha256)
- [ ] T015 Checklist count 0 (`grep -c "\- \[ \]" checklists/*.md`), final report

## Dependencies

- T002 before T004; T003 before T004/T007; T004 before T005 (test-first); T005 before T006; T007 before T008; T009 before T010/T011; T005, T010 before T012; all before T013-T015.
- US1, US2 share the handler file (sequential); US3 is independent of US1/US2 (disjoint files).

## Parallel Example

- T002 and T009 run in parallel (fixtures vs governance script).

## Implementation Strategy

MVP = US1 (scored report). Then US2 (no-profile path), then US3 (freeze), then polish.
