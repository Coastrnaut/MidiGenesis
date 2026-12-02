---

description: "Task list for MG-589 Local model auto-detect"
---

# Tasks: MG-589 Local model auto-detect

**Input**: Design documents from `specs/589-mg-589-local-model-auto-detect/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/local-detect.md
**Tests**: test-first (constitution V): the QtTest suite is written and recorded red before implementation.

## Phase 1: Setup

- [X] T001 Declare the contract (types, seams, functions, `LocalDetectService`) in include/midigenesis/qt/local_detect.h with stub definitions in src/qt/local_detect.cpp so the suite compiles
- [X] T002 Write tests/qt/test_local_detect.cpp (scripted loopback servers labelled mock, random ports only, never port 1234) and record the red run in .autonomy/evidence/MG-589/red-phase.log

## Phase 2: Foundational

- [X] T003 Implement `probeAllowed` (PlainLaunch never; AiSettingsOpened always; AiAccepted only when the gate is set and true) and `detectPorts` ("{1234, configured loopback port}", each port at most once, non-loopback endpoints ignored) in src/qt/local_detect.cpp
- [X] T004 Implement the parsers `parseNativeV1Models` (models[], type llm/embedding/decision, loaded_instances[].config.context_length, capabilities.trained_for_tool_use), `parseNativeV0Models` (data[] with state; loaded_context_length when present) and `parseCompatibleModels` (data[].id, loaded unknown) with "values outside 1..kMaxLocalContextTokens read as 0" and ids "trimmed, at most 256 chars" in src/qt/local_detect.cpp

## Phase 3: User Story 1 - Loaded model offered with its real context (P1)

**Independent test**: owner-shaped fixture (qwen/qwen3.8-27b, 66048 tokens, plus an embedding model) yields one offer with context 66048.

- [X] T005 [US1] Implement `interimDeriveLocalParameters` (output = context/4 clamped 1024..16384, below context; 2048 when unknown; timeout 300 s; tools from the server flag) and `chooseOffer` (first loaded chat model; compatible fallback only with exactly one chat model) in src/qt/local_detect.cpp
- [X] T006 [US1] Implement `detectLocalModels` (gate, consent, cancel, per-port endpoint order v1 → v0 → /v1/models, 1500 ms timeout, local-only guarded GET, 512 KiB cap, token header and redaction, state aggregation) in src/qt/local_detect.cpp
- [X] T007 [US1] Implement `applyLocalOffer` (provider local-compatible, model, endpoint, output limit, context, timeout, tool flags; Claude settings, key file and account untouched) in src/qt/local_detect.cpp
- [X] T008 [US1] Implement `LocalDetectService` (QtConcurrent run, `finished` signal on the GUI thread, `cancel`, one run at a time) in src/qt/local_detect.cpp

## Phase 4: User Story 2 - Nothing probed before acceptance (P1)

- [X] T009 [US2] Cover plain launch, unset gate and gate false with zero server connections, and AI settings opened probing, in tests/qt/test_local_detect.cpp

## Phase 5: User Story 3 - Clear states (P2)

- [X] T010 [US3] Cover no server (unused port), token required (401) with redaction, no chat model, malformed answer, consent required under the "require" policy, cancellation and the configured-port probe in tests/qt/test_local_detect.cpp

## Phase 6: Polish

- [X] T011 [P] Add the auto-detect paragraph to the LM Studio section of docs/guides/provider-operations.md
- [X] T012 [P] Add S1040/S1041 to docs/research/sources.json and docs/research/source-register.md and write docs/round3/research/mg-589-local-model-auto-detect.md; run `python -I scripts/research_check.py`
- [X] T013 Build Release and core Release (-j 6), run `ctest -R "^test_local_detect$"` and the existing provider suites (test_local_compatible, test_provider_factory), save logs in .autonomy/evidence/MG-589/

## Optional real validation (owner, not automated)

- With LM Studio running a loaded model, open AI settings (MG-591) and detect; compare the offer with LM Studio's
  displayed loaded context length. Not run by the agent (the host's LM Studio is busy and must not be contacted).

## Dependencies

T001 → T002 (red) → T003/T004 → T005..T008 → T009/T010 → T011..T013. US2 and US3 depend on T006.

## Parallel opportunities

T011 and T012 touch only documentation and can run alongside T013.

## Implementation strategy

MVP = US1 + US2 (both P1); US3 states are part of the same function and are covered in the same suite.

## Requirement → test map

| Requirement | Test slot(s) in tests/qt/test_local_detect.cpp |
|---|---|
| FR-001 | detectPortsRule, everyRequestIsLoopback |
| FR-002 | plainLaunchMakesNoConnection, settingsOpenedProbes |
| FR-003 | noServerIsTypedAndBounded |
| FR-004 | ownerQwenV1, ownerQwenV0Fallback, compatibleFallback |
| FR-005 | embeddingsNeverOffered |
| FR-006 | interimDerivationValidates, injectedDeriverUsed |
| FR-007 | applyOfferSetsOnlyLocalFields |
| FR-008 | each state slot |
| FR-009 | (no persistence API; reviewed) |
| FR-010 | cancelledBeforeRequest, serviceRunsOffThread |
| FR-011 | tokenRequiredIsRedacted |
