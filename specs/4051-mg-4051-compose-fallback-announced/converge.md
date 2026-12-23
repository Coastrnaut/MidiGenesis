# Converge: MG-4051 (speckit-converge, 2026-12-22, after batch P's targeted run on d6683734a2; P's gate fb5dd0b012 still running)

Outcome: one task appended (T013, Phase 6). Checked 6 FR, 3 SC, 3 acceptance scenarios (US1 AC1-2, US2 AC1), 4 edge
cases, the plan's touch-points and constitution I-VII. Judged by reading the code at fb5dd0b012; no script. Gate evidence:
the lead's report for fb5dd0b012 (backlog.mg4051.ac01_claude_failure_announced, ac01_local_failure_announced and
ac02_no_notice_on_success pass; MG_PLANT_MG4051 caught). Line numbers are at fb5dd0b012 (research.md R1/R2 cite the
pre-merge lines 1771/1842, now 1800/1871).

| Item | Met by (code / test) | Evidence | Gap |
|------|----------------------|----------|-----|
| FR-001 | src/gui/mainwindow.cpp:1593-1601 `announcePlanFallback` (one notice from the note), called at :1567 for a finished Compose | claudeFailureAnnounced, localFailureAnnounced: 1 notice "Compose: the AI plan failed - ..." with the code, "made offline", "nothing was sent again", "1 request(s)" (Claude) | none (the notice lives in the studio2 notice centre; the classic shell has none and shows the status line only) |
| FR-002 | mainwindow.cpp:1600 status suffix " - made offline: the AI plan failed (see notices)" | both slots: status contains "made offline: the AI plan failed" | none |
| FR-003 | src/ai/provider/structured.cpp:496-497 (code, kind, n request(s), "nothing was sent again") | claudeFailureAnnounced: "mock.timeout" and "timeout" | none |
| FR-004 | no retry on these failures (structured.cpp:480-497; src/ai/ai.cpp:354-358 with the route's own attempt limit) | `sends == 1` on both routes | none |
| FR-005 | research.md R2: the only writers are mainwindow.cpp:1800 (Claude) and :1871 (local); both read by one function | grep of planNote in src at fb5dd0b012 shows the same two writers | none |
| FR-006 | tests/gui/test_mg4051_compose_fallback_announced.cpp: studio2 window offscreen, composeWithProvider / composeWithLocalLlm, a MOCK through the real provider factory | MG_PLANT_MG4051 (no notice, only the status word) fails the two ac01 tests | none |
| SC-001 | as FR-001..003 | both ac01 slots | none |
| SC-002 | as FR-004 | `sends == 1` | none |
| SC-003 | mainwindow.cpp:1596-1597 (only "algorithmic" with a note starting "provider ") | noNoticeOnSuccess: a provider plan and "no provider configured" give 0 notices | none |
| US1 AC1 | as FR-001..004 | claudeFailureAnnounced (timeout; the same path as overloaded) | none |
| US1 AC2 | structured.cpp:496 writes the same note for a rejected (not-a-plan) answer | no test gives Claude a reply that is not a plan | **partial** (T013) |
| US2 AC1 | ai.cpp:357-358 note; the same announce function | localFailureAnnounced (overloaded) | none |
| Edge: cancel | structured.cpp:491-493 "cancelled" (no "provider " prefix, and the job is not done) | by reading | none |
| Edge: no provider, success | as SC-003 | noNoticeOnSuccess | none |
| Constitution II (no silent fallback, no resend) | the fallback is announced; nothing is sent again | as FR-001, FR-004 | none |

Round 2 evidence (2026-12-23, slot 7): the planted fault again, one plant build of 2026-12-23 in slot 7 (patch C:/GIT/MidiGenesis-tmp/spec-handover/slot7-plants-r7-all.patch; results and logs in C:/GIT/MidiGenesis-tmp/spec-handover/slot7-plants-r7-run/plants.txt and plants-<switch>.log; the sources were restored and `git grep MG_PLANT_ -- src include` finds nothing): MG_PLANT_MG4051 fails 5 of the 6 backlog.mg4051 tests (claude_failure_announced, local_failure_announced, claude_not_a_plan_announced, claude_refused_locally_not_counted, local_refused_locally_not_counted); ac02_no_notice_on_success passes under it, as it should. Outcome unchanged: converged.
