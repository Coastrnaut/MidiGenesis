# MG-547 /speckit-analyze report (2026-12-01)

| ID | Category | Severity | Location | Summary | Recommendation |
|----|----------|----------|----------|---------|----------------|
| F1 | Inconsistency | MEDIUM | quickstart.md, tasks.md T011/T015 | quickstart filters `provider.*ui_thread` but the transport guard test is planned inside `test_async_jobs` | Use `core.jobs|test_async_jobs` in quickstart (fixed during implement) |
| U1 | Underspecification | MEDIUM | contracts/job-scheduler.md | done callback for jobs cancelled before start runs on the cancelling thread (the UI thread for JobManager); the GUI must not assume a worker thread | JobManager posts every done through a queued call regardless of thread (T007/T009) |
| C1 | Coverage | LOW | spec SC-003/SC-004 | measurements have no pass threshold beyond the 100 ms reference | Accepted: NFR-002 says report measured values, miss reported as miss; sanity bound 5 s against hangs only |
| A1 | Ambiguity | LOW | spec FR-008 | "generation entry points" only names composeSong | Accepted for this feature; audit table in the research note lists other GUI generation call sites |

Coverage: FR-001..FR-009 and SC-001..SC-005 each map to >=1 task (FR-001/002/003/004 -> T003/T005; FR-005 -> T006-T009; FR-006 -> T003/T005/T012; FR-007 -> T011/T012; FR-008 -> T012/T013; FR-009 -> T013; SC-* -> T003/T006/T008/T011/T013). 9/9 FR, 5/5 SC (100%).
Constitution: no conflict (core Qt-free, test-first with red phase, honest measurements, no network).
Metrics: 9 FR, 5 SC, 16 tasks, coverage 100%, ambiguities 1, duplications 0, critical 0. No HIGH/CRITICAL issue; proceed to implement.
