# Converge (first look, the group 4 builder): MG-1299

Date: 2026-12-24. Commit: 5ae0ef074e (build-4.log; tests in group-logs/g4/test-all-1.log, 87 of 87 passed). Outcome: gaps (not reached from a product entry point). The converge that counts is the
outside reader's (group brief 5b).

Code: src/orchestration/revision_request.cpp (readAll :128, :139-149; recordResult :197; stateText :278-282;
retryAvailable :286; finishRevisionDispatchFailed :493; beginRevisionRetry :511). T =
tests/core_standalone/length_stop_retry_check.cpp, registered tests/privacy_provider.cmake as
backlog.cap_0013.ac01_length_stop_retry_on_click.

Entry point: none yet. The studio's revision request panel (src/gui/revision_request_panel.cpp) sends a provider request only
through a host sender (`setSender`, revision_request_panel.h:41), and no part of the studio installs one, so the provider route
of the panel is unavailable today ("none = provider route unavailable"); the panel also has no Retry button and stores a
failed send through finishRevisionDispatch (:328), not finishRevisionDispatchFailed. Installing a sender is a live provider
path, which this group may not build (brief rule 7); it is left out and reported.

| Item | (a) Caller from a product entry point | (b) Gate test (result, log) | Gap |
|---|---|---|---|
| FR-001 reason and stop facts kept | finishRevisionDispatchFailed :493; not reached | backlog.cap_0013.ac01 pass | not reached |
| FR-002 view: failed, reason, Retry available | stateText :278, retryAvailable :286; panel list shows stateText (revision_request_panel.cpp refreshList) for stored records | backlog.cap_0013.ac01 pass | reason never stored by the product (FR-001) |
| FR-003 no automatic resend | no caller resends; ai::decideRetry refuses a length stop | backlog.cap_0013.ac01 (scripted 60 s and a reopen: 0 calls) pass | none |
| FR-004 person's Retry with consent, saved payload once | beginRevisionRetry :511; not reached (no Retry button) | backlog.cap_0013.ac01 pass | not reached |
| FR-005 refusals send nothing | beginRevisionRetry :511-530 | backlog.cap_0013.ac01 pass; plants planted-1299-retry-without-consent.patch red (B03); research R179: the payload-mismatch and cancelled-session refusals are tested since d3281ab8ab (test-r179-2.log) | not reached |
| FR-006 old records read as before | readAll: absent members leave fields empty | backlog.cap_0013.ac01 (old-route case); core.revision_request, backlog.cap_0011.ac01 pass | none |
| FR-007 reason redacted, <= 500 bytes | ai::boundedRedacted at :502 | backlog.cap_0013.ac01 pass; plant planted-1299-reason-dropped.patch red (B02b) | not reached |
| FR-009 limit 3, same consent/budget/audit path | :519 retry_limit | backlog.cap_0013.ac01 pass; plant planted-1299-no-retry-limit.patch red (B01) | not reached |
| FR-008 planted automatic retry detected | T (host loop in memory); product plant planted-1299-auto-resend-on-failure.patch (finishRevisionDispatchFailed books a resend with no click) | backlog.cap_0013.ac01 pass; the product plant is red (C01-red.log, CHECK at :127) | none |
| SC-001..SC-005 | as FR-001..FR-006 | as above | as FR-001, FR-004 |

## Gaps
- FR-001, FR-002, FR-004, FR-005, FR-007, FR-009: reached only from the test; the studio has no revision sender and no Retry
  button. Needs a host sender (a live provider path) and the panel's Retry, which an owner-approved id must carry.
