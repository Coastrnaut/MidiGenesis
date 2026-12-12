# Specification Analysis Report: MG-1083f

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| U1 | Underspecification | LOW | spec.md FR-002 | The conversion branch has no task; research R1-R3 find no non-retained subject. | T002 states it per site; converge adds a port task only if one appears. |
| C1 | Coverage | LOW | spec.md FR-005 | A prohibition with no positive task. | T005 reviews the diff (no registration, deviation, frozen, pinned file or citations.py change). |
| D1 | Dependency | LOW | research.md R2 | The residual's retirement depends on slice MG-1083c (oracle_evidence.py) and MG-1084 (evidence.py). | Named as an open item in the record. |

**Coverage Summary**

| Requirement | Has Task? | Task IDs |
|---|---|---|
| FR-001 | yes | T001, T002 |
| FR-002 | yes | T002 |
| FR-003 | yes | T003 |
| FR-004 | yes | T004, T005 |
| FR-005 | yes | T005 |
| SC-001..004 | yes | T002, T003, T002, T005 |

**Constitution Alignment Issues:** none. **Unmapped Tasks:** none.

**Metrics:** 5 FR + 4 SC; 5 tasks; coverage 100%; ambiguities 0; duplications 0; critical 0.

**Next actions:** proceed to /speckit-implement.
