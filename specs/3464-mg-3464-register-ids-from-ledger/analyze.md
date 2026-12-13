# Analysis: MG-3464

Spec, plan and tasks read against each other and against the constitution. No finding above LOW.

| ID | Severity | Where | Finding | Done |
|---|---|---|---|---|
| C1 | LOW | spec edge case "written differently (`MG-01140`)" | No planted case of its own; it follows from the comparison with whole ids (T002) | Left; the reader of the diff checks it |
| C2 | LOW | SC-004 | No task; it follows from T002, because no last id is left in the file | Checked by search in T008 |

Coverage: FR-001 T002, FR-002 T002, FR-003 T005 T006, FR-004 T002 T007, FR-005 T003, FR-006 T008, FR-007 T004 T005 T007. 7 of 7
requirements, 10 tasks, none unmapped, 0 critical.

## 2026-12-13

Checked again after the code was written.

Checklist: 9 of 9 and 16 of 16 items read again against the spec, contract and research; all met. CHK009 (a named case
for each new behaviour) holds for the list in FR-007; whether the cases are there is read under converge.
