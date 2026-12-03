# Tasks: MG-587 One-step Claude connect

**Input**: Design documents from `specs/587-mg-587-one-step-claude-connect/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/claude-connect.md, quickstart.md

**Tests**: requested (constitution V, test-first; spec NFR-002). Every test task precedes its implementation and its
red-phase log is saved under `.autonomy/evidence/MG-587/`.

## Phase 1: Setup

- [X] T001 Create the evidence folder `.autonomy/evidence/MG-587/` and record the source revision in `.autonomy/evidence/MG-587/README.md`
- [X] T002 [P] Add sources S1030 (List Models API reference) and S1031 (Claude API errors) to `docs/research/sources.json` and `docs/research/source-register.md`; write `docs/round4/research/mg-587-one-step-claude-connect.md`; run `python -I scripts/research_check.py`

## Phase 2: Foundational (core contract, blocks every story)

- [X] T003 Write the core header `include/midigenesis/ai/claude_connect.h` per contracts/claude-connect.md (types, ports, `ClaudeConnector`, constants `kModelsPageLimit = 1000`, `kMaxModelsPages = 10`, id "at most 128 chars", display name "at most 128 chars")
- [X] T004 Write the Qt-free check `tests/core_standalone/claude_connect_check.cpp` (parsing incl. null versus missing `line`, epoch `created_at`, lifecycle order, multi-page merge, newest-Opus and best-available selection, key shape, redaction, connector with fake ports: success, every error kind, rollback, no request on shape/consent refusal) and register `core.claude_connect` in `tests/CMakeLists.txt`
- [X] T005 Build with a stub `src/ai/claude_connect.cpp` that returns failures; run `core.claude_connect`; save the red log `.autonomy/evidence/MG-587/red-core.log`
- [X] T006 Implement `src/ai/claude_connect.cpp` (parsing via `mg::Json`, RFC 3339 to UTC seconds, selection, error mapping from `ProviderFailure`, `ClaudeConnector::validate/commit/connect`, `redactKey`)

**Checkpoint**: `core.claude_connect` green in the Release and the core-only Release presets.

## Phase 3: User Story 1 - Connect with one paste and one confirm (P1) MVP

**Goal**: key in, newest Opus connected. **Independent test**: scripted mock list with two Opus models over two pages.

- [X] T007 [P] [US1] Write `tests/qt/test_claude_connect.cpp` success cases with a scripted mock transport (labelled mock; records URL, method, headers): two pages, `after_id` follow-up, request headers (pinned version, bearer), request-scoped network admits only the official origin, credential store holds the key, persistent consent grant for the selected model, provider settings (provider claude, model id), network allowlist gained `api.anthropic.com:443` with old entries kept, provider profile registry entry, status "Connected: <display name>"; update of an existing connection
- [X] T008 [US1] Implement `include/midigenesis/qt/claude_connect_service.h` and `src/qt/claude_connect_service.cpp`: `connectCheckNetwork`, `HttpClaudeModelsPort` (default transport `guardedPostJson`, 1 MiB bound, 30 s timeout, headers cleared after the call) and `StudioConnectCommitPort` (snapshot, store key, consent grant, settings/network/profile write, rollback)
- [X] T009 [US1] Add one loopback `MockHttpServer` case in `tests/qt/test_claude_connect.cpp` that runs the real guarded transport end to end (mock label kept)
- [X] T010 [P] [US1] Write `tests/gui/test_connect_claude_dialog.cpp`: one key field (password echo), consent text, Connect is NOT the default button (MG-171 convention: Enter never grants network consent), success status and `connected` signal, key field cleared after success, accessible names, tab order
- [X] T011 [US1] Implement `src/gui/connect_claude_dialog.h/.cpp` (`ConnectClaudeDialog`, QtConcurrent check, window-thread commit, `forStudio` factory)

## Phase 4: User Story 2 - Clear typed errors (P1)

**Goal**: each failure typed, nothing stored. **Independent test**: one scripted response per failure.

- [X] T012 [P] [US2] Extend `tests/qt/test_claude_connect.cpp`: 401 invalid key, 403 no access, 429 and 529 rate limited, 500 provider error, transport network error, policy refusal, malformed page, endless pagination bound, cancel, credential write failure with rollback (previous key, settings and consent restored), key-format and missing consent send nothing
- [X] T013 [US2] Security scan in `tests/qt/test_claude_connect.cpp`: with a message handler capturing all Qt log output, a temp directory holding the settings file, the consent file and a fake workspace directory, run success and every failure path with a key-shaped fake (contains "fake") and an error body echoing it; assert zero occurrences in logs, files, result messages and profile JSON
- [X] T014 [US2] Dialog error display in `tests/gui/test_connect_claude_dialog.cpp` (error text shown, key never in any label, Connect re-enabled)

## Phase 5: User Story 3 - No Opus: offer the best available (P2)

- [X] T015 [P] [US3] Tests: list without Opus gives `no_opus` with the offered Sonnet model and stores nothing; accepting commits the offered model without a second request; empty list gives `no_models` (`tests/qt/test_claude_connect.cpp`, `tests/gui/test_connect_claude_dialog.cpp` "Use <model>" button)
- [X] T016 [US3] Implement the offer path in `src/gui/connect_claude_dialog.cpp` (object name `connectClaudeUseOffered`)

## Phase 6: Polish & cross-cutting

- [X] T017 [P] Document the connect flow in `docs/guides/provider-operations.md` ("Connect Claude in one step")
- [X] T018 Run the quickstart commands; save logs `.autonomy/evidence/MG-587/green-*.log`; run `python -I scripts/arch_check.py` and the repo hygiene test
- [X] T019 Scoped commit for MG-587

## Optional real validation (not part of this feature)

- MG-606: one real connect with the owner's key under an owner cap. Not run here; no real result is claimed.

## Dependencies

Phase 1 -> Phase 2 -> US1 -> (US2, US3 in parallel on disjoint test sections) -> Polish. T007/T010 can be written in
parallel; T008 before T009; T011 after T008.

## Implementation strategy

MVP = Phase 2 + US1. US2 and US3 extend the same files with tests first. Requirement map: FR-001/015 T010-T011;
FR-002 T004/T012; FR-003 T007-T009; FR-004 T004/T007; FR-005 T015-T016; FR-006/007/008/016 T007-T008; FR-009 T010;
FR-010 T004/T012; FR-011 T013; FR-012 T012; FR-013 T012; FR-014 T003/T011; FR-017 T011; NFR-001 T004-T005;
NFR-002 T007/T009; NFR-003 T012.

## Phase 7: Convergence

- [X] T020 Show the selected model id in the status details (accessible description and tooltip) of `src/gui/connect_claude_dialog.cpp` per FR-009 (partial)
- [X] T021 Add a dialog test in `tests/gui/test_connect_claude_dialog.cpp` that stops a running check (blocking scripted mock) and asserts "cancelled" with nothing stored per Spec Edge Cases (partial)

## Follow-up: pinned model (fix 2026-12-03, paper/code mismatch item 3)

- [X] T900 Follow-up note (spec.md/plan.md left unchanged to keep the gated evidence): a pinned model id beside the newest-Opus default. `ClaudeConnector::setPinnedModel` / `selectPinnedModel` select exactly the listed, non-retired pinned id (any line) or fail with `connect.pinned_unavailable` (nothing stored, no fallback); `ConnectResult::pinned`; the commit port exposes the pin (`providers/claude/pinnedModel`, `ProviderSettings::claudePinnedModel`, AI settings field `aiClaudePinnedModel`); the connect dialog applies it; `real_validation connect --pin-model <id>` records `pinned_model` and `model_id_used`; the session audit keeps `requested_model` beside the served `model` when they differ. Default (no pin) unchanged. Tests: core.claude_connect, core.provider_ops, test_provider_settings::roundTripAndInvalidValues, test_real_validation_connect::connectHonoursPinnedModel; red log .autonomy/evidence/MG-587/fix-provider-policy-red.log
