# Tasks: Present a cut-off revision answer with its reason and a Retry that sends only on the click (MG-1299)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/length-stop-retry.md

**Test regex (targeted run)**: `^(backlog\.cap_0013\.ac01_length_stop_retry_on_click|core\.revision_request|backlog\.cap_0011\.ac01_revise_failed_proposal_no_dispatch|backlog\.cap_0007\.ac01_length_stop_reasoning_breakdown)$`

Scripted counting mock only; no provider is contacted. Shared file with MG-1297: src/orchestration/revision_request.cpp
(do not change `reviseFailedRevision`).

## Phase 1: Setup

- [X] T001 (waived by the lead 2026-12-25, reversible: no RESUME.md was written, and no other task needs the file) Write RESUME.md (stage, open tasks) in specs/1299-mg-1299-privacy-provider-proposal-review-musician-present/RESUME.md (left open, 2026-12-24: no RESUME.md was written; T012 removes it in any case)

## Phase 2: Foundational

- [X] T002 (2026-12-24, group-logs/g4/test-all-1.log) In include/midigenesis/orchestration/revision_request.h add `kMaxRevisionRetries = 3`, `kMaxRevisionReasonBytes = 500`, view fields `reason`, `stopReason`, `outputTokens`, `reasoningTokens` (std::optional<std::int64_t>), `retries`, `retryAvailable()` ("state failed && route provider && retries < 3"), and the declarations of `finishRevisionDispatchFailed` and `beginRevisionRetry` with the contract comments of contracts/length-stop-retry.md
- [X] T003 (2026-12-24, test-all-1.log) In src/orchestration/revision_request.cpp `readAll`: read optional `reason` and `stop` {stop_reason, output_tokens, reasoning_tokens} from results and count dispatches carrying `retryOf` into `retries`; absent members leave the fields empty (old route); keep the latest result event id per request for `retryOf`

## Phase 3: User Story 1 - see why the answer was cut off (P1)

**Independent test**: `backlog.cap_0013.ac01_length_stop_retry_on_click` (reason part)

- [X] T004 (2026-12-24, test-all-1.log) [US1] `finishRevisionDispatchFailed` in src/orchestration/revision_request.cpp: refuse `orch.revision.reply` when `normalized.ok`; otherwise `recordResult` "failed" with code `normalized.failure.code`, `reason` = `text::cutBetweenLetters(ai::redactText(normalized.failure.message, ai::PrivacyPolicy{}), 500)` ("<= 500 bytes"), `stop` = {stop_reason: `ai::stopReasonName(normalized.stopReason)`, output_tokens: `usage.outputTokens`, reasoning_tokens only when `usage.reasoningReported`}; extend `recordResult` with optional extra members (callers that pass none write identical JSON)
- [X] T005 (2026-12-24, test-all-1.log) [US1] `stateText()` in src/orchestration/revision_request.cpp: with a reason "The request failed (<code>): <reason>. Retry sends it again only when you choose."; without one the MG-505 text unchanged
- [X] T006 (2026-12-24, test-all-1.log) [US1] In tests/core_standalone/length_stop_retry_check.cpp: MG-505 guided-session fixture (as tests/core_standalone/revise_failed_request_check.cpp), a counting scripted mock returning `StructuredResponse{ok, MaxTokens, "length", text "", usage{reported, out 8192, reasoning 8128, reasoningReported}}` passed through `ai::normalizeResponse`; after one send and `finishRevisionDispatchFailed`: state failed, code `response.truncated`, reason contains "8128 of the 8192 output tokens were reasoning tokens" and "raise the output limit", `ai::adviseFailure` title "Answer cut off", `retryAvailable()`; the no-breakdown case says "did not report" and asserts no cause; a length stop that returned answer text is not turned into this failure by `normalizeResponse` (edge case); a reopened service (new WorkspaceService on the same store) reads the same view with 0 added calls

## Phase 4: User Story 2 - zero sends until the click, one after (P1)

