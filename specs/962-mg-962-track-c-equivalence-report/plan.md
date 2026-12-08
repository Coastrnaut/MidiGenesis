# Implementation Plan: Track C equivalence report and the experiments-path-map rows (MG-962)

**Branch**: `feat/mg-960-965-equivalence-removal` | **Date**: 2026-12-07 | **Spec**: [spec.md](spec.md)

## Summary

MG-962 writes docs/lab/engineering/rounds/round7/equivalence-report.md: one row for each of the 42 entries, copied
from the per-entry logs of MG-930..MG-949 (docs/lab/engineering/rounds/round7/equivalence/eNN.md), the shared proofs
(stats parity and draw order, generator independence, pinned paths, condition (a) pinned behaviours), the
orchestration summary from MG-960's section, the per-entry silent-defaults lists (condition 10) and raise maps
(condition 5), and the consolidated path-map proposals. Research commits the path-map rows; the report names that
commit and turns `complete`, which opens MG-963. The check MG-960 added is extended with per-entry rules and three
more planted copies.

## Technical Context

**Language/Version**: Markdown; CMake 3.28 script mode.
**Primary Dependencies**: the 20 M-wave logs (42 entries), MG-960's section and check, research's checklist sections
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
tests/governance/r7/equivalence_report_test.cmake          # + per-entry rules
tests/governance/r7/equivalence_report/planted/report-missing-row.md
tests/governance/r7/equivalence_report/planted/report-pass-different.md
tests/governance/r7/equivalence_report/planted/report-complete-no-pathmap.md
```

**Structure Decision**: one check script for the whole Track C report (section and rows), so the OK line covers both.

## Complexity Tracking

None.
