# Tasks: MG-487 Payload inspector

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/payload-binding.md, quickstart.md
**Tests**: required (constitution V). Record a red-phase log before implementation.

## Phase 1: Setup

- [X] T001 Register S436 and S437 (docs/research/sources.json, docs/research/source-register.md) and write docs/round3/research/mg-487-payload-inspector.md

## Phase 2: Foundational (tests first)

- [X] T002 [P] Write tests/qt/test_payload_inspector.cpp: byte identity after approval (local and Claude, streaming), mismatch, no approval, reuse, policy-refused approval, chain preview equals the free-function preview, no secrets in the preview, rendered text or failures, digest is the 64-character lowercase hex SHA-256, ChainRecord.payloadBound
- [X] T003 [P] Write tests/gui/test_payload_inspector_dialog.cpp: dialog accessible names and object names, rendered text without secrets, toggle signal and re-render, send and cancel results; a provider studio case with the inspector seam (opt-in pref persisted; cancel = 0 sends; toggle change re-previews; send = 1 send with a matching body)
- [X] T004 Build Release and save the failing build to .autonomy/evidence/MG-487/red-phase-build.log

## Phase 3: User Story 1 - see the exact payload (P1)

- [X] T005 [US1] PayloadPreview gains url, bodySha256 ("64 lowercase hex") and streaming; the Claude preview honours `stream`; add payloadDigest and renderPayloadPreview in include/midigenesis/qt/payload.h and src/qt/payload.cpp
- [X] T006 [US1] ProviderChain::previewPayload(req) in include/midigenesis/qt/provider_factory.h and src/qt/provider_factory.cpp (the chain keeps its adapter configuration and privacy policy)

## Phase 4: User Story 2 - binding (P1)

- [X] T007 [US2] PayloadGate type (declared in netpolicy.h, see T016) and trailing `payloadGate` members in include/midigenesis/qt/llm.h (LlmEndpointConfig) and include/midigenesis/qt/claude.h (ClaudeConfig); both adapters call it immediately before guardedPostJson (src/qt/llm.cpp, src/qt/claude.cpp)
- [X] T008 [US2] PayloadApproval (approve: "payload.policy_refused" / "payload.empty"; consume: "payload.not_approved" / "payload.mismatch"; single use) in payload.h/.cpp
- [X] T009 [US2] ProviderChainOptions::payloadApproval installs the gate; ChainRecord::payloadBound (provider_factory.h/.cpp)

## Phase 5: User Story 3 - inspector and sharing toggles (P2)

- [X] T010 [US3] PayloadInspectorDialog in src/gui/payload_inspector.h and src/gui/payload_inspector.cpp (object names payloadInspectorText, payloadShareTitle, payloadShareTrackNames, payloadSend, payloadCancel; accessible names)
- [X] T011 [US3] StudioProviderPrefs::inspectPayload (persisted, default false) in include/midigenesis/qt/studioprefs.h and src/qt/studioprefs.cpp
- [X] T012 [US3] ProviderStudio: checkbox "Show the payload before sending", setPayloadInspector seam, Outcome::PayloadDeclined, and the preview → decide → re-preview → approve → send loop in src/gui/provider_studio.h and src/gui/provider_studio.cpp

## Phase 6: Polish

- [X] T013 docs/guides/provider-operations.md payload inspector section
- [X] T014 Release build, targeted ctest, core-only build and test, arch check; logs and README in .autonomy/evidence/MG-487/

## Dependencies

T001 → T002/T003 → T004 → T005 → T006 → T007 → T008 → T009 → T010 → T011 → T012 → T013 → T014.

## Parallel examples

- T002 and T003 (different test files).
- T010 (dialog) and T011 (prefs).

## Implementation strategy

MVP: US1 and US2 (exact preview and binding in the service layer). Then the UI (US3).

## Phase 7: Convergence

- [X] T015 Add a test that a budget-layer rate-limit retry after a consumed approval is refused (payload.not_approved) and only one request reaches the server, in tests/qt/test_payload_inspector.cpp per Spec Edge Cases (partial)
- [X] T016 Record in contracts/payload-binding.md that PayloadGate is declared in include/midigenesis/qt/netpolicy.h (shared by ClaudeConfig and LlmEndpointConfig) per T007 (contradicts)
