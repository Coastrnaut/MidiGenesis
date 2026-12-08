# Implementation Plan: Track C equivalence report and the experiments-path-map rows (MG-962)

**Branch**: `feat/mg-962-965-equiv-removal` | **Date**: 2026-12-07, refined 2026-12-08 | **Spec**: [spec.md](spec.md)

## Summary

MG-962 writes docs/lab/engineering/rounds/round7/equivalence-report.md: one row for each of the 42 entries, copied
from the per-entry logs of MG-930..MG-949 (docs/lab/engineering/rounds/round7/equivalence/eNN.md), the shared proofs
(stats parity and draw order, generator independence, pinned paths, condition (a) pinned behaviours), the
orchestration summary from MG-960's section, the per-entry silent-defaults lists (condition 10) and raise maps
(condition 5), and the consolidated path-map proposals. The consolidated rows are appended to
docs/lab/round6/experiments-path-map.md in an MG-962 section (as MG-950..955 did) and the report names that commit;
research confirms at merge and writes the deviation-log rows, after which the report turns `complete`. Removal
(MG-963..965) may start once the report has every row, the path-map commit and a passing check (clarification
2026-12-08: oracles are git exports, so removal loses no proof); the group is recorded `pass` only after `complete`.
The check MG-960 added is extended with per-entry rules and three more planted copies.

## State on 2026-12-08 (divergence note)

41 of 42 logs are on main. E06 (MG-931) is in flight on another slot: its row is `pending` until the log lands (filled
at this group's final merge of main if it has landed). MG-931, MG-932, MG-940..944, MG-947..949, MG-954, MG-956..961
are merged or in flight but not recorded; the report copies the committed logs and names each log's last commit.
Logs with a "Not yet proven" or "Open" section (E04, E13, E17, E32, E50, E56, E58) get `deviation` rows naming the
item, with proposed deviation-log text under `Open items`.

## Technical Context

**Language/Version**: Markdown; CMake 3.28 script mode.
**Primary Dependencies**: the M-wave logs (41 on main, E06 pending), MG-960's section and check, research's checklist sections
1, 2 and 4, deviation-log (research-owned), experiments-path-map.md (research-owned).
**Storage**: docs/lab/engineering/rounds/round7/equivalence-report.md; tests/governance/r7/equivalence_report_test.cmake
(extended); three planted copies under tests/governance/r7/equivalence_report/planted/.
**Testing**: `governance.r7_equivalence_report` (unchanged name and regexes).
**Target Platform**: any CMake host.
**Project Type**: documentation plus governance check.
**Performance Goals**: check under 5 s.
**Constraints**: no comparison rerun; no estimate on S or I inputs written; no holdout path text; registration files
untouched; no Python, git or network in the check; scans only folder names under scripts/experiments.
**Scale/Scope**: about 42 rows plus about 150 path-map proposals; about 120 more lines in the check.

## Entry to feature map (from round7-plan.md waves)

| Wave | Features | Entries |
|---|---|---|
| M1 | MG-930..934 | E02, E06, E17, E29, E59 |
| M2 | MG-935..937 | E43, E63, E57, E52, E31 |
| M3 | MG-938..939 | E03, E64, E01, E07, E44 |
| M4 | MG-940..941 | E51, E48, E49, E42, E47 |
| M5 | MG-942..944 | E39, E32, E50, E04, E56, E58 |
| M6 | MG-945..946 | E05, E08, E09, E11, E10 |
| M7 | MG-947..948 | E13, E60, E14, E15, E26 |
| M8 | MG-949 | E34, E35, E36, E41, E46, E65 |

42 entries in total.

## Constitution Check

| principle | status |
|---|---|
| I Native Windows toolchain | pass: CMake script only |
| II Offline, deterministic | pass: file-bytes-only check, no clock, no network |
| III Modular, safe integrations | pass: no product code; holdout never named |
| IV Verified MIDI correctness | pass: songs were compared in the logs (byte identity) |
| V Test-first, evidence | pass: three new planted copies, OK line only on full pass |
| VI Honest quality | pass: no `pass` without proof; deviations named; estimates withheld |
| VII Provenance, license | pass: research-owned files only proposed |

Post-design re-check: pass.

## Project Structure

```text
docs/lab/engineering/rounds/round7/equivalence-report.md
docs/lab/round6/experiments-path-map.md                    # appended MG-962 section (consolidated rows)
tests/governance/r7/equivalence_report_test.cmake          # + per-entry rules
tests/governance/r7/equivalence_report/planted/report-missing-row.md
tests/governance/r7/equivalence_report/planted/report-pass-different.md
tests/governance/r7/equivalence_report/planted/report-complete-no-pathmap.md
```

**Structure Decision**: one check script for the whole Track C report (section and rows), so the OK line covers both.

## Complexity Tracking

None.
