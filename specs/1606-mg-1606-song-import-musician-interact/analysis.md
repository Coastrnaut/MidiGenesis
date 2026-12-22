# Analysis: MG-1606

| ID | Category | Severity | Location | Summary | Fix |
|---|---|---|---|---|---|
| U1 | Underspecification | MEDIUM | tasks.md T008(d) | "with and without the change-detection" cannot be compared in one binary | T008(d) now checks the score directly (control kept, program unchanged, no new text); fixture bytes held by the area regex |
| I1 | Inconsistency | MEDIUM | tasks.md area regex | `core.workspace_legacy` and `cli.ws_import` name no registered test | Replaced by `core.midi_format`, `core.workspace_legacy_import_standalone`, `backlog.cap_0222` (all registered) |
| C1 | Coverage | LOW | src/cli/main.cpp:919 | `midigenesis validate` prints only plausibility warnings, so the new code is not shown there | Left as is: FR-004 names `midigenesis_ws import` only; validate keeps its meaning (research.md) |
| C2 | Coverage | LOW | spec FR-004 | Studio display not in this feature | Already a split to the studio window slot (plan §Splits) |

Coverage: FR-001 T004-T005; FR-002 T004; FR-003 T006, T008; FR-004 T007, T008(e), T009; FR-005 T008(d), T010; SC-001 T004; SC-002 T004;
SC-003 T008; SC-004 T010.
Metrics: 5 requirements, 4 success criteria, 11 tasks, coverage 100%, 0 critical, 0 high, 2 medium, 2 low (mediums fixed, lows recorded).
Constitution: Qt-free core (src/midi, src/workspace); stored projects replay unchanged (no stored field); offline, no provider or spend; no metric
registry rows. No issues.
