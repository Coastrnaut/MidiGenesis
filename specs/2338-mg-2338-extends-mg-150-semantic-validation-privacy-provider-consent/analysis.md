# Specification Analysis Report: MG-2338

| ID | Category | Severity | Location(s) | Summary | Resolution |
|----|----------|----------|-------------|---------|------------|
| I1 | Inconsistency | HIGH | tasks.md regex and V4; research.md R3 V4 | `governance.guide_facts` does not exist; the guide check is `docs.guide_privacy_security` (tools/repo_check/checks/guide_facts.cpp threatRule), which checks the "Threat model alignment" table cites are register tests of that threat and does not read the "Open threats" paragraph | Regex uses `docs.guide_privacy_security`; V4 replanted as "the guide table cites a T01/T20 test not in the register"; the paragraph edit stays a reviewed doc change (T007) |
| E1 | Coverage | MEDIUM | spec FR-010; tasks.md | No task covers "stored accepted changes are not re-validated" | T003 adds a stored-project control: an existing workspace with an earlier accepted change opens and replays unchanged |
| F1 | Inconsistency | LOW | spec.md FR-011 | FR-011 sits before FR-002 | Moved after FR-010 |

Coverage: FR-001 T001/T002/T003; FR-002 T003; FR-003 T003; FR-004 T005; FR-005 T005; FR-006 T006; FR-007 T007;
FR-008 T003 (V1/V2); FR-009 T003; FR-010 T003 (after E1); FR-011 T002/T003. SC-001..003 T003/T006.

Constitution: no conflicts (mg_core Qt-free, mocks only, honest claims). Metrics: 11 FR, 3 SC, 8 tasks, 100% coverage,
0 critical, 1 high (fixed), 1 medium (fixed), 1 low (fixed).

## Second run, before the build (2026-12-22)

| ID | Category | Severity | Location(s) | Summary | Resolution |
|----|----------|----------|-------------|---------|------------|
| F1 | Inconsistency | LOW | T001, research R1 | T001 named the files of the first draft, not the audited paths | T001 names the audited files |
| F2 | Underspecification | LOW | T002 | No path lacks validation, so T002 adds nothing | Said in T002 |

11 FR, 3 SC, 8 tasks, 0 critical, 0 unmapped tasks.
