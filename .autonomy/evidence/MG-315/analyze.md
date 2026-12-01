# MG-315 /speckit-analyze report (2026-11-30)

| ID | Category | Severity | Location | Summary | Recommendation |
|---|---|---|---|---|---|
| G1 | Coverage gap | MEDIUM | spec.md FR list; checklist CHK021 | No requirement that existing governance/docs tests and prior evidence stay unchanged | Add FR-015 (preserve prior checks); T014 already reruns `^(governance\|docs)\.` |
| A1 | Ambiguity | LOW | spec.md US4 | "local log the owner starts" does not name location | Covered by Clarification 3 (records folder); no change |
| I1 | Inconsistency | LOW | plan.md vs tasks.md | plan lists `checklists/evidence-integrity.md`; tasks do not reference it | Informational; checklist is reviewer-owned |

Coverage: FR-001..FR-014 all mapped (FR-001/008 T007,T012; FR-002/003 T007,T008; FR-004 T007; FR-005 T009;
FR-006 T010; FR-007 T011; FR-009..011 T003,T004,T006; FR-012 T006,T007; FR-013 T012,T006; FR-014 T003,T006).
SC-001..SC-005 mapped to T006/T003/T007/T001/T010. Total requirements 14 FR + 5 SC, tasks 14, coverage 100%.
Constitution issues: none. Critical: 0. High: 0.
Remediation applied after the report: G1 -> FR-015 added to spec.md.
