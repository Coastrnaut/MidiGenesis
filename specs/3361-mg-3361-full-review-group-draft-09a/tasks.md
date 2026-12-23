# Tasks: Each take of a song says whether it is a fresh draw, a selection, a replay or a re-render (MG-3361)

**Input**: [spec.md](spec.md), [plan.md](plan.md), [data-model.md](data-model.md), [contracts/take-lineage.md](contracts/take-lineage.md)
**Tests**: requested by the spec (SC-001..SC-003).

CTest regex: `^(cli\.studio_song\..*|core\.r6_studio_song_.*|core\.studio_song_.*|backlog\.cap_0259\.ac03_offline_lane_song|cli\.r6_studio_song|governance\.r6_studio_catalog_docs|governance\.r6_cli_parity)$`
Planted faults: "replay as fresh draw", "seed change as replay", "captured re-render as fresh draw", "a send on
regenerate"; each makes `cli.studio_song.take_lineage` fail.
Golden that changes: tests/resources/generated/reference/cli/command-catalog.md. Exported MIDI bytes do not change.
Order with MG-3352 (same file): MG-3352 first, then this feature on top.

## Phase 1: Setup

- [ ] T001 Read the generate block (~716-807), approve (~830-840), cmdSongStatus (~843) and the schemas (~913-966) of src/cli/studio/studio_song.cpp, `executableSha256` in studio_core.h, and tests/cli/studio/song/best_of_n_check.cpp.

## Phase 2: Foundational

- [ ] T002 In src/cli/studio/studio_song.cpp add `appendTake(rec, take)` and `lineageOf(takes, plan, seed, build)` (data-model: lineage "`fresh_draw` | `selection` | `replay` | `re_render`"; `replay_of` "n of the newest earlier take with the same plan, seed and build"; `seed_from`/`seed_to`, `build_from`/`build_to` "only `re_render`, against the newest earlier take").

## Phase 3: User Story 1 - every take carries its lineage (P1)

**Independent test**: SC-001.

- [ ] T003 [US1] First take in the generate block: after `compilePlan` and the head snapshot, append take 1 (`selection` with `attempts` when attemptCount > 1, else `fresh_draw`; plan_sha256 of the compiled plan text; build {version, executableSha256()}; midi_sha256 of the SMF bytes).
- [ ] T004 [US1] `--regenerate`: a branch before the generate block in src/cli/studio/studio_song.cpp; refusals before any save (`studio.usage.regenerate`, exit 2: without `--resume`, before generate, with `--attempts`, `--provider` or `--accept-plan-value`); compile the stored reviewed plan at `--seed` (default newest take's seed) via `ws::compilePlan` on the draft branch; no provider call; append the take; clear `approved`; outputs as generate; an older flow first gets take 1 from its stored revision (`note` "recorded before takes").
- [ ] T005 [US1] Approve records `approved_take`; cmdSongStatus shows `takes` (or `takes_note`) and `--lineage KIND` (refusal `studio.usage.lineage`, exit 2); add `regenerate`, `lineage` and `takes` to the parameter and output schemas.
- [ ] T006 [US1] Create tests/cli/studio/song/take_lineage_check.cpp (Qt-free, in-memory stores): cases `lineage` (seed 1, regenerate 1, regenerate 2: fresh_draw, replay with identical MIDI, re_render 1 to 2; `--lineage re_render` lists take 3), `selection` (`--attempts 3`), `refusals`, `older`, `build_change` (the newest take's `build.exe_sha256` changed in the stored record, then a regenerate at the same seed: `re_render` with `build_from`/`build_to`, not `replay`); planted faults "replay as fresh draw" and "seed change as replay". Register `cli.studio_song.take_lineage` in tests/core/CMakeLists.txt beside `studio_song_best_of_n_check` (PASS_REGULAR_EXPRESSION "studio_song_take_lineage_check: OK", TIMEOUT 600).

## Phase 4: User Story 2 - a captured plan re-rendered without a send (P1)

**Independent test**: SC-002.

- [ ] T007 [US2] Case `captured` in take_lineage_check.cpp: plan from a local-model mock (`Host::localModel`) counting calls; regenerate at seed 1 and 2; both takes keep plan hash P; calls stay 1; lineages replay and re_render; planted faults "captured re-render as fresh draw" and "a send on regenerate".

## Phase 5: Polish

- [ ] T008 Regenerate tests/resources/generated/reference/cli/command-catalog.md (`mg_core_tests r6_studio_catalog_check docs <path> --write`) and name it in the commit; existing studio song tests keep their MIDI hashes.
- [ ] T009 `ctest -N -R` with the regex (not empty), then the regex through the test token; record the four planted-fault lines.

## Dependencies

T001 → T002 → T003 → T004 → T005 → T006 → T007 → T008 → T009.
