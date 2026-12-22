# Specification Analysis Report: MG-3384

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| C1 | Coverage | MEDIUM | spec.md SC-003; tasks.md T005 | SC-003 asks 100% of the MG-1408 beat-unit forms to record the unit; T005 names only the jig. | In T005 also loop over the non-quarter forms of the MG-1408 list (half note, eighth, dotted half, range). |
| U1 | Underspecification | LOW | spec.md FR-005; SC-002 | FR-005 says "every bar line", SC-002 "the first three". | Check every bar line of the song (the song is short); SC-002 stays the minimum. |
| I1 | Inconsistency | LOW | spec.md FR-006a | FR-006a is numbered out of order. | Leave as is (ids are stable once written). |

**Coverage Summary**

| Requirement | Has Task? | Task IDs |
|---|---|---|
| FR-001 | yes | T002, T003, T005 |
| FR-002 | yes | T004, T005 |
| FR-003 | yes | T004, T005 |
| FR-004 | yes | T006 |
| FR-005 | yes | T007 |
| FR-006 | yes | T006, T007 |
| FR-006a | yes | T001 |
| FR-007 | yes | T008 (no provider object in the check) |
| SC-001..SC-003 | yes | T005-T007 |

**Constitution Alignment Issues:** none (Qt-free core, offline, stored plans replay unchanged).

**Unmapped Tasks:** none.

**Metrics:** 8 requirements, 8 tasks, coverage 100%, ambiguity 0, duplication 0, critical 0.

**Next Actions:** no critical issue; proceed to implement, applying C1 and U1 in the check.
