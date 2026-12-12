# Specification Analysis Report: MG-1004

Run of `/speckit-analyze` on spec.md, plan.md and tasks.md (2026-12-09). Constitution 2.3.0 loaded.

| ID | Category | Severity | Location(s) | Summary | Recommendation | Disposition |
|----|----------|----------|-------------|---------|----------------|-------------|
| U1 | Underspecification | MEDIUM | tasks.md T008, spec FR-005 | The driver reads the repository's real oracle list from the build tree; the behaviour when that list is absent (oracles not configured) is not stated, so a missing list could read as clean. | State that a missing real list fails the driver (never a pass). | Fixed in tasks.md T008. |
| U2 | Underspecification | LOW | tasks.md T008 | cmake/OracleIndependence.cmake needs `-DROOT`; for the disposable project the root must be the repository so `src/` includes are recognised. | Name ROOT = repository in T008. | Fixed in tasks.md T008. |
| C1 | Coverage | LOW | spec FR-010 | Read-only/offline constraint has no dedicated task. | Covered by construction (no process start or network in mg_repo_check; drivers write only under the build tree); reviewed at converge. | Accepted. |
| C2 | Coverage | LOW | tasks.md T015 | The ordering record is a lead action at record time, not agent work. | Keep as a reminder; the agent reports it. | Accepted. |
| A1 | Ambiguity | LOW | spec SC-001 | "318 at specification time" will drift as other branches add tests. | The check counts the live list; 318 is the count at writing. | Accepted (wording already says "at specification time"). |

**Coverage summary**

| Requirement | Has task? | Tasks |
|-------------|-----------|-------|
| FR-001 | yes | T004, T005 |
| FR-002 | yes | T002, T004 |
| FR-003 | yes | T003 |
| FR-004 | yes | T002, T006 |
| FR-005 | yes | T007, T008 |
| FR-006 | yes | T009, T010 |
| FR-007 | yes | T011, T012 |
| FR-008 | yes | T013 |
| FR-009 | yes (boundary; no task retires anything) | T005 |
| FR-010 | by construction | T004, T010 |
| FR-011 | yes | T013, T014 |
| SC-001..SC-005 | yes | T004-T014 |

**Constitution alignment**: no conflicts (C++/CMake tooling, Qt-free core untouched, offline, honesty and parity
records planned in T013).

**Unmapped tasks**: none (T001 setup, T015 bookkeeping).

**Metrics**: 11 FR + 5 SC; 15 tasks; coverage 100%; ambiguity 1; duplication 0; critical 0.

**Next actions**: no CRITICAL or HIGH; proceed to `/speckit-implement` after the U1/U2 task wording fixes.
