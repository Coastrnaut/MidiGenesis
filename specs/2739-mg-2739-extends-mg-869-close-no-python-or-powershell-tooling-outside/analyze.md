# Specification Analysis Report: MG-2739

No CRITICAL/HIGH findings. L1 (LOW): FR-003 counts "two non-hit names" in one case (`deleted-returned-look-alike`);
consistent with quickstart. Coverage: FR-001/002 T001; FR-003 T002; FR-004 T004 (unchanged names and patterns);
FR-005 T003; SC-001..003 T002-T004. 5 FR, 3 SC, 4 tasks, 100% coverage, 0 ambiguities, 0 duplicates. Constitution:
Qt-free C++ tooling, no Python added. Proceed.

## 2026-12-13

Checked again after the code was written.

Checklist: 9 of 9 and 16 of 16 items read again and met. The list of 15 names is checked against the code under
converge.

Analysis: 5 of 5 requirements and 3 of 3 success criteria have a task; all successors and test names that the records
mention exist. One small difference: the self-test has a fourth planted case (letter case) that the task list does not
name; it belongs to the stated edge case and stays. T004 is open on purpose: it is the test run.

Converge: no new task. The 15 names, each with its deleting feature, stand in no_python_tooling.cpp; the rule runs
over every listed file, allowed places included, and the older list for the documents is unchanged. Compared with the
file names that git tracks today: none of the 15 is back. Nothing was run.

Converge again, with a named test for each half of every MUST. FR-001: the place of the line was tested, its second
half (which feature deleted the file, and the successor) was not, and only 3 of the 15 names were; the new self-test
case deleted-returned-every-name covers both and FR-002's list (T005). FR-003: the cases deleted-returned-eng-support,
-docs-lab, -allowed-tests, -letter-case and -look-alike. FR-004: the pass patterns of governance.r6_no_python_tooling
and its selftest are unchanged. FR-005 asks for two records; both are there, no test reads them. Compiled, not run.
