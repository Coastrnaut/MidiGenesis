# Analysis: MG-4141 (speckit-analyze, 2026-12-22)

## Findings

| ID | Category | Severity | Location | Summary | Resolution |
|----|----------|----------|----------|---------|------------|
| U1 | Underspecification | HIGH | tasks.md T007 | how the test makes a protection record whose sha256 the writer accepts was not said | fixed: body written compact in key order, hashed as protectionHash does (chart_writer.cpp:907-911) |
| U2 | Underspecification | HIGH | tasks.md T009, spec US2.1 | the padding size must leave less room than the TAKE line adds, or the planted fault is not caught | fixed: parent padded to 262144 - 64 bytes |
| C1 | Coverage | MEDIUM | FR-006 | no task for "grammar and schemas unchanged" | kept: shown by the diff (no grammar file, no inputSchema/outputSchema edit); noted in converge |
| R1 | Runtime risk | MEDIUM | T007, T010 | the compact dump format and a chart with overlapping same-pitch notes are assumed from reading, not run | open until T015: a wrong guess fails loudly (chart.write.protection_changed, or no overlap in the parent) |
| I1 | Inconsistency | LOW | plan Testing vs tasks | plan lists cli.chart_edit_trace and help_output in quickstart only | kept: they guard the moved CLI block |

No constitution conflict (Qt-free core, honest verification, offline default untouched).

## Coverage

| Item | Tasks | Notes |
|------|-------|-------|
| FR-001 | T004-T006, T008, T012; tests T007, T011, T013 | |
| FR-002 | T004; test T007 | |
| FR-003 | T004; tests T009, T010 | |
| FR-004 | T002, T006, T008, T012; tests T011, T013, T014 | |
| FR-005 | T003-T005 (flag off on old paths); T015 | |
| FR-006 | by diff | C1 |
| SC-001 | T007, T009, T010, T013, T014 | |
| SC-002 | T011 | |
| SC-003 | T015 | |
| AC-1 / AC-2 / AC-3 / AC-4 | T007 / T009 / T011-T012 / T010, T013, T014 | |

Metrics: 6 FR, 3 SC, 4 AC; 16 tasks; coverage 100% (FR-006 by diff); 0 critical, 2 high (fixed).
