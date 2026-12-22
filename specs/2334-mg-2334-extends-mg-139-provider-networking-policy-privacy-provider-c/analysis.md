# Specification Analysis Report: MG-2334

Run 2026-12-22 (spec-ahead agent) over spec.md, plan.md, tasks.md and the constitution (3.1.0).

| ID | Category | Severity | Location(s) | Summary | Recommendation / disposition |
|----|----------|----------|-------------|---------|------------------------------|
| I1 | Inconsistency | MEDIUM | spec.md FR-006, US2 scenario 3; tasks.md T011; research R4 | FR-006 required the checked address for every chain with a consent gate, while the plan and T011 apply it to local providers only (Claude chains keep their MG-171 gate unchanged). | Fixed: FR-006 and US2 scenario 3 now say "local provider". Extending it to Claude is a later id if wanted. |
| C1 | Coverage | LOW | spec.md FR-004 ("each tool round"); tasks.md T007 | Tool-round consent was named but only chat and listing were explicit in the first draft of T007. | Already covered: T007 `lanNeedsConsentEveryPolicy` includes one `runToolLoop` round. No change. |
| U1 | Underspecification | LOW | tasks.md T009 | The mapping of `net.unchecked_destination` to a failure kind was unstated in the spec. | Covered by T009 (`FailureKind::PolicyRefused`, not retryable); consistent with MG-177's no-resend rule. No change. |
| D1 | Dependency | LOW | plan.md Shared files; MG-2335 plan | netpolicy.h/.cpp are shared with MG-2335 too (new pure helpers on both sides). | Noted in this plan and in tasks.md; the MG-2335 plan names netpolicy.h as its own file; separate functions, no conflict. |

**Coverage Summary**

| Requirement | Has task? | Task IDs |
|---|---|---|
| FR-001 | yes | T002, T004, T006, T007 |
| FR-002 | yes | T005, T006, T007 |
| FR-003 | yes | T003, T006, T007 |
| FR-004 | yes | T007 |
| FR-005 | yes | T002, T008, T009, T010, T012 |
| FR-006 | yes | T011, T012 |
| FR-007 | yes | T007, T016 |
| FR-008 | yes | T007, T009 |
| FR-009 | yes | T007, T012 |
| SC-001..SC-005 | yes | T007, T012, T016, T013 |

**Constitution alignment**: no issue (only a constant in mg_core; consent stays required; no resend, no switch; no
outbound connection in tests).

**Unmapped tasks**: none (T001 RESUME, T014/T015 registration and governance).

**Metrics**: 9 functional requirements, 5 success criteria, 16 tasks, coverage 100%, ambiguity 0, duplication 0,
critical 0.

**Next action**: ready for `/speckit-implement` by a build agent (not run here).