**Independent test**: `backlog.cap_0013.ac01_length_stop_retry_on_click` (send-count part)

- [X] T007 (2026-12-24, test-all-1.log) [US2] `beginRevisionRetry` in src/orchestration/revision_request.cpp: person only (`orch.revision.not_permitted`), read-only refused, `orch.revision.unknown`, `orch.revision.route` (offline), `orch.revision.not_failed` (state != failed), `orch.revision.retry_limit` (retries >= 3), `orch.revision.consent`, `sessionAllows`, payload hash check (`orch.revision.payload`); appends `revision.dispatch` with `retryOf` = the failed result event id and `rerun` false before returning the `RevisionDispatch`
- [X] T008 (2026-12-24, test-all-1.log) [US2] In tests/core_standalone/length_stop_retry_check.cpp: assert `ai::decideRetry(ai::resilientRetryPolicy(), failure, 0, w).retry == false` for w in {0, 1000, 60000}; advance a scripted clock past 60 s and reopen: the mock's call count and the count of `revision.dispatch` events (read directly from the store) are unchanged; then `beginRevisionRetry` with consent + one mock send: each count +1, the dispatch carries `retryOf`, the payload equals the saved one and the returned `RevisionDispatch` has the same role, profile, model and mock flag as the first send (so the host routes it through the same consent, budget and audit path, FR-009); refusals (no consent, agent, stored/refused/saved/uncertain requests, 4th retry, payload changed, paused session, read-only) each add 0 calls and 0 dispatches

## Phase 5: User Story 3 - the delayed automatic retry plant (P1)

- [X] T009 (2026-12-24, test-all-1.log) [US3] In tests/core_standalone/length_stop_retry_check.cpp, a planted host loop that on a LimitExceeded failure waits `ai::backoffDelayMs(policy, 0)` on the scripted clock and calls `beginRevisionRetry` + send without a click; before any click the independent counter shows 2 calls; assert it (print "plant detected"); the check fails if the plant is not seen

## Phase 6: Polish

- [X] T010 (2026-12-24, test-all-1.log; tests/privacy_provider.cmake:338, core-step-dropped-tests.tsv:143) Register `backlog.cap_0013.ac01_length_stop_retry_on_click` (program `length_stop_retry_check`, PASS_REGULAR_EXPRESSION "length_stop_retry_check: OK", TIMEOUT 300) in tests/privacy_provider.cmake; add a row to tests/governance/gate_core_step/core-step-dropped-tests.tsv if the core filter drops it
- [X] T011 (2026-12-24, test-all-1.log: core.revision_request, backlog.cap_0011.ac01 also pass) Old-route case in tests/core_standalone/length_stop_retry_check.cpp: a `revision.result` written without `reason`/`stop` (as by `finishRevisionDispatch`) reads back with the same state, code, dispatch count and MG-505 state text (SC-005); `core.revision_request` and MG-1297's check pass unchanged
- [X] T012 (2026-12-24, build-4.log, test-all-1.log; Results in plan.md; no RESUME.md existed) Build mg_core_tests, run the test regex above, fill a Results note in specs/1299-mg-1299-privacy-provider-proposal-review-musician-present/plan.md, delete RESUME.md

## Dependencies

T002 → T003 → T004 → T005 → T006; T003 → T007 → T008 → T009; T011 after T004; T010, T012 last.
All checks are in one test file (sequential); T004 and T007 are separate functions in one source file (sequential).

## Strategy

MVP: US1 + US2 (reason stored and presented; Retry only on click). US3 is the plant. GUI split: the revision request
panel (src/gui/revision_request_panel.cpp) "Answer cut off" heading, reason and Retry button need a new id in the
studio window slot.

## Gate 4c review (2026-12-25)

- T001 open: RESUME.md was never written (no commit adds it); T012 deletes it at the end, so the end state matches, but the task itself was not done. The lead waived it later the same day.
