# Data model: Harness conversion base (MG-966)

## Converted-test registration (text of one `mg_r7_converted_test(` call)
| Field | Rule |
|---|---|
| NAME | the CTest name (one registration per CTest name; foreach-generated names list the loop's pattern, e.g. `workspace.cli_option_*`) |
| PROGRAM + RUNNER + SOURCES, or SCRIPT | exactly one form; RUNNER is mg_core_tests, mg_qt_tests or mg_studio_tests |
| SUBJECT_HEADERS / SUBJECT_LIBS | may be empty; never includable or linkable |
| ALLOW_INCLUDES / ALLOW_LINKS | required keywords (may be empty lists); include entries are repo-relative paths or `<name>` |
| FIXTURES | repo-relative folders scanned by the holdout-name check |
| OLD_HARNESS | repo-relative path of the Python harness it replaces, or `none` |
| SUBPROCESS_SCRIPTS | retained Python scripts it runs as subprocesses (T4), or empty |

## Assertion map (`evidence/<old-file-stem>.assertion-map.md`)
Header lines `old: <path> assertions: <n> new: <path>` and `guard: old=<cond> new=<cond>`; rows `| <old line> | <old message or condition> | <group> | <new id> | exact|equivalent |`.
Validation: rows >= n; every group has at least one mutation case; old line unique; each new id appears in the new source as a string literal `"<id>"`.

## Mutation case file (`evidence/<stem>.mutation-cases.txt`) and log
Line: `<case id>|<baseline|mutation>|<old command>|<old pass condition>|<new command>|<new pass condition>`; pass
condition: `exit0`, `pass=<regex>`, `fail=<regex>`, `willfail`, combinable with `;`.
Log line: `case <id> kind=<k> old=<pass|fail|not_run> new=<pass|fail|not_run> agree=<yes|no>`; last line
`mutation run: OK cases=<n>` or `mutation run: FAILED <m> of <n>`.

## Property snapshot (`evidence/properties-main.txt`, `evidence/properties-branch.txt`)
Line: `<test name>\t<property>\t<canonical value>`, sorted; properties per FR-008.

## State
Old harness: present -> (same change) replaced and deleted, only with map lint pass, mutation run OK and
props-compare OK logged in evidence/.
