# Outside converge: MG-1331 (the pin is certified only by a reply that names it; local plan call bypass proof)

Date 2026-12-24. Commit fc642405e1. Batch batch-04 (outside converge, decision 446 A3, 5b).
Outcome: converged. Gaps: 0.

Entry points. Pinned run: studio window (src/gui/mainwindow.cpp:557, :681 setProviderFactory) -> src/qt/provider_factory.cpp:489-498 marks the
chain pinned and shares one PinStop per pinned model -> :500 RecordingProvider -> src/ai/consent/audit.cpp:492 RecordingProvider::send
(:539-546 refuse after a stop, :548-562 stop on another or no served model, :593-596 pinHeld). Audit export: CLI `studio audit export`
src/cli/studio/studio_audit.cpp:92 cmdAuditExport -> :107 exportAudit -> audit.cpp:889 `pin_status` (pinStatus audit.cpp:430).
Local plan call: CLI `studio critique run --provider local:qwen` src/cli/studio/studio_critique.cpp:156 cmdCritiqueRun -> :200-206 consent
(exit 8) -> :208 loopback rule (studio.provider.not_loopback, exit 7).

| Item | Caller from entry point | Gate test (labels tier_gate unless said) | User-facing text | Gap |
|---|---|---|---|---|
| FR-001 | no record before a reply: audit.cpp:492 records only on send | backlog.cap_0045.ac01_pin_certified_only_by_matching_reply (Passed) | - | none |
| FR-002 | audit.cpp:595 exact match and modelReported | backlog.cap_0045.ac01_pin_certified_only_by_matching_reply; core.r6_pin_model (Passed) | - | none |
| FR-010 | audit.cpp:430, :889; schema studio_audit.cpp:188 | backlog.r8_374.ac07 (held / not held / not proven) (Passed); cap_0045.ac01 (not reported) | export words held, not held, not reported, not proven (checked) | none |
| FR-003 | audit.cpp:552-562 two codes (audit.h:208-209) | core.r6_pin_model (MG-1329 block, both codes); backlog.cap_0043.ac01_apply_key_ring_connect (Passed) | "this run is pinned to <pin>; the answer did not name its model and was not kept. Nothing was sent again" (test checks it names the models) | none |
| FR-004 | audit.cpp:539-546 refused before the provider, not retryable (:439-443) | core.r6_pin_model ("a later send is refused before the provider") (Passed) | "... nothing was sent. Connect again or change the pinned model to go on" (not checked word for word) | none |
| FR-005 | PinStop lives in the factory (provider_factory.cpp:494-497), never loaded from records | backlog.cap_0045.ac01 (second fresh audit 0 records) (Passed) | - | none |
| FR-006 | unpinned branch unchanged; audit.cpp:403 old pin_held read as written | backlog.cap_0045.ac01 (old record stored back unchanged); backlog.r8_374.ac07 (Passed) | - | none |
| FR-007 | studio_critique.cpp:200-206, :208 | backlog.cap_0045.ac02_local_plan_call_loopback_bypass; core.studio_critique_local_qwen (Passed) | "no consent is recorded for ...; nothing was sent or recorded", "the local critic reaches only a loopback server ..." (codes and exits checked) | none |
| FR-008 | test-only proof (plain socket to each form) | backlog.cap_0045.ac02_local_plan_call_loopback_bypass (Passed) | - | none |
| FR-009 | planted rings, scripted mocks, loopback stand-in only | all of the above (Passed); 0 provider calls | - | none |
| SC-001 | as FR-002/FR-003 | backlog.cap_0045.ac01; core.r6_pin_model (Passed) | - | none |
| SC-002 | planted faults | backlog.cap_0045.ac01 (Passed) | - | none |
| SC-003 | as FR-007/FR-008 | backlog.cap_0045.ac02_local_plan_call_loopback_bypass (Passed) | - | none |
| SC-004 | as FR-007 | backlog.cap_0045.ac02_local_plan_call_loopback_bypass (Passed) | - | none |

Notes (not code gaps): every task box in tasks.md is still open although the code and tests exist (record keeping for the lead;
this converge ticks nothing). The pin stop messages are checked for naming the models, not word for word.
