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

## Converge (speckit-converge, 2026-12-22, on e02e9b5b7e)

| Item | Code line | Assertion read |
|------|-----------|----------------|
| FR-001 rule on four routes | chart_writer.cpp:1112-1120 (`unchanged`, parent text), 1310 (`unchanged: true`), 1437-1442 (edit entry points); main.cpp:2637; mgl_tools.cpp:946, 1000 | chart_noop_receipt.cmake:19-31 `same()` (file = parent, reply hash = parent, unchanged ON); write_noop_overlap.cmake:59-73 (morph); chart_noop.cmake:77-88 `noop()` for MCP write and morph |
| FR-002 receipt | chart_writer.cpp:1344 hashes `text`, the parent's text on a no-op | chart_noop_receipt.cmake:33-57 (receipt source = file, midi = export, protection = record) |
| FR-003 checks on the written text | chart_writer.cpp:1120-1160 TAKE line and its overlap refusal skipped; 1172 size and 1291 identity run on `text`; request and parent checks above 1110 unchanged | chart_noop_receipt.cmake:60-82 (near-limit), 84-112 (overlapping parent; real edit still `chart.write.overlap`) |
| FR-004 overlap list | chart_writer.cpp:1368 (moved helper), 1426-1436 (only when not unchanged and non-empty); main.cpp:2640-2647 prints it | write_noop_overlap.cmake:44-57 and 74-100; chart_noop.cmake:88-107 (MCP list = CLI note); drum lane chart_noop_receipt.cmake:114-132 (no-op :117, edit :127-132) |
| FR-005 bytes, old paths | `writeChart` 1360-1362 and `morphChart` call the impl with keepParent false; replaceChart and nollm.cpp:511 call `writeChart` | cli.cli_faults_bytes against the fb5dd0b012 recording (open: T015) |
| FR-006 grammar and schemas | no grammar file and no inputSchema/outputSchema line in the diff | by diff |
| SC-001 / SC-002 / SC-003 | as FR-001..004 / FR-004 MCP / FR-005 | as above |
| AC-1 | FR-002 | chart_noop_receipt.cmake:55 |
| AC-2 | FR-003 | chart_noop_receipt.cmake:82 `same("near-limit no-op")` |
| AC-3 | FR-001, FR-004 MCP | chart_noop.cmake:86-107 |
| AC-4 | morph no-op, its note, overlaps the parent had, drum lanes | write_noop_overlap.cmake:59-100; chart_noop_receipt.cmake:84-132 |

Planted faults (fb5dd0b012 behaviour): candidate hashes in the receipt (fails :55); chart.write.size (fails `run(0)` at :81);
chart.write.overlap on a no-op (fails `run(0)` at :107; real edit refused at :109); MCP candidate and no list (fails :84 via :87-88, and :91); a note that does not
compare with the parent (fails write_noop_overlap.cmake:99).

Low, not appended: the edge cases of an empty section written with --empty and of stale, locked or changed-protection
requests have no new test; the code keeps those checks before the no-op branch (1080-1109).

Outcome: converged for code and tests; no task appended. T015 (combined build, targeted tests, cli.cli_faults_bytes)
stays open by instruction. Runtime risks for T015: the two-pattern BASS fixture and the strict checker's view of
overlapping pattern notes (chart_noop_receipt.cmake:86-104); the MCP stdio line length of a full chart source.
