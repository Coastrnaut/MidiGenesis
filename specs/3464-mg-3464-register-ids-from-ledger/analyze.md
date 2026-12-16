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

Analysis: 7 of 7 requirements and 4 of 4 success criteria have a task. The numbers of the spec hold today: 3531
features up to MG-3537, the gap is MG-994 to MG-999, MG-1140 is there, and no id has a letter behind its number, so
the form the data model names leaves nothing out. Lines 137 to 993 without a gap, as research D5 says. No finding;
T010 is the test run.

Converge, with a named test for each half of every MUST. The code does what the spec says; three halves had no test.
FR-001: that the state of a feature does not matter (T011). FR-003: that the message says the id is not in the ledger;
the cases looked only for the id (T012). Edge cases: an id written with an extra zero, and a value that is not a text
(T013). FR-004 and FR-007 have their cases; FR-005 has "uncovered feature", and later features without a line are in
the committed register itself; FR-002 and FR-006 were read: no last id and no id map in the check, summary lines
unchanged. mg_repo_check compiled at 02:17 EST without a warning; the self-test was not run.
