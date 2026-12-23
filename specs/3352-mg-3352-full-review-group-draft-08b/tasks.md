# Tasks: Plan, render and export statuses of a song are recorded separately (MG-3352)

**Input**: [spec.md](spec.md), [plan.md](plan.md), [data-model.md](data-model.md), [contracts/stage-status.md](contracts/stage-status.md)
**Tests**: requested by the spec (SC-001..SC-004).

CTest regex: `^(cli\.studio_song\..*|core\.r6_studio_song_.*|core\.studio_song_.*|backlog\.cap_0259\.ac03_offline_lane_song|cli\.r6_studio_song|governance\.r6_studio_catalog_docs|governance\.r6_cli_parity)$`
Planted faults: "status success", "plan not offered", "song marked failed with the draft hidden", "export marked done";
each makes `cli.studio_song.stage_status` fail.
Golden that changes: tests/resources/generated/reference/cli/command-catalog.md (output schemas gain `stages` and
`recover`); exported MIDI bytes do not change.

## Phase 1: Setup

- [ ] T001 Read src/cli/studio/studio_song.cpp (saveFlow/loadFlow, finish, saveRec, the generate block, the outputs, cmdSongStatus, kCreateOutput and the status schema) and tests/cli/studio/song/offline_lane_check.cpp; confirm with `midigenesis mgl validate` that a generation plan with one track and an empty part compiles (research R2) and record the chosen fixture plan in research.md.

## Phase 2: Foundational

- [ ] T002 In src/cli/studio/studio_song.cpp add `setStage(rec, name, status, code, message)` and a run-start reset: `stages` {plan, render, export} each `{"status": "not_reached"}` (data-model: status "`done` | `failed` | `not_reached` | `not_requested` (`not_requested` only for export)"; `code`, `message` "only with `failed`").

## Phase 3: User Story 1 - no notes is not success (P1)

**Independent test**: SC-001.

- [ ] T003 [US1] Plan stage: `done` when the reviewed plan is accepted, `failed` with the refusal code when refused after the repair turn (MG-2870), in src/cli/studio/studio_song.cpp.
- [ ] T004 [US1] Render stage (after a failed render, export follows data-model.md: plan file only) after `compilePlan` and `svc.snapshot(draft)`: zero notes in `head->envelope.score` sets render `failed` (`studio.validation.no_notes`, "the song has no notes") with the revision still shown; else `done` with `revision` and `content_hash`; `saveRec` before any output; with render failed skip the MIDI write and return the error after export (exit 5 through exitCodeFor).
- [ ] T005 [US1] Create tests/cli/studio/song/stage_status_check.cpp (Qt-free, in-memory stores as in offline_lane_check, local-model mock through `Host::localModel` answering the T001 plan): case `no_notes` asserts render failed, exit 5, no song.mid, export `not_reached` when only `--out` was asked; planted fault "status success". Register `cli.studio_song.stage_status` in tests/core/CMakeLists.txt beside `studio_song_offline_lane_check` (PASS_REGULAR_EXPRESSION "studio_song_stage_status_check: OK", TIMEOUT 600).

## Phase 4: User Story 2 - recover offer (P1)

**Independent test**: SC-002.

- [ ] T006 [US2] `recover` {plan_sha256, commands} in `finish` and cmdSongStatus when plan `done` and render `failed`; commands exactly as in contracts/stage-status.md; `--plan-out` still written after a failed render (Clarifications Q5).
- [ ] T007 [US2] Case `recover` in stage_status_check.cpp: status shows plan done, render failed and both command lines; running the first offline writes the plan file and makes no provider call (calls 0); planted fault "plan not offered".

## Phase 5: User Story 3 - failed export after a saved draft (P1)

**Independent test**: SC-003.

- [ ] T008 [US3] Export stage in src/cli/studio/studio_song.cpp: `not_requested` with no output option; writes in the order out, plan-out, each passing `OutputSave{inv.host.exportFaults.outputSave}`; `files` [{format, written}]; on a write error set `failed` (code, message), save the record, then return the error as today; `done` only when every requested file was written.
- [ ] T009 [US3] Case `export_fail` in stage_status_check.cpp: `exportFaults.outputSave` set to `platform::SaveStep::Write`; exit 3 (`studio.io.output`); a new service on the same store; `studio song status` shows render done with hash H, export failed, draft head H; planted faults "song marked failed with the draft hidden" and "export marked done".

## Phase 6: Polish

- [ ] T010 Status for records without `stages`: `stages_note` "recorded before stage statuses"; case `unchanged`: a normal offline run exports the same song.mid bytes as before the change (sha256 of the offline-lane fixture) and only the `stages` key is new in the output; case `record_save_fails`: a store wrapper whose next checkpoint-draft save fails makes the run return that workspace error and write no export file (FR-004).
- [ ] T011 Add `stages` and `recover` to kCreateOutput and the status output schema; regenerate tests/resources/generated/reference/cli/command-catalog.md with `mg_core_tests r6_studio_catalog_check docs <path> --write` and name it in the commit.
- [ ] T012 `ctest -N -R` with the regex (not empty), then the regex through the test token; record the four planted-fault lines.

## Dependencies

T001 → T002 → T003 → T004 → T005 → T006/T007 → T008/T009 → T010 → T011 → T012.
