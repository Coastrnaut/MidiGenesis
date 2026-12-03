# Tasks: Round 5 scripted journeys (MG-641)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/round5-journeys.md, quickstart.md
**Tests**: this feature IS a test suite; every task is test code, fixtures or checks (test-first: the red phase runs the
program and checker before any oracle exists).

Requirement map: FR-001/002 (journey set, stages) -> T008..T019; FR-003 (public surfaces) -> every journey task;
FR-004 (mock labels) -> T005, T021; FR-005/006 (records, determinism) -> T004, T020; FR-007 (regeneration) -> T020,
T024; FR-008 (oracle checker) -> T006, T021; FR-009 (approval simulation) -> T011, T015; FR-010 (offline) -> T005,
T022; FR-011 (extensible) -> T024; FR-012 (process journey) -> T018; FR-013 (diff output) -> T004; FR-014 (locks and
revisions) -> T011, T015, T016.

## Phase 1: Setup

- [X] T001 Create tests/fixtures/round5_journeys/inputs/ and tests/fixtures/round5_journeys/oracles/ (inputs only; no oracle yet)
- [X] T002 Create tests/round5_journeys.cmake registering `core.round5_journeys` (mg_core_tests runner, links mg_mcp), `workspace.round5_cli_journey` (MIDIGENESIS_BUILD_QT and Python, RUN_SERIAL), `docs.round5_journey_oracles` and `docs.round5_journey_oracles_negative`; add one include line in tests/CMakeLists.txt

## Phase 2: Foundational (blocks every story)

- [X] T003 Journey harness in tests/core_standalone/round5_journeys_check.cpp: MCP server over an in-memory song workspace plus temporary session root (MG-626 pattern), `call()` that records tool names and arguments, path-argument guard, mock-provider factory (`ai::ScriptedModelProvider`, isMock true) and request counters
- [X] T004 Record builder and oracle compare in tests/core_standalone/round5_journeys_check.cpp: `mg.round5.journey/1`, canonical JSON (sorted keys, 2-space indent, LF), 4-decimal rounding, first-difference report `ORACLE <id>: <path>: expected <x> actual <y>`, `regenerate:` line, `--write-oracles`, `--actual-dir`, `--only`
- [X] T005 Mock-label guard in tests/core_standalone/round5_journeys_check.cpp: every provider step takes `mock` from the product's provenance/label and fails when false; record fields `evidence_class: "scripted-mock"`, `mock: true`, `counts_as_real: false`
- [X] T006 [P] Oracle checker tests/scripts/round5_journey_oracles.py (schema, 6 journeys, labels, step numbering, stage/surface names, provider mock flag, refusal codes, stage union = 8, no user-profile/drive path or key-shaped text, canonical form) with `--self-test` mutating one defect per class
- [X] T007 Red phase: build, run `core.round5_journeys` and `docs.round5_journey_oracles` with no oracles; save .autonomy/evidence/MG-641/red-phase.log

## Phase 3: User Story 1 - In-app song journey with a mocked Claude (P1) MVP

Independent test: `round5_journeys_check <fixtures> --only song_claude_mock` equals oracles/song_claude_mock.json.

- [X] T008 [P] [US1] Inputs: tests/fixtures/round5_journeys/inputs/brief_evening.txt, plan_lint_error.mgl (validates, one MG-619 lint error), plan_kit.mgl (clean), critic_diff.json (mg.critic.mgl_diff/1, one replace citing F1)
- [X] T009 [US1] Brief to plan: SongSessionPlanner.run with the mocked Claude (2 replies: lint error, clean) -> proposed, 2 requests, repair turn 1, provenance mock; flowSnapshot step; generationPlanText
- [X] T010 [US1] Lint, compile, metrics: mgl.lint (0 errors), workspace.open_session, mgl.compile_candidate (session), evaluate.metrics family song (rounded values), evaluate.gate
- [X] T011 [US1] Critique and revision: orch::critique with the mocked critic (planMgl, planRevision, locks) -> diff accepted; scripted person applies it; lint and compile the revised plan; before/after metric; song-target compile (the before/after metric uses evaluate.metrics on both candidates, see the contract note); export refused before approval (main unchanged); simulated approval (`TEST: simulated person approval`); song.export (MGL and MIDI hashes, SMF parses)

