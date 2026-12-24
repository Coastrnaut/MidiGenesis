# Outside converge: MG-3843 (generation specialists' requests carry their role label)

Date: 2026-12-24 · Commit: fc642405e1 · Batch: batch-04 (outside converge, decision 446 A3, 5b)
Outcome: converged · Gaps: 0

Entry point (studio window action): AI song panel primary button "Approve plan and generate"
(src/gui/ai_song_flow.cpp:902, triggerPrimary :880) -> AiSongFlow::approvePlan :424 -> composer startFromPlanText :527
-> ComposerSessionService::startFromPlanText src/gui/composer_session.cpp:378 -> start :588 -> orch::Coordinator :680,
run :701 -> Coordinator::run src/orchestration/coordinator.cpp:919 -> runRole :969/:997 -> :801 runSpecialist ->
src/orchestration/specialists/specialist_stage.cpp:435, :445 (`out.provenance.role = a.role`, MG-3843) -> each
specialist's askProvider (e.g. melody_specialist.cpp:223, specialist_util.cpp:160) -> src/orchestration/roles/role.cpp:441,
:453 (`if (req.role.empty()) req.role = prov.role`, single request and every tool-loop turn). Call chain = "chain".

Tests: L = core.mg3843_specialist_role_label (tests/core_standalone/specialist_role_label_check.cpp, scripted mocks;
tier_gate; Passed); core.role_run_report and core.r6_role_request_journalled (tier_gate; Passed).

| Item | Caller from entry point | Gate test | User-facing text | Gap |
|---|---|---|---|---|
| FR-001 five specialists label every request | chain | L (label case, five roles through runSpecialist) | none (record label) | none |
| FR-002 provider record names the role | chain -> ws::PersistentBudgetProvider ledger | L (record case); core.r6_role_request_journalled | role in the song's provider ledger | none |
| FR-003 run summary attributes by label | role_run_report.cpp reads the label | L (summary case); core.role_run_report | "bass: truncated, fallback used"; checked by L | none |
| FR-004 label never sent or hashed | role.cpp:451-453 (label only) | L (requestHash equal with label cleared; offline sends nothing) | none | none |
| FR-005 planted empty label caught | n/a (check) | L (planted case, 1 unlabelled) | none | none |
| FR-006 mocks only, 0 USD | n/a | L | none | none |
| SC-001 100% labelled | chain | L | none | none |
| SC-002 a record per specialist | chain | L | none | none |
| SC-003 planted empty label 1 of 1 | n/a | L | none | none |
| SC-004 0 real calls; three tests pass | n/a | L, core.role_run_report, core.r6_role_request_journalled: all Passed | none | none |

No gaps. tasks.md unchanged.
