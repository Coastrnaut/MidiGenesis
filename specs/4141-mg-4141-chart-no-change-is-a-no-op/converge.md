# MG-4141: Converge (speckit-converge, 2026-12-22, on e02e9b5b7e)

| Item | Code line | Assertion read |
|------|-----------|----------------|
| FR-001 rule on four routes | chart_writer.cpp:1112-1120 (`unchanged`, parent text), 1310 (`unchanged: true`), 1437-1442 (edit entry points); main.cpp:2637; mgl_tools.cpp:946, 1000 | chart_noop_receipt.cmake:19-31 `same()` (file = parent, reply hash = parent, unchanged ON); write_noop_overlap.cmake:59-73 (morph); chart_noop.cmake:77-88 `noop()` for MCP write and morph |
| FR-002 receipt | chart_writer.cpp:1344 hashes `text`, the parent's text on a no-op | chart_noop_receipt.cmake:33-57 (receipt source = file, midi = export, protection = record) |
| FR-003 checks on the written text | chart_writer.cpp:1120-1160 TAKE line and its overlap refusal skipped; 1172 size and 1291 identity run on `text`; request and parent checks above 1110 unchanged | chart_noop_receipt.cmake:60-82 (near-limit), 84-112 (two overlapping patterns; a longer note still `chart.write.overlap`) |
| FR-004 overlap list | chart_writer.cpp:1368 (moved helper), 1426-1436 (only when not unchanged and non-empty); main.cpp:2640-2647 prints it | write_noop_overlap.cmake:44-57 and 74-100; chart_noop.cmake:88-107 (MCP list = CLI note); drum lane chart_noop_receipt.cmake:114-132 (no-op :117, edit :127-132) |
| FR-005 bytes, old paths | `writeChart` 1360-1362 and `morphChart` call the impl with keepParent false; replaceChart and nollm.cpp:511 call `writeChart` | cli.cli_faults_bytes against the fb5dd0b012 recording (open: T015) |
| FR-006 grammar and schemas | no grammar file and no inputSchema/outputSchema line in the diff | by diff |
| SC-001 / SC-002 / SC-003 | as FR-001..004 / FR-004 MCP / FR-005 | as above |
| AC-1 | FR-002 | chart_noop_receipt.cmake:55 |
| AC-2 | FR-003 | chart_noop_receipt.cmake:82 `same("near-limit no-op")` |
| AC-3 | FR-001, FR-004 MCP | chart_noop.cmake:86-107 |
| AC-4 | morph no-op, its note, overlaps the parent had, drum lanes | write_noop_overlap.cmake:59-100; chart_noop_receipt.cmake:84-132 |

Planted faults (fb5dd0b012 behaviour): candidate hashes in the receipt (fails :55); chart.write.size (fails `run(0)` at :81);
no refusal of an edit that makes two notes overlap (fails `run(5)` after the longer first note); the plant "overlap refusal on a no-op" can't be shown with this chart any more, because the read notes don't overlap; MCP candidate and no list (fails :84 via :87-88, and :91); a note that does not
compare with the parent (fails write_noop_overlap.cmake:99).

Low, not appended: the edge cases of an empty section written with --empty and of stale, locked or changed-protection
requests have no new test; the code keeps those checks before the no-op branch (1080-1109).

Outcome: converged for code and tests; no task appended. T015 (combined build, targeted tests, cli.cli_faults_bytes)
stays open by instruction. Runtime risks for T015: the two-pattern BASS fixture and the strict checker's view of
overlapping pattern notes (chart_noop_receipt.cmake:86-104); the MCP stdio line length of a full chart source.

The analysis (findings and coverage) that held this table moved out of the repository to C:/GIT/MidiGenesis-tmp/spec6-logs/gate-1-clean/MG-4141/analysis.md.
