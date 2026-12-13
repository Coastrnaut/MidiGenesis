# Specification Analysis Report: MG-2766

| ID | Category | Severity | Location | Summary | Recommendation |
|----|----------|----------|----------|---------|----------------|
| U1 | Underspecification | LOW | spec §FR-002 | "contains its own path" for e02 is `tools/evidence/entries/e02.cpp`; holds for all five on the tree | none |

Coverage: FR-001..003 T001; FR-004 T002; FR-005 T003; FR-006 T005; FR-007 T006; SC-001..003 T006. 7 FR, 3 SC, 6 tasks,
coverage 100%, 0 critical, 0 duplicates. Constitution: no conflict (CMake script, no Python, offline). Proceed.

## 2026-12-13

Checked again after the code was written.

Checklist: 16 of 16 and 11 of 11 items read again against the spec, plan, research and contract; all met. Every rule
has a threshold or a fixed phrase, and the seven planted copies are named.

Analysis: 7 of 7 requirements and 3 of 3 success criteria have a task. Three places are out of date, none changes what
is asked: the script moved from tests/governance/r8/ to tests/governance/repo_structure/; the contract plants the
import in e29 and swaps two ids, the script plants it in e59 and changes one id; research says no pattern language,
the script has three short patterns. T006 is the test run and stays open.

Converge, with a named test for each half of every MUST. The five scripts have 119, 118, 69, 120 and 110 lines and
name MG-930 to MG-934 in order; 42 scripts in all. backlog.r8_493.ac01 had one planted case per rule, so several
halves had none: the lower limit of 50 lines, a C++ file that does not exist, three of the four imports, the form from
X import, and a script without an id. Seven cases were added (T007). FR-006: backlog.r8_493.ac02 is registered. FR-007
and SC-003 have no test: the files in this feature's commits were listed by hand, none lies under scripts/, specs/965
or the portability tests. The scripts were not run.
