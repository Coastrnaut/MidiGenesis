# Tasks: A re-render that differs from the saved notes is reported and kept apart until accepted (MG-3372)

**Input**: [spec.md](spec.md), [plan.md](plan.md), [data-model.md](data-model.md), [contracts/drift.md](contracts/drift.md)
**Tests**: requested by the spec (SC-001..SC-004).

CTest regex: `^(cli\.studio_song\..*|core\.r6_studio_song_.*|core\.studio_song_.*|backlog\.mg_2609\..*|cli\.r6_studio_song|governance\.r6_studio_catalog_docs|governance\.r6_cli_parity)$`
Planted faults: "commit before compare", "drift on identical", "another first event"; each makes
`cli.studio_song.take_drift` fail.
Golden that changes: tests/resources/generated/reference/cli/command-catalog.md. Exported MIDI bytes do not change.
Depends on MG-3361 (takes, `--regenerate`); build on its branch.

## Phase 1: Setup

- [ ] T001 Read the MG-3361 regenerate branch in src/cli/studio/studio_song.cpp, `replayOne` in src/workspace/history_replay.cpp and `mgl::firstEventDifference` in include/midigenesis/mgl/replay.h.

## Phase 2: Foundational

- [ ] T002 Add `studio.song.drift` → kExitRefused (7) to `exitCodeFor` and `studioErrorCodes` in src/cli/studio/studio_core.cpp; add the trailing test switch `regenerateEngineChange` to `Host` in src/cli/studio/studio_core.h (no product host sets it).

## Phase 3: User Story 1 - a changed re-render keeps the saved notes (P1)

**Independent test**: SC-001, SC-003.

- [ ] T003 [US1] In the regenerate branch of src/cli/studio/studio_song.cpp: compile the stored plan with `mgl::replayPlan` at the seed and stored settings without committing; apply `host->regenerateEngineChange` when set; pick the compared notes (head when the head is not the newest take's revision, reason "edited since take N"; else the newest take with equal `plan_sha256` and `seed`; revision gone: hash only, `first_difference` null, reason "saved notes not kept").
- [ ] T004 [US1] On a difference without `--accept-drift`: set `inv.errorResult` to {drift} (data-model: `compared_take`, `first_difference` {track, track_name, event, recorded {tick, event}, replayed {tick, event}}, `build_from`/`build_to` "only when the builds differ", `reason`) and fail `studio.song.drift` with "re-render differs from take N at track T event E (tick K): saved notes kept; pass --accept-drift to save the new notes"; nothing written.
- [ ] T005 [US1] `--accept-drift`: needs `--regenerate` (else `studio.usage.regenerate`, exit 2); commit through `ws::compilePlan`; the take gets `lineage` `re_render`, `drift_accepted: true`, `drift`; approval cleared. Add `accept_drift` and the take keys to the parameter and output schemas.
- [ ] T006 [US1] Create tests/cli/studio/song/take_drift_check.cpp (Qt-free, in-memory stores) with cases `engine_change`, `accept`, `not_kept`, `usage`, `edited` (plan Tests) and planted faults "commit before compare" and "another first event"; register `cli.studio_song.take_drift` in tests/core/CMakeLists.txt beside `studio_song_best_of_n_check` (PASS_REGULAR_EXPRESSION "studio_song_take_drift_check: OK", TIMEOUT 600).

## Phase 4: User Story 2 - an identical re-render says nothing (P1)

**Independent test**: SC-002.

- [ ] T007 [US2] Cases `identical` (seed 1 twice: `replay`, no `drift` key, no notice) and `other_seed` (seed 2 over an unedited head: no drift) in take_drift_check.cpp; planted fault "drift on identical".

## Phase 5: Polish

- [ ] T008 Regenerate tests/resources/generated/reference/cli/command-catalog.md (`mg_core_tests r6_studio_catalog_check docs <path> --write`) and name it in the commit.
- [ ] T009 `ctest -N -R` with the regex (not empty), then the regex through the test token; record the three planted-fault lines.

## Dependencies

MG-3361 → T001 → T002 → T003 → T004 → T005 → T006 → T007 → T008 → T009.
