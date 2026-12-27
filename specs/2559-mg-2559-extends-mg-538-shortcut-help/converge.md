# Outside converge: MG-2559 (editing context after a setup retry)
Date: 2026-12-24. Commit: fc642405e1 (gate 2, MG-1807 run 20261224T082002Z). Batch: batch-02 (outside reader, decision 446, dialogue A, A3; group-brief 5b).
Outcome: gaps (10)
The feature is not built: the Retry control (MG-538 as passed) runs one check of the same provider, but no code returns focus to the editor or shows "Back to editing", and the named test backlog.r8_286.ac01 is not registered. Only the unchanged provider behaviour (FR-005) is met by existing code and tests.
| Item | (a) Caller from a product entry point | (b) Gate test (labels, result) | (c) Promise texts, checked by | Gap |
|---|---|---|---|---|
| FR-001 | None. Retry click src/gui/connection_status_indicator.cpp:30 -> retry() :72-76 -> apply() :38-57; apply only hides Retry (:51-52), no focus return; no `returnTo_` anywhere in src/. | None (backlog.r8_286.ac01 not registered) | None | yes |
| FR-002 | None. No "Back to editing" text in src/; AiConnectionWiring::runCheck (src/gui/ai_connection_wiring.cpp:55 connection) has no skip or return hook. | None | "Back to editing: <context>" does not exist; not checked | yes |
| FR-003 | None. No code guards focus on the hidden Retry (Qt's own focus move is the only behaviour). | None | None | yes |
| FR-004 | Not applicable until FR-001 exists. | None | None | yes |
| FR-005 | Met by existing code: Retry -> retryRequested (connection_status_indicator.cpp:56) -> AiConnectionWiring::runCheck (ai_connection_wiring.cpp:55) checks the same provider once. | test_ai_connection_wiring (tier_gate, Passed): retryRunsOneCheckOfTheSameProvider, tests/gui/test_ai_connection_wiring.cpp:145-147 (one local check, zero Claude checks) | Retry tooltip "Nothing is resent and no other provider is used." (connection_status_indicator.cpp:28); not checked by a test | no |
| FR-006 | None. backlog.r8_286.ac01 absent from tests/qt/CMakeLists.txt and ctest-fc64-names.tsv. | None | None | yes |
| SC-001 | None | None | None | yes |
| SC-002 | None | None | None | yes |
| SC-003 | None | None | None | yes |
| SC-004 | None (no planted-fault run) | None | None | yes |
## Gaps
- FR-001: focus does not return to the editor after Retry.
- FR-002: no "Back to editing" status line or announcement.
- FR-003: no guard that focus never stays on the hidden Retry.
- FR-004: no proof that song, revision, cursor and selection stay unchanged.
- FR-006: backlog.r8_286.ac01 not registered.
- SC-001: no test of the two outcomes.
- SC-002: no count of the line.
- SC-003: no unchanged-song check.
- SC-004: no planted-fault run.
- Test: none of the feature's own tests exist in the gate.
