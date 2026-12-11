# Analyze report: MG-1040

Run 2026-12-09 over spec.md, plan.md, tasks.md (19 tasks) and the constitution.

| ID | Category | Severity | Location | Summary | Disposition |
|----|----------|----------|----------|---------|-------------|
| I1 | Inconsistency | MEDIUM | T016; FR-008 | T016 compared with "an export from before the change", which the driver cannot produce at run time. | Fixed: T016 compares exports with and without clips; historical identity stays with cli.midi_export and the Qt production test. |
| E1 | Coverage | LOW | FR-010; T012 | No task checked the checklist clip section. | Fixed: T012 checks it. |
| C1 | Constraint | LOW | T010; parity | The production oracle change could alter pinned parity output. | Accepted: baseline patterns (`files=[0-9]+`) tolerate clip files; v1/v2 failure texts kept (research R4); parity in T018. |
| U1 | Underspecification | LOW | Assumptions | CLI and Studio exposure of clips is deferred. | Accepted: recorded as open question with default (F22/F23). |

Coverage: FR-001 T007/T013; FR-002 T008/T009; FR-003 T002/T008; FR-004 T008/T012; FR-005 T002/T008; FR-006 T009;
FR-007 T004/T013/T014; FR-008 T016; FR-009 T005/T010/T012; FR-010 T009/T012. SC-001..SC-004 covered.
Constitution: no conflict.

Metrics: 10 FR, 4 SC, 19 tasks, coverage 100%, ambiguities 0, duplications 0, critical 0.
Next: implement after MG-1039, once the lead releases implement.
