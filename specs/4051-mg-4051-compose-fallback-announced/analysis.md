# Specification Analysis Report: MG-4051

Read-only analysis of spec.md, plan.md and tasks.md (2026-12-22).

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| U1 | Underspecification | LOW | spec.md US1 scenario 2 | The rejected-plan case (text that is not a plan) has no task of its own; it takes the same note path as a refusal (structured.cpp, `p` failed) | Accept: the overloaded refusal covers the shared path; a second slot is optional |
| I1 | Inconsistency | LOW | data-model.md vs tasks T002 | The Claude note adds the kind after the code; existing readers check only the code and "algorithmic fallback" (test_streaming_studio.cpp:139 "provider.stream_idle", test_structured.cpp:478, mg2570_no_resend_check.cpp:101) | No change: both substrings stay |
| A1 | Ambiguity | LOW | spec.md FR-001 | "names the failure": code for Claude, message for the local route (it has no code in its note) | Accepted in data-model; both are what the route knows |

**Coverage table (FR/SC/AC → where met):**

| Key | Has task? | Task IDs | Met by (file or test) |
|-----|-----------|----------|------------------------|
| FR-001 notice with failure, count, offline, nothing sent again | yes | T002-T005 | src/gui/mainwindow.cpp `announcePlanFallback`; backlog.mg4051.ac01_* |
| FR-002 status bar names offline making | yes | T004-T005 | same function's return; ac01 assert "made offline" |
| FR-003 Claude note names code, kind, not resent | yes | T002 | src/ai/provider/structured.cpp `planWithStructuredFallback` |
| FR-004 no resend, one request | yes | T006, T008 | ac01 tests count adapter sends == 1 |
| FR-005 every writer listed | yes | T001 | research.md R2 (mainwindow.cpp:1771, :1842 only) |
| FR-006 person's-way test + planted fault | yes | T006-T011 | tests/gui/test_mg4051_compose_fallback_announced.cpp; T011 |
| SC-001 | yes | T006, T008 | ac01_claude_failure_announced, ac01_local_failure_announced |
| SC-002 | yes | T006, T008 | same, adapter send count |
| SC-003 | yes | T007 | ac02_no_notice_on_success |
| AC-1 (ledger) | yes | T002-T008, T011 | as FR-001/002/004 |
| AC-2 (ledger) | yes | T001, T004 | research R2; the one function reads both routes' notes |

**Constitution alignment**: no issue. The src/ai change is text only (Qt-free core); the offline fallback becomes announced; no resend is added.

**Unmapped tasks**: none (T010 keeps readers; T012 is the build and run).

**Metrics**: requirements 6 FR + 3 SC + 2 AC; tasks 12; coverage 100%; ambiguity 1; duplication 0; critical 0.

**Next actions**: no critical issue; proceed to /speckit-implement.
