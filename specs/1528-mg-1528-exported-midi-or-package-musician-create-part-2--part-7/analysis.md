# Analysis: Guided export on the command line (MG-1528), 2026-12-22 (redo)

Read: spec.md (US1, US2, FR-001..007, SC-001..004, edge cases), plan.md, tasks.md (T001-T007), the code
(src/export/export_assistant.cpp:319-345, src/cli/main.cpp:3069-3135) and the test tests/gui/test_cli_guided_export.cpp.
Constitution: the shared list is in mg_core (Qt-free); the command is offline. No critical issue.

## FR / SC / AC table

| Item | Met by | Gap |
|------|--------|-----|
| FR-001 one shared list, checked against the dialog | export_assistant.cpp:319-330; test :91-112 (text, default, order, count) | none |
| FR-002 export-guided asks each question, stdin only, then Name | main.cpp:3074-3110 (one line `<text>? [Y/n]`, no flag skips one; option table main.cpp:170 has only `dir`); test :137-144 | none |
| FR-003 list files, mark existing, ask before replacing (default no) | main.cpp:3119-3126 | **gap found**: no test covered it. Fixed: new test case :200-220 (`cliAsksBeforeReplacingAndRefuses`, "will replace", `[y/N]`, EOF and "n" write nothing, "y" replaces) |
| FR-004 same assistant export, same names and bytes | main.cpp:3118, 3128 (planAssistantExport, runAssistantExport); test :156-160 | none |
| FR-005 studio and other commands unchanged | `git diff origin/main -- src/gui/export_assistant_dialog.cpp` empty; the dialog reads the same list | none |
| FR-006 compare, drive both, planted contrast | test :91-112, :115-176 (planted cut per question :164-171) | none |
| FR-007 offline, writes only into --dir | main.cpp:3069-3135 (no provider call; writes through runAssistantExport into `--dir`) | none |
| SC-001 2 answer sets, 0 differing files | test :125, :159-160 | none |
| SC-002 7 of 7 questions plus the name, in order | test :91-112; missingQuestion :78-88 | none |
| SC-003 planted transcript names the missing question | test :164-171 | none |
| SC-004 existing export tests and goldens unchanged | run in the targeted tests of this group (results in the group report) | to be shown by the run |
| US1/AC1 defaults equal the studio | test :125 set "defaults" | none |
| US1/AC2 changed answers equal the studio | test :125 set "changed", :161-163 | none |
| US1/AC3 replace: no/nothing writes nothing, yes replaces | **gap found**, fixed by test :200-220 | fixed |
| US2/AC1 lists equal | test :91-112 | none |
| US2/AC2 planted cut fails, names the question | test :164-171 | none |
| Edge: song without sections | main.cpp:3098-3101; test :241-243 (was untested; added) | fixed |
| Edge: bad answer three times, usage error, nothing written | main.cpp:3076-3090, 3096; test :224-230 (added) | fixed |
| Edge: end of input takes defaults, replace takes no | main.cpp:3079-3081; test :208-215 and :245-249 (added) | fixed |
| Edge: nothing selected, studio's text | main.cpp:3112-3115; test :232-238 (added) | fixed |
| Edge: audio previews built-in, failure reported | main.cpp:3133 prints `audio:`; default answer is no, so the test never renders audio | LOW: the yes path is not driven (it would render WAV; audio stays out of the test) |

## Findings

| ID | Category | Severity | Location | Summary | Recommendation |
|----|----------|----------|----------|---------|----------------|
| E1 | Coverage | HIGH | FR-003, US1/AC3 | replace prompt had no test | fixed: `cliAsksBeforeReplacingAndRefuses` |
| E2 | Coverage | MEDIUM | spec Edge Cases | four edge cases had no test | fixed in the same test case |
| E3 | Coverage | LOW | Edge: audio previews | the yes path is not driven | keep; audio renders are left out of tests |

Coverage after the fix: 7/7 FR, 4/4 SC, 5/5 AC with a code line and a test line. 0 critical.
