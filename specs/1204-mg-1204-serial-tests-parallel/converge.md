# Converge: MG-1204 (outside reader)

Date: 2026-12-24. Commit: 8d6b3e0d23. Batch: groups-1378-g8. Outcome: **gaps** (3).

A test-harness change with no product behaviour: no CLI, MCP or studio caller applies (FR-007 forbids product code).
Registration read from tests/r6/operator/client/client.cmake:32-74 (shard 1 and the MG1204_SHARDS property),
tests/operator_shards.cmake:7-33 (shards 2..4, PROCESSORS 6, COST, own WORK and TEMP), included at tests/CMakeLists.txt:309.
Labels from ctest-8d6b-names.tsv / ctest-8d6b.json.

| Item | Where | Registered gate test | Promise text checked | Gap |
|------|-------|----------------------|----------------------|-----|
| FR-001 | client_parity.cmake:11-15, authored_replay.cmake:8 (`-DSHARD=K/N`, default 1/1) | cli.r6_studio_client_cli_parity, cli.r6_operator_authored_replay and their .shard2..4: all labelled cli;full;tier_gate, not in the gate (absent from join-r1-product.log) | - | **gap: not in the gate** |
| FR-002 | operator_shards.cmake:18-33 (names, PROCESSORS 6, COST, no RUN_SERIAL) | same 8 tests, `full` | - | (same gap) |
| FR-003 | case rule unchanged (test-name-map.md) | same, `full` | shard summary `shard`/`cases` not checked by a gate test | (same gap) |
| FR-004 | tests/gui/test_review_hub.cpp: 20 QTRY_COMPARE | test_review_hub (tier_gate, Passed) | - | **partial: test_review_hub has neither RESOURCE_LOCK qt-offscreen nor RUN_SERIAL (tests/studio_pages.cmake:68 sets only TIMEOUT; ctest json shows LABELS only)** |
| FR-005 | evidence/repeat-20.md, evidence/planted.md | n/a (one-time proof) | - | none |
| FR-006 | files as listed | n/a | - | none |
| FR-007 | no product, timeout or retry change seen | n/a | - | none |
| SC-001 | RUN_SERIAL removed from all three | - | - | none |
| SC-002 | evidence/repeat-20.md | n/a | - | none |
| SC-003 | evidence/counts.md | shard tests `full` | - | (FR-001 gap) |
| SC-004 | T013 open (after two gates, measured only) | n/a | - | **open: T013 unticked; the sharded checks now carry `full` and leave the gate's serial chain anyway** |

Money/privacy/lost work: none.
