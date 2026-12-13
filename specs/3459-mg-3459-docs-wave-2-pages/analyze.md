# Analysis: MG-3459 (2026-12-12)

| ID | Severity | Where | Finding | Done |
|---|---|---|---|---|
| I1 | MEDIUM | plan, tasks T005/T008 | The retired list would land before the check knows its row kind | order stated in plan and tasks |
| C1 | LOW | FR-011 | No task named it | T011 names it |

12 requirements, 13 tasks, each requirement has a task. No conflict with the constitution, no open placeholder.

## 2026-12-13

Checked again after the code was written.

Checklist: 14 of 14 and 16 of 16 items read again against the spec, research and plan; all met. The amendments 001 and
003 to 010 have their own requirements and no checklist of their own; they are read under converge.

Analysis: 12 of 12 requirements and 6 of 6 success criteria have a task; every named file exists. SC-001 (957 files)
describes the first group only; the later amendments took more pages away and amendments 009 and 010 hold the later
counts. There is no amendment 002, as 003 says. T013, A004, A006 and the other open items are test runs, and A003 of
008 and 009 waits for the owner.

Converge, with a named test for each half of every MUST. Compared again with the base commits: 573 rows of the six
page tables, every removed file has the recorded hash and none is back; the 31 schemas rebuilt are equal apart from
the round words and the one corrected pattern; of 377 lines of the eight measurement pages only the eight page titles
read differently (they lost the words Research notes), which FR-004 does not name. Two gaps, both closed. The eight
measurement pages were not in the list of retired pages, so one that came back would have passed (T014). The
text-boundary test had the rules of FR-007 but a planted fault for none of them (T015, compiled). FR-008: the cases
retired-page-back-fails, program-names-retired-page-fails and docs-may-name-a-retired-page. FR-001 to FR-003, FR-010
and FR-012 have no test; they describe this one change and were compared by hand. No test was run.

Correction to the last paragraph: the hashes were compared for the tables of the base commits; for the 65 research
files of amendment 006 only that none is back was looked at today.

Second reader: a planted fault that was not noticed turned the test red only when it was the last of the six, because
each case set the number of failures back to 0. The cases now only print it, and one failure is counted after the last
case. The change is in commit 7e39dbb49 (its subject names MG-3463); the object compiled at 02:23 EST without a
warning, not run.
