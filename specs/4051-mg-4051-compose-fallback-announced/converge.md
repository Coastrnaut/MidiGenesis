# Outside converge: MG-4051

- Date: 2026-12-24
- Commit: 8d6b3e0d23
- Batch: groups-1378-g1 (decision 446, dialogue A, A3; group-brief 5b)
- Reader: outside converge sub-reader (built none of this feature)
- Outcome: **converged**

Entry point: studio Compose (src/gui/mainwindow.cpp:2162-2163) -> composeWithProvider (:2208) or composeWithLocalLlm
(:2322) -> planNote written at :2305 (Claude) and :2386 (local) from structured.cpp:528 / ai.cpp:359 -> job finish
handler (:1720) -> announcePlanFallback (:1814) posts the notice and returns the status-bar suffix.

| Item | (a) caller from a product entry point | (b) registered gate test (labels, result) | (c) promise text, checked? | Verdict |
|---|---|---|---|---|
| FR-001 one notice naming failure, requests, offline, nothing resent | mainwindow.cpp:2162 -> :1720 -> :1814-1820 | backlog.mg4051.ac01_claude_failure_announced, ac01_local_failure_announced, ac01_claude_not_a_plan_announced (tier_gate, Passed) | "Compose: the AI plan failed - ... The song was made offline with the algorithmic planner." / "nothing was sent again": checked by substring | met |
| FR-002 status bar names offline making | mainwindow.cpp:1821 suffix | same tests (Passed) | " - made offline: the AI plan failed (see notices)"; "made offline" checked | met |
| FR-003 Claude reason names code, kind, not resent | structured.cpp:528 | ac01_claude_failure_announced (Passed); test_structured (existing) | code and "nothing was sent again" checked | met |
| FR-004 no resend; repair retry counted | structured.cpp / ai.cpp attempts counts | ac01_* (1 adapter send asserted), ac01_*_refused_locally_not_counted (Passed) | n/a | met |
| FR-005 every planNote writer listed and announced the same | writers mainwindow.cpp:2305, :2386, both read by :1814 | as above | n/a | met (research.md R2 cites old lines :1771/:1842; same two writers, line drift only) |
| FR-006 test the person's way, planted fault caught | MainWindow offscreen, MOCK behind providerFactory | test_mg4051_compose_fallback_announced (tier_gate, Passed); plant logs group-logs/g1/plant-4051-only-status-word.log | n/a | met |
| SC-001 | as FR-001/002 | ac01_* (Passed) | | met |
| SC-002 exactly 1 request | as FR-004 | ac01_* (Passed) | | met |
| SC-003 0 notices on success / no provider | :1818 "provider " prefix test | backlog.mg4051.ac02_no_notice_on_success (Passed) | | met |

Gaps: 0. tasks.md unchanged.
