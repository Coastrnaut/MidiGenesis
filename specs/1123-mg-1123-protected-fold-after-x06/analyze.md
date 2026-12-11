# Specification Analysis Report: MG-1123

Read-only cross-check of spec.md, plan.md and tasks.md (2026-12-10).

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| S1 | Size | MEDIUM | plan Complexity, T001-T017 | Tools plus legal moves plus owner-paced waves exceed the 3 h rule. | Split at allocation: tools and legal moves (T001-T010) as one id; waves (T011-T016) recorded under this id. |
| L1 | Legal | MEDIUM | FR-006, T007 | Removing `docs/licenses/texts/` changes what installs on runners without their own copies only if extraction is wrong; the configure-time sha256 check is the guard. | Keep `packaging.licence_files` in the batch gate on all three platforms. |
| I1 | Inconsistency | LOW | plan Project Structure vs T009 | `licence_texts.cpp` appears in tasks, not in the plan's file list. | Add at implement (plan is not edited after the gate). |
| C1 | Count | LOW | Context "205", T011 | The 205 rows come from record 1; registration exclusions and stayed paths make the folded count smaller. | T017 reports folded, stayed and remaining per rule; no fixed 205 assertion. |
| P1 | Placement | LOW | T011 `waves/` under the spec folder | Wave lists inside specs/ add files after the gate of this spec. | Keep wave lists in the implement notes or a tests fixture if the spec folder is gated first (never edit gated specs). |

**Coverage Summary**

| Requirement | Has Task? | Task IDs |
|-------------|-----------|----------|
| FR-001 | Yes | T001, Dependencies |
| FR-002 | Yes | T003, T005 |
| FR-003 | Yes | T013, T015 |
| FR-004 | Yes | T004, T012 |
| FR-005 | Yes | T011, T014 |
| FR-006 | Yes | T006, T007, T009 |
| FR-007 | Yes | T009 |
| FR-008 | Yes | T008, T010 |
| FR-009 | Yes | T016 |
| FR-010 | Yes | T016 |
| FR-011 | Yes | T013 |
| FR-012 | Yes | T004, T011 |
| FR-013 | Yes | T002 |
| FR-014 | Yes | T003 |
| FR-015 | Yes | T014 |

**Constitution alignment**: no conflicts; MIT licence preserved; checks in C++; no automatic downloads.

**Unmapped tasks**: none.

**Metrics**: 15 FR, 6 SC, 17 tasks, coverage 100%, ambiguity 0, duplication 0, critical 0.

**Next actions**: no critical issues; S1 and P1 for the lead at allocation.