## Phase 4: User Story 2 - Album journey: sequencing and export (P1)

Independent test: `--only album_sequence_export` equals oracles/album_sequence_export.json; the process journey equals oracles/cli_album_process.json.

- [X] T012 [P] [US2] Album inputs: reuse tests/fixtures/album (album.json and 4 MGL plans, MG-629, read only)
- [X] T013 [US2] In-process album journey: person commits the album; 4 x mgl.lint; 4 x AlbumService::addTrack (compiled envelopes); sequenceAlbum preview (token unchanged); stale apply refused (ws.album.stale, unchanged); apply; checkArc; measureAlbum (curves, recurring motifs); exportBundle (file names, sha256, manifest hashes match)
- [X] T018 [US2] Process journey tests/scripts/round5_cli_journey.py over midigenesis_ws (create, album set, add-track x4, sequence preview/stale/apply, check, metrics, export) with record `cli_album_process` and `--write-oracles`

## Phase 5: User Story 3 - Agent journey over MCP (P2)

Independent test: `--only mcp_agent_song` equals oracles/mcp_agent_song.json.

- [X] T014 [P] [US3] Inputs: tests/fixtures/round5_journeys/inputs/agent_draft.mgl (lint error) and agent_fixed.mgl, agent_revised.mgl
- [X] T015 [US3] Scripted mock client: song.read, mgl.lint x2, compile (session), metrics, gate, diagnose, compile revised, before/after metric, person edit, song compile with stale token refused (unchanged), song compile, export refused, simulated approval, export; no path-like argument in any call

## Phase 6: User Story 4 - Failure journeys stay honest (P2)

Independent test: `--only song_local_refused_repair` and `--only provider_failure_offline` equal their oracles.

- [X] T016 [US4] Local refused and repaired: local-labelled mock with 2 invalid replies -> refused after 2 requests, refusedMgl kept; repairRefused by the person -> proposed, personRepaired, request count still 2; lint; compile (session)
- [X] T017 [US4] Provider failure and offline fallback: failing mock -> provider_failed after 1 request, mock script not exhausted further; planOffline with shown=false refused (orch.llmplan.fallback_not_shown); with shown=true -> offline_fallback; compile (session); metrics

## Phase 7: Polish and verification

- [X] T019 Write the oracles once with --write-oracles, run twice and confirm byte-identical; commit tests/fixtures/round5_journeys/oracles/*.json
- [X] T020 Determinism and diff output: run with a deliberately altered oracle copy in a temp dir to see the ORACLE line and regenerate command (log in evidence)
- [X] T021 Run docs.round5_journey_oracles and its negative self-test
- [ ] T022 Native verification: Release build, `ctest --preset windows-msvc-release -R "round5_journey|round5_cli_journey"`, core-release build and `ctest --preset windows-msvc-core-release -R round5_journeys`; regressions `-R "^(cli|mcp|workspace|core\.album|core\.mcp|governance|docs)\."` subsets; logs under .autonomy/evidence/MG-641/
- [ ] T023 Evidence: source revision, run logs, README of the evidence folder
- [X] T024 Extension note in specs/641-mg-641-round-5-scripted-journeys/contracts/round5-journeys.md: which pending feature extends which journey and which oracle it regenerates

## Optional real validation (not part of this feature)

- MG-642 runs the same stages with real Claude and local Qwen under a new owner spend cap; nothing here contacts a provider.

## Dependencies

Setup (T001-T002) -> Foundational (T003-T007) -> US1 (T008-T011) and US2 (T012-T013, T018), US3 (T014-T015), US4 (T016-T017) in any order -> Polish (T019-T024).

## Parallel examples

- T006 (Python checker) beside T003-T005 (C++ harness).
- Input fixtures T008, T012, T014 in parallel.

## Implementation strategy

MVP = US1 with its oracle; then US2 (both hosts), US3, US4; then oracles, checker and native verification.
