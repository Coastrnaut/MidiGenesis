# Specification Analysis Report: MG-4048

Read-only pass over spec.md, plan.md, tasks.md, data-model.md and contracts/context-provider-seam.md (2026-12-22).

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| C1 | Coverage | MEDIUM | spec.md Edge Cases ("The first request fails ... requests 1 (not 0)"); tasks.md T007 | No task asserts the first-failure record (requests 1, outcome failed, code) | Add this case to T007 |
| U1 | Underspecification | LOW | spec.md US2/2; tasks.md T009 | A real process kill is not run; the proof is the durable state during the third send plus a reopened window sending nothing (the spec's Assumptions say so) | Keep; name it in the test output |
| I1 | Inconsistency | LOW | tasks.md T007 | "tests/core/CMakeLists.txt or the core_standalone list" leaves the registration place open | Register next to the other contextual-action core tests |
| A1 | Ambiguity | LOW | spec.md FR-004 | The dialog wording is given by content, not by exact text | Acceptable: the test checks "2 of 3" and the failure code |

**Coverage Summary Table**

| Requirement Key | Has Task? | Task IDs | Notes |
|---|---|---|---|
| FR-001 store before next send | yes | T003, T005, T009 | T009 reads the store during the third send |
| FR-002 failure / cut off / malformed stops, stored ones stay | yes | T003, T005, T008 | cut-off code `ctx.reply_cut_off` in T005 |
| FR-003 requests really sent, outcome and `failure` | yes | T002, T003, T004, T007, T008 | C1 |
| FR-004 dialog status | yes | T006, T008 | |
| FR-005 store failure sends nothing more | yes | T003, T005, T010 | |
| FR-006 nothing resent, nothing on reopen | yes | T005, T009 | |
| FR-007 AC-4 audit | yes | research.md R5, T013 | composer session run needs its own id |
| FR-008 person's-way test and planted fault | yes | T008, T011 | |
| SC-001 2 of 2 kept | yes | T007, T008 | |
| SC-002 record count = requests received | yes | T007, T008 | |
| SC-003 after a stop, all listed; 0 requests on reopen | yes | T009 | U1 |
| SC-004 store failure: exactly 1 request | yes | T010 | |
| AC-1 (ledger) | yes | T003-T008, T011 | |
| AC-2 (ledger) | yes | T009 | |
| AC-3 (ledger) | yes | T010 | |
| AC-4 (ledger) | yes | research.md R5, T013 | |

**Constitution Alignment Issues**: none. Qt-free orchestration keeps the store step (II); no resend and the provider
layers are unchanged (III); the record is honest about requests (VI).

**Unmapped Tasks**: none (T001 and T012 are setup and verification).

**Metrics**: requirements 12 (8 FR, 4 SC) plus 4 ledger ACs; tasks 13; coverage 100%; ambiguities 1; duplications 0;
critical 0.

## Next Actions

No critical issue. C1 is fixed in tasks.md (T007 gains the first-failure case) before implement; U1, I1 and A1 stay as
noted.
