# Analysis: MG-1607

| ID | Category | Severity | Location | Summary | Fix |
|---|---|---|---|---|---|
| U1 | Underspecification | MEDIUM | tasks.md T010 | Conditional "if reachable / skip" test steps | Bar limit 10000 named (musicxml_import.cpp:49); project case (256 MB, project.h:20) reviewed, not run; SC-005 says so |
| U2 | Underspecification | MEDIUM | tasks.md T016 | "hash before and after kinds" not computable | Compared with the hash of `openSong` of the same bytes, as `finish` computes it |
| I1 | Inconsistency | MEDIUM | spec Edge Cases, T003 | Edge case called an empty file a zip and T003 expected another code | Empty archive (`PK\x05\x06`) is a zip; an empty file keeps today's error; FR-001, T002, T003 aligned |
| A1 | Ambiguity | LOW | tasks.md T017 | Question left in the task text | Registered as `backlog.mg1607.report_printed` |
| A2 | Ambiguity | LOW | tasks.md T014 | Whether duplicates also count as controllers | Stated: also counted |

Coverage: FR-001 T002-T004; FR-002 T012-T017; FR-003 T016; FR-004 T005; FR-005 T018-T019; FR-006 T006-T011; FR-007 T020; FR-008 T016, T022.
SC-001 T003; SC-002 T016; SC-003 T005; SC-004 T019; SC-005 T010; SC-006 T020.
Metrics: 8 requirements, 6 success criteria, 23 tasks, coverage 100%, 0 critical, 0 high, 3 medium, 2 low (all fixed).
Constitution: Qt-free core for midi, workspace, export, core, analysis changes; CLI in src/cli_ws; no stored field (FR-008); offline, no provider or
spend; no metric registry rows. Split: three parts (plan §Splits), each under 3 h. No issues.
