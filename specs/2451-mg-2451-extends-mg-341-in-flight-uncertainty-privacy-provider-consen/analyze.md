# Specification Analysis Report: MG-2451

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| I1 | Inconsistency | MEDIUM | tasks T011 | The regex names `core.workspace_inflight` and a guessed connection-status name; the registered names are `core.workspace_inflight_standalone` and `core.connection_status` | Use `^(backlog\.r8_178\..*|core\.workspace_inflight_standalone|core\.connection_status)$` |
| C1 | Coverage | LOW | spec SC-005; T004 | The planted auto-resend is a test stand-in (the journal has no resend switch to plant); it proves the oracle, not a product switch | Keep; say so in the test header |
| C2 | Coverage | LOW | spec Edge Cases | "never-sent stays never sent after a reopen (no promotion)" is covered by T002 only implicitly | T002 asserts the state is still intent after both recoveries |

**Coverage**: FR-001 T002-T005; FR-002 T002-T004; FR-003 T006-T007; FR-004 T007; FR-005 T007; FR-006 T008-T009; SC-001..005
covered. 6 FR, 5 SC, 11 tasks, coverage 100%, critical 0.

**Constitution**: no issue (Qt-free, no network, no resend).

**Next Actions**: fold I1 into T011, C1 into T004, C2 into T002; proceed to implement.
