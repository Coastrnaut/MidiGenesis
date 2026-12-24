# Converge: MG-1350 (feat/group-8-evidence-tools)

Result on 24 December 2026: converged. No task was appended to tasks.md.

The cap-prefix code path is: tools/evidence/main.cpp:21 `main` -> tools/evidence/cli.cpp:116 `runCli` ->
tools/evidence/commands.cpp:21 `builtinCommands` -> tools/evidence/cap_prefix.cpp:156 `capPrefixCommand` (`cap-prefix`).

The test is `backlog.cap_0064.ac01_check_capped_run_equal_uncapped_pref`, with LABELS evidence, TIMEOUT 300, and
PASS_REGULAR_EXPRESSION `cap prefix: OK`. It runs the real mg_evidence binary on planted checkpoints. Abbreviations in the
table:
- C = tools/evidence/cap_prefix.cpp
- T = tests/evidence/cap_prefix/cap_prefix.cmake

| Item | Where | Test | Gap |
|------|-------|------|-----|
| FR-001 | C:156 command, C:67 reader | T equal pair | none |
| FR-002 | C:48 `isCapCode`, cap point in the reader | T cap at the first request; plant capcode-any-stop red | none |
| FR-003 | C:36 `isDigest`, comparison at C:219 | T digest and key changed; plant ac01-digest-ignored red | none |
| FR-004 | C:205-219 `differs` / `longer` | T differs, longer, uncapped own cap | none |
| FR-005 | C:102-135 unsupported/resumed, C:184 cell_mismatch, C:186 no_cap_point | T refusal cases; plant cell-seed-ignored red | none |
| FR-006 | reads only; report to stdout | T: the work folder gains no file | none |
| FR-007 | C:146 `side` (key, digest, position) | T report text | none |
| FR-008 | C:102 old route refused `unsupported` | T no settings line, loop_dispatch | none |
| FR-009 | planted mock records only | T | none |
| SC-001..004 | as above | cap_0064 Passed (testA2 and testC); 3 plants red | none |

The end-to-end check (brief rule 3b) is the one test above, through the real binary. The command stores nothing and sends
nothing, so there is no kill-and-restart case.

Constitution: core untouched, no network, every change has a test.
