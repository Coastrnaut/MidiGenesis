# Converge (first look by the building agent): MG-1167

- date 2026-12-24
- commit 248d6b0560 (feat/group-9-build-tests-docs); the converge that counts is the outside one on the part's last commit
- outcome converged, with 1 open item (T011: the product preset and the helper shards run once per part)

Entry point: the repository tool `mg_repo_check size-report` (tools/repo_check/main.cpp:143 `findCheck`, :151
`check->run`, which reaches `run` in tools/repo_check/checks/size_report.cpp; `--self-test` goes through :149 to
`selfTest`). It is repository tooling, with no studio, CLI or MCP path, so the tool command is its entry point.
Tests (gate tier, labels `tier_fast,tier_gate`): `governance.size_report` (real tree; it runs the binary through
cmake/RepoCheckDriver.cmake with the git file list) and `governance.size_report_fixtures` (`--self-test`, 14 planted cases),
both registered in tests/repo_check/batches/mg-1167.cmake and listed in tests/gate_scope.cmake.
Run on 2026-12-24: both passed (size_report in 15.2 s); the real report has 6,781 files and was written twice with
identical bytes, in 11.8 s each (FR-004 asks for under 30 s). The last report is tools/repo_check/data/size-report.tsv
(amendment 001).

| Item | (a) path from the entry point | (b) gate test | Gap |
|---|---|---|---|
| FR-001 tracked files, 4 areas, skipped | `run`: listFiles(root, --files) -> areaOf / isCpp / isCMake -> readText, else "skipped" | size_report_fixtures (known-totals-report); size_report | no |
| FR-002 totals and the 20 longest | `run`: totals map, fileItems / funcItems sorted and cut to 20 | size_report_fixtures (planted-81-report, known-totals-report) | no |
| FR-003 change since the last report | readPrevious (tab-separated copy), changeLines | size_report_fixtures (change-report, write-refreshes-last, reread-no-change, bad-last-first-report) | no |
| FR-004 exit 0 / 2, never 1, plain string steps | `run` returns kExitOk or kExitError only | size_report_fixtures (bad-option-2, unwritable-2, ten-thousand-passes) | no |
| FR-005 no quota words | fixed report text | size_report_fixtures (no-quota-words) | no |
| FR-006 excluded paths with their rule | exclusionRule, "Excluded paths" section; paths that name the holdout are left out, only their number is given | size_report_fixtures (known-totals-report) | no |
| FR-007 pinned marks | --pinned list or mgledger::registrationPaths(top, "HEAD") | size_report_fixtures (known-totals-report: `src/pinned.cpp` marked) | the real-tree pinned set is not planted (by reading only) |
| FR-008 planted trees, byte compare | selfTest (amendment 001: the expected text is in the self-test) | size_report_fixtures | no |
| FR-009 deterministic, --commit | no clock; sorted by lines, path, name | size_report_fixtures (same-bytes-twice) | no |
| FR-010 build folder; --write refreshes the last report | --out default, --write writes the --previous path | size_report (writes build/reports/size-report.md); write-refreshes-last | no |
| FR-011 physical and code lines | scanFile, cleanCpp codeLine | planted-81-report, known-totals-report | no |
| FR-012 plain scanner and its notes | cleanCpp, classify, cppFunctions, cmakeFunctions; "How it counts" | known-totals-report | no |
| FR-013 four areas | areaOf | known-totals-report | no |
| SC-001 81 lines | as FR-002 | planted-81-report | no |
| SC-002 per-area totals | as FR-002 | known-totals-report | no |
| SC-003 same bytes twice | as FR-009 | same-bytes-twice; the real tree twice (group-logs/g9/size-report-run2.log) | no |
| SC-004 10,000-line function passes | as FR-004 | ten-thousand-passes | no |

Acceptance (research's template):

```
PATH      command: mg_repo_check size-report --out <build>/reports/size-report.md   (through cmake/RepoCheckDriver.cmake with the git file list)
INPUT     the tracked files of the checkout; the last report tools/repo_check/data/size-report.tsv
SEES      exit 0 and "size-report: written <file> (<n> files, <m> functions)"
STORED    the Markdown report in the build folder only; the last report is untouched without --write
KILL      n/a (nothing paid; a report killed half-way is written again whole by the next run)
NOT       a planted 10,000-line function: still exit 0, listed with 10000 (ten-thousand-passes)
TEST      governance.size_report (gate tier) runs the binary; governance.size_report_fixtures (gate tier) runs its --self-test
```

Plant: C:/GIT/MidiGenesis-tmp/spec-handover/planted-MG-1167-function-length-off-by-one.patch (the length loses its last
line); red log in spec-handover/MG-1167-plants-run-2026-12-24/.

## Convergence run (speckit-converge, 2026-12-24)

Checked 13 FR, 4 SC, 3 user stories, the plan's touch points and the constitution (Qt-free tool, C++ only, offline).
One finding, LOW, partial: FR-006 and the spec's assumption name MG-1006's exclusion rules; the tool uses its own named
list (each excluded path is listed with its rule, so FR-006's visible part holds). Appended as T012 (Phase 7). T011 stays
open until the part's product-preset run.
