# Specification Analysis Report: MG-1116

Read-only cross-check of spec.md, plan.md and tasks.md (2026-12-10).

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| I1 | Inconsistency | MEDIUM | spec.md Input vs Context, FR-005 | The plan entry says "8 outputs"; the spec guards the 10 paths `integrate.py` actually writes. | Keep 10 (the larger, safer set); tell research in the hand-back so the plan wording can follow in the amendment window. |
| U1 | Underspecification | MEDIUM | FR-002, T006 | When the merged `sources.md` exists but `assertionoutline.md` does not (or the reverse), the input choice is not stated. | Default: the pin fallback applies per file; record it at implement time as a wording note. |
| D1 | Dependency | LOW | Assumptions, T001 | MG-1017 is a start condition but not in ledger-append.json's predecessors. | Lead adds it as a soft predecessor on round8/integ, or keeps it a start condition. |
| C1 | Coverage | LOW | SC-002, T003 | The planted fixtures under tests/r6/paper/citations/fixtures/ are used as parity inputs; their recorded Python results must exist. | T002 records them in the same baseline step. |

**Coverage Summary**

| Requirement | Has Task? | Task IDs |
|-------------|-----------|----------|
| FR-001 | Yes | T004, T005 |
| FR-002 | Yes | T006 |
| FR-003 | Yes | T002, T007, T008 |
| FR-004 | Yes | T009 |
| FR-005 | Yes | T002, T003, T011 |
| FR-006 | Yes | T003, T010 |
| FR-007 | Yes | T008 |
| FR-008 | Yes | T009, T012 |
| FR-009 | Yes | T003 |
| FR-010 | Yes | T003, T004 |

**Constitution alignment**: no conflicts (offline, native tooling, provenance pins, evidence fixture).

**Unmapped tasks**: none (T001 and T012 are setup and polish).

**Metrics**: 10 FR, 5 SC, 12 tasks, coverage 100%, ambiguity 1, duplication 0, critical 0.

**Next actions**: no critical issues; implement may proceed once the start conditions hold. I1 and D1 go to the lead in the hand-back.
