# Tasks: MG-505 Revision request

**Input**: spec.md, plan.md, data-model.md, contracts/revision-request.md, research.md, quickstart.md
**Tests**: required (constitution V; red-phase log before implementation). No real provider: scripted replies only.

## Phase 1: Setup

- [X] T001 Register `core.revision_request` in `tests/candidate_feedback.cmake`
- [X] T002 [P] Register source S893 (Wu, Terry & Cai, AI Chains, abstract) in `docs/research/*` and `docs/round3/research/research-review.md`; write `docs/round3/research/mg-505-revision-request.md`

## Phase 2: Foundational (tests first)

- [X] T003 Declare the contract in `include/midigenesis/orchestration/revision_request.h` with stubs in `src/orchestration/revision_request.cpp`
- [X] T004 Write `tests/core_standalone/revision_request_check.cpp` and `tests/gui/test_revision_request_panel.cpp` (stub panel); record the red phase in `.autonomy/evidence/MG-505/red-phase.log`

## Phase 3: User Story 1 - Typed edit as a new child (P1)

- [X] T005 [US1] Implement `previewRevisionPayload` validation, `saveRevisionRequest` ("text (1..2000 bytes)", route rules, MG-456 correction request first, then `revision.request`) and `applyOfflineRevision` (MG-456 child; refused outcomes recorded) in `src/orchestration/revision_request.cpp`

## Phase 4: User Story 2 - Request in words (P1)

- [X] T006 [US2] Implement the minimized payload (region payload, request, included annotation note / preference reasons), `beginRevisionDispatch` (consent, session gate, payload fingerprint, dispatch record first) and `finishRevisionDispatch` (open dispatch only; ingestion on the parent's music; child with provider profile/model/mock; refused / failed outcomes)

## Phase 5: User Story 3 - Nothing lost, nothing resent (P1)

- [X] T007 [US3] Implement record replay (dispatch without result = uncertain) and the acknowledgement rule for resends

## Phase 6: User Story 4 - Requests stay readable (P2)

- [X] T008 [US4] Implement `revisionRequests` / `loadRevisionRequest` and `stateText`
- [X] T009 [US4] Implement the undocked `src/gui/revision_request_panel.{h,cpp}` (text, bars, tracks, route, typed edit, provider profile, include toggles, payload preview with size and fingerprint, Save and apply / Save and send with host consent check and sender, request list, status; accessible names)

## Phase 7: Polish

- [X] T010 Capability-map rows; `python -I scripts/ux_capability_check.py`; `python -I scripts/research_check.py`
- [X] T011 Native verification (Release build; targeted ctest incl. inline correction, region instructions and candidate store regressions; core Release build and `core.revision_request`); evidence README; scoped commit

## Dependencies

Setup and foundational first; US1 -> US2 -> US3 -> US4 (one source file); panel after the core; polish last.

## Parallel opportunities

T002 parallel with T003/T004. Optional real validation (owner, not claimed): one real provider revision through the studio's provider factory.

## Implementation strategy

MVP = US1 (offline child); then provider route with its gates, durability and the panel.

## Phase 8: Convergence

- [X] T012 Run the host sender off the UI thread (QtConcurrent + QFutureWatcher) and finish the dispatch on the UI thread with a `revisionFinished` signal in `src/gui/revision_request_panel.{h,cpp}`, per plan: thread and transaction boundaries (contradicts)
- [X] T013 Exercise `resend()` in `tests/gui/test_revision_request_panel.cpp` (uncertain request: declined acknowledgement sends nothing, accepted sends once), per US3 / FR-007 (partial)
