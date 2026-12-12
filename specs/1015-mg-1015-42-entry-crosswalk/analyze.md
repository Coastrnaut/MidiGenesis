# Specification Analysis Report: MG-1015 (42-entry crosswalk)

Run: /speckit-analyze, 2026-12-09, on spec.md, plan.md, tasks.md (with research.md, data-model.md,
contracts/crosswalk-check.md, quickstart.md) and the constitution. Findings were fixed before /speckit-implement as
the PM process requires; each row says how.

| ID | Category | Severity | Location(s) | Summary | Disposition |
|----|----------|----------|-------------|---------|-------------|
| A1 | Inconsistency | MEDIUM | data-model.md kept_invariants; tasks.md T004 | The data model allows `-` in kept_invariants only for retire rows; T004 did not list that rule. | Fixed: T004 quotes the rule. |
| A2 | Inconsistency | MEDIUM | contracts/crosswalk-check.md; tasks.md T008/T009 | The contract printed the retirement answer only "after the full check passes", but T008/T009 expect the answer also when the planted row fails the check (missing row, unreachable commit). | Fixed: contract now prints the answer line in every case; exit non-zero when the check fails or the answer is refused. |
| A3 | Coverage | MEDIUM | spec.md Edge Cases (line endings); tasks.md T003 | The CRLF edge case had no planted case. | Fixed: T003 adds a CRLF copy that must pass. |
| A4 | Inconsistency | MEDIUM | tasks.md T006; plan entry MG-1085 (R8F31-AC06) | E08's recovery invariant (AC06) belongs to MG-1085 (X06), not MG-1016; T006 gave every invariant-tests row MG-1016. | Fixed: T006 gives E08 successor `MG-1016, MG-1085 (AC06 recovery)`. |
| A5 | Underspecification | LOW | tasks.md T014 | The scope command listed `out` (gitignored, meaningless in a diff) and had unclear ledger wording. | Fixed: T014 diffs the protected tracked paths and `.autonomy/ledger.json`. |
| A6 | Underspecification | LOW | tasks.md T008; spec SC-003 | The allowed case is skipped when history is unavailable, but SC-003 requires it shown. | Accepted: CI and agent slots have full history (`fetch-depth: 0`); the skip prints a note and the feature evidence records the run where it executed. |
| A7 | Ambiguity | LOW | spec SC-002 ("at least 9") vs T003 (13 cases) | Count differs. | Accepted: SC-002 is a floor; T003 plants 13 + CRLF. |

**Coverage summary**

| Requirement | Has task? | Task IDs | Notes |
|---|---|---|---|
| FR-001 | yes | T002, T006 | |
| FR-002 | yes | T002, T004, T006 | |
| FR-003 | yes | T006 | totals printed by T004 |
| FR-004 | yes | T004, T006 | |
| FR-005 | yes | T006 | |
| FR-006 | yes | T006 | |
| FR-007 | yes | T003, T004, T007 | |
| FR-008 | yes | T005 | |
| FR-009 | yes | T008, T009 | |
| FR-010 | yes | T003, T008, T007 | |
| FR-011 | yes | T010, T011 | |
| FR-012 | yes | T012 | |
| FR-013 | yes | T014 | |
| FR-014 | yes | T004, T010, T013 | CMake script + Qt-free test |
| FR-015 | yes | T003, T004 | |
| SC-001..SC-005 | yes | T007, T003, T008, T010/T012, T014 | |

**Constitution alignment**: no conflict (I CMake/C++ only; II/III offline, no provider; V tests first, mutation
run; VI approvals never invented, repository facts only; VII no private locators).

**Unmapped tasks**: none (T001 setup, T013 verification).

**Metrics**: 15 FR + 5 SC; 14 tasks; coverage 100%; ambiguity 1 (A7, accepted); duplication 0; critical 0.

**Next actions**: no CRITICAL or HIGH findings; proceed to /speckit-implement after the fixes above.
