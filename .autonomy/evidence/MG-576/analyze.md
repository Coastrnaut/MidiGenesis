# Specification Analysis Report: MG-576 Privacy and security guide (2026-12-01)

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| D1 | Constitution | MEDIUM | plan.md (V) | No native Debug/Release build in this documentation feature. | Accepted per owner speed rule 2026-11-30 (lead gate and CI build Debug). |
| C1 | Coverage | LOW | checklists/privacy-security.md CHK018 | Keyboard access of transcript controls is not a requirement. | Guide cites the existing MG-492 statement (keyboard reachable, accessible names) as a fact; no new requirement. |
| U1 | Underspecification | LOW | spec.md US5 priority P2 vs tasks Phase 3 | US5 runs before the P1 guide stories. | Intentional: the threat table depends on register IDs (dependency note in tasks.md). |
| I1 | Inconsistency | LOW | spec.md FR-007 vs research.md | FR-007 names seven themes; research maps them to T26..T32 one-to-one. | Consistent; no change. |

No duplicated authority: the threat model stays the MG-144 register and its generator; the privacy notice stays the
source of provider statements; docs/security.md only links. No unsafe default introduced (no code change).

## Coverage Summary

| Requirement | Has Task? | Task IDs |
|---|---|---|
| FR-001 | yes | T008 |
| FR-002 | yes | T009 |
| FR-003 | yes | T010 |
| FR-004 | yes | T011 |
| FR-005 | yes | T011 |
| FR-006 | yes | T004, T012 |
| FR-007 | yes | T006, T007 |
| FR-008 | yes | T003 |
| FR-009 | yes | T004, T014 |
| FR-010 | yes | T004, T014 |
| FR-011 | yes | T013 |
| SC-001..SC-005 | yes | T004, T007, T014, T015 |

Metrics: 11 FR + 5 SC, 16 tasks, coverage 100%, ambiguity 0, duplication 0, critical 0, high 0. Proceed.
