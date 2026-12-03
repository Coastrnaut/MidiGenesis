# Tasks: Real provider connect check (MG-607)

**Input**: Design documents from `specs/607-mg-607-real-provider-connect-check/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/real-connect-check.md

Tests are required (constitution V, spec FR-012): written first, red-phase log recorded before implementation.
Real validation (the lead's runs against Qwen and Claude) is separate and optional for this change: tasks T020-T021 are
the lead's, not the agent's.

## Phase 1: Setup

- [X] T001 Split `main` out of tests/tools/real_validation.cpp into tests/tools/real_validation_main.cpp, declare `int mgrv::run(const QStringList& args)` in tests/tools/real_validation.h, build tests/tools/real_validation.cpp as static library `mg_real_validation` in tests/CMakeLists.txt
- [X] T002 Lower the tool's hard cap to 71.711733 USD and extend the approval string with the owner's 2026-12-02 MG-607 decision in tests/tools/real_validation.cpp

## Phase 2: Foundational

- [X] T003 Add `--mock yes` seams in tests/tools/real_validation.cpp: ChainBuilder installs a scripted tool-capable adapter via ProviderFactory::setAdapterBuilder (labelled mock); ChainBuilder accepts a local endpoint from `--local-url`
- [X] T004 Register test tests/qt/test_real_validation_connect.cpp (glob) and link it to mg_real_validation in tests/CMakeLists.txt

## Phase 3: User Story 1 - Connect check (P1)

**Goal**: app's one-step connect + local detect, test-scoped credential, masked key. **Independent test**: mock list -> newest Opus, credential deleted, embeddings excluded, result mock.

- [X] T005 [US1] Test: connect with a scripted model list selects the newest Opus, records derived parameters, masked key, credential deleted and verified absent, `mock: true`, in tests/qt/test_real_validation_connect.cpp
- [X] T006 [US1] Test: local detect against a loopback MockHttpServer (random port) offers the loaded chat model with its loaded context and excludes the embedding model, in tests/qt/test_real_validation_connect.cpp
- [X] T007 [US1] Test: missing key file blocks before any request (exit 3, 0 model-list requests), in tests/qt/test_real_validation_connect.cpp
- [X] T008 [US1] Implement `connect` (ClaudeConnector + HttpClaudeModelsPort + StudioConnectCommitPort with a test-scoped target, temp consent/settings, delete + verify; detectLocalModels on the `--local-url` port only; deriveParameters/derivedToJson) in tests/tools/real_validation.cpp

## Phase 4: User Story 2 - One AI song end to end (P1)

**Goal**: brief -> planner -> adopt -> coordinator with tool loop -> approve all -> final song. **Independent test**: mock reaches a final song with tool calls and approved proposals.

- [X] T009 [US2] Test: aisong (claude, mock) records plan source model, tool calls by name >= 1, proposals staged and approved >= 1, final hash and counts, `mock: true`, in tests/qt/test_real_validation_connect.cpp
- [X] T010 [US2] Test: aisong with a failing plan (mock script plan_fail) records `real_path: failed`, no offline fallback, exit 3, in tests/qt/test_real_validation_connect.cpp
- [X] T011 [US2] Test: aisong local (mock adapter) runs through the local chain, in tests/qt/test_real_validation_connect.cpp
- [X] T012 [US2] Implement `aisong` (SQLite workspace in --work, saveForDispatch, SongSessionPlanner::run, generationPlanText, adoptAndStart, MGL compile, Coordinator with RoleToolPolicy + registryToolResolver + durable runner with counting handlers, approve all, DocumentBridge commit, metrics summary) in tests/tools/real_validation.cpp

## Phase 5: User Story 3 - Cap and no resend (P1)

- [X] T013 [US3] Test: a spend file near the cap refuses the first Claude request before sending (0 adapter calls, `refused` wire line), in tests/qt/test_real_validation_connect.cpp
- [X] T014 [US3] Test: a checkpoint with a dispatched plan request without an answer is not resent (uncertain_not_resent, 0 adapter calls), in tests/qt/test_real_validation_connect.cpp
- [X] T015 [US3] Test: --cap above the hard cap is clamped to 71.711733, in tests/qt/test_real_validation_connect.cpp
- [X] T016 [US3] Wire the existing WireGuard and ReplayProvider into aisong (checkpoint key = plan / role turn ordinal) in tests/tools/real_validation.cpp

## Phase 6: Polish

- [X] T017 [P] Runbook docs/round4/real-connect-check.md (exact commands, Qwen first then Claude, evidence under .autonomy/evidence/MG-607/)
- [x] T018 Red-phase log and green logs in .autonomy/evidence/MG-607/ (Release build, core-release build, new test, related suites, governance/docs)
- [x] T019 Merge latest main, rerun the new test and governance/docs checks (lead: merged into main; the batch gate on main reruns everything)
- [x] T020 (lead) Run the Qwen commands of the runbook and record evidence (done 2026-12-03: real-local-connect, real-local-aisong)
- [x] T021 (lead) Run the Claude commands of the runbook under the cap and record evidence (done 2026-12-03: real-claude-connect, real-claude-aisong; 0.53 USD)

## Dependencies

T001-T004 before all stories; US1, US2, US3 independent after that (US3 tests use the aisong command from US2).
Tests T005-T007, T009-T011, T013-T015 are written before T008, T012, T016.

## Parallel examples

T017 runs in parallel with any implementation task. Within stories all tasks touch the same two files, so they run serially.

## Implementation strategy

MVP = US1 (connect). Then US2 + US3 together (aisong with guard), then runbook and evidence.

## Phase 7: Convergence

- [X] T022 State in docs/round4/real-connect-check.md that a role's tool loop is recorded durably only when the adopted session has a task of that role (otherwise in memory, as in the studio), and that the result reports both counts per FR-005 (partial)
