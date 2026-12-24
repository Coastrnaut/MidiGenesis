# Implementation Plan: Present a cut-off revision answer with its reason and a Retry that sends only on the click (MG-1299)

**Branch**: `feat/spec-ahead-1` (spec ahead; a build agent implements later) | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

MG-505 revision requests (include/midigenesis/orchestration/revision_request.h, src/orchestration/revision_request.cpp)
fold their events in order in `readAll`: a `revision.dispatch` sets the state to uncertain, a `revision.result` sets
stored/refused/failed and keeps only `code` (`recordResult`). `finishRevisionDispatch` stores a failed reply as
`reply.error().code` and drops the message; `beginRevisionDispatch` refuses every request that has an outcome
(`orch.revision.done`). This feature:

1. adds `finishRevisionDispatchFailed(song, ids, dispatch, const ai::StructuredResponse& normalized, at)`, which records
   the failed result with the code, a `reason` (the product's failure message after `ai::redactText` with the default
   policy, cut to 500 bytes between letters) and `stop` facts (stop reason name, output tokens, reasoning tokens when
   `usage.reasoningReported`); the length-stop message itself comes from `ai::normalizeResponse` (MG-178/MG-1293,
   src/ai/provider/resilience.cpp:157);
2. adds `beginRevisionRetry(song, ids, requestId, consentConfirmed, actor, at)`, a person-only send of a failed provider
   request: same checks as `beginRevisionDispatch` (consent, session, payload hash) plus the retry limit 3, recording a
   `revision.dispatch` with `retryOf` (the failed result's event id) before returning the work; `readAll` already turns
   a dispatch after a result into an open send, so `finishRevisionDispatch`/`finishRevisionDispatchFailed` close it;
3. extends `RevisionRequestView` with `reason`, `stopReason`, `outputTokens`, `reasoningTokens`, `retries` and
   `retryAvailable()` (failed, provider route, retries < 3), read from records only.

Nothing in the core schedules or resends; the no-automatic-retry property is proven at the real resend decision
(`ai::decideRetry` with `resilientRetryPolicy()` refuses `response.truncated`, kind LimitExceeded, at any waited time)
and by an independent counter in the check. The Retry button and reason text in the studio window are a GUI split.

## Technical Context

**Language/Version**: C++20 (MSVC primary; GCC/Clang dev builds)
**Primary Dependencies**: mg_core orchestration (`revision_request`), ai (`provider.h` StructuredResponse/TokenUsage,
`resilience.h` normalizeResponse/decideRetry/adviseFailure/resilientRetryPolicy, `privacy.h` redactText),
`core/text.h` (`cutBetweenLetters`)
**Storage**: workspace event log; optional new JSON members on `mg.revision.result/1` (`reason`, `stop`) and
`mg.revision.dispatch/1` (`retryOf`); schema literals unchanged because the members are optional and absent members
read as before
**Testing**: new program `length_stop_retry_check` (tests/core_standalone/) registered in tests/privacy_provider.cmake
as `backlog.cap_0013.ac01_length_stop_retry_on_click`; regression: `core.revision_request`
(tests/candidate_feedback.cmake:39), `backlog.cap_0011.ac01_revise_failed_proposal_no_dispatch` (MG-1297,
tests/core/CMakeLists.txt:2062), `backlog.cap_0007.ac01_length_stop_reasoning_breakdown` (MG-1293)
**Target Platform**: Windows x64 of record; Linux/macOS dev builds
**Project Type**: desktop app with a Qt-free core
**Performance Goals**: N/A
**Constraints**: Qt-free and network-free; scripted counting mock only (mock never counts as a real model); no
automatic resend; durable record before every send; reason holds no prompt, answer, key or path
**Scale/Scope**: about 120 lines in revision_request.cpp, one test program

## Constitution Check

- II Offline core: no network; the check uses a scripted mock. PASS
- III Safe integrations: no silent resend or switch; every retry is a person's click with consent, recorded before
  the send. PASS
- VII Privacy: reason is the product's own message, redacted and capped. PASS
- Studio 2.0: save before send (dispatch record first), uncertain requests keep the acknowledgement path. PASS
- Old route: absent `reason`/`stop`/`retryOf` read as before; existing tests unchanged. PASS

Post-design re-check: PASS.

## Project Structure

### Documentation (this feature)

```text
specs/1299-mg-1299-privacy-provider-proposal-review-musician-present/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md  tasks.md
├── contracts/length-stop-retry.md
└── checklists/requirements.md, checklists/retry-on-click.md
```

### Source Code (repository root)

```text
include/midigenesis/orchestration/revision_request.h   # view fields, finishRevisionDispatchFailed, beginRevisionRetry
src/orchestration/revision_request.cpp                 # readAll (reason, stop, retries), recordResult extra members, new functions
tests/core_standalone/length_stop_retry_check.cpp      # backlog.cap_0013.ac01_length_stop_retry_on_click (with the plant)
tests/privacy_provider.cmake                           # registration
```

**Structure Decision**: extend the MG-505 module; no new module.

**Shared with**: MG-1297 (src/orchestration/revision_request.cpp and revision_request.h: it added `reviseFailedRevision`
and the `revises` field; this feature adds different functions and fields and must not change `reviseFailedRevision`;
a retried request that fails again stays revisable under MG-1297's rule). MG-1298 shares the area name only (prompt
history; no shared file). MG-1328 shares nothing with this feature.

## Verification note

FR-009 (each retry passes the same consent, budget and audit path) is carried by the host: the core returns the same
`RevisionDispatch` shape as a first send and the check asserts the fields match; the GUI split's panel sends it through
its existing `sender_` path, which the split's tests cover.

## Splits

- GUI split (studio window slot, new id needed): the revision request panel (src/gui/revision_request_panel.cpp) shows
  the "Answer cut off" heading, the stored reason and a Retry button that asks for consent (as `send` does) and calls
  `beginRevisionRetry`, and switches its failed-reply path to `finishRevisionDispatchFailed`.

## Complexity Tracking

None.

## Results

2026-12-24 (group 4 builder): mg_core_tests built at 5ae0ef074e; the test regex above passed 4 of 4
(MidiGenesis-tmp/group-logs/g4/test-all-1.log). The first run (test-partA-2.log) failed on a test assertion: "were reasoning
tokens" also matched the no-breakdown message; the assertion now names the breakdown sentence (78b9d2742b). Planted faults:
MidiGenesis-tmp/spec-handover/1299-plants-run-2026-12-24/. Not reached from the studio: no revision sender is installed and
there is no Retry button (converge.md); a host sender would be a provider path, left out.
