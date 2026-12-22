# Specification Analysis Report: MG-2454

Run: speckit-analyze, 2026-12-22, over spec.md, plan.md, tasks.md (read-only pass; remediation applied in the next commit).

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| C1 | Coverage | MEDIUM | spec FR-005, tasks T010 | FR-005 covers paused and pausing sessions; T010 tests only a paused one | Add a pausing-session resume to T010 |
| C2 | Coverage | MEDIUM | spec FR-007, Edge Cases, T010 | Refusal "not the person" and "closed" are in FR-007 but T010 lists only read-only and running | Add both refusals to T010 |
| U1 | Underspecification | LOW | spec FR-006, data-model Rules | After a failed post-resume checkpoint the session is already marked resumed and tasks requeued (MG-370 order); the spec does not say what the person sees then | State in FR-006 that the next scan reports the session as before (dirty or interrupted from durable markers) and nothing is sent |
| C3 | Coverage | LOW | spec FR-008, T005 | Replay of stored workspaces is covered only by "existing tests pass" (T011) | Add to T005 a workspace written by the MG-346 check's helper without new fields, scanned unchanged apart from the new values |

**Coverage summary**

| Requirement | Has task? | Task IDs |
|-------------|-----------|----------|
| FR-001..003 | yes | T003, T004, T005 |
| FR-004, FR-011 | yes | T003, T006, T007 |
| FR-005..007 | yes | T008, T009, T010 |
| FR-008 | yes | T005 (after C3), T011 |
| FR-009 | yes | T001, T002, T005, T007, T010 |
| FR-010 | yes | T012 |
| SC-001..005 | yes | T005, T007, T010, T011 |

**Constitution alignment**: no issues (Qt-free core, offline tests, no metric rows, one workspace service).

**Unmapped tasks**: none.

**Metrics**: 11 FR, 5 SC, 12 tasks, coverage 100%, ambiguities 0, duplications 0, CRITICAL 0, HIGH 0.

**Next actions**: apply C1, C2, U1, C3 (done in the remediation commit); then implement in a build slot.

## Remediation (applied)

- C1, C2: T010 extended (pausing session; closed and not-the-person refusals).
- U1: FR-006 states the state after a failed checkpoint.
- C3: T005 scans a workspace written without MG-2454 values.
