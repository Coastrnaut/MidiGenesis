# Converge: MG-1283 (outside reader)

Date: 2026-12-24. Commit: 8d6b3e0d23. Batch: groups-1378-g8. Outcome: **gaps** (1).

Product paths to the up-front check (src/workspace/archive.cpp:319 `exportArchive`, :357 refusal `ws.archive.path_too_long`,
:110-113 message with length, limit 259 and folder):
- CLI: `mg_ws export --format archive` src/cli_ws/ws_cli.cpp:731 (format) -> :901/:908 `exportWholeSong` -> archive.cpp:319; exit
  class mapped at ws_cli.cpp:866.
- studio CLI / client: src/cli/studio/studio_core.cpp:248 (exit mapping), src/cli/studio/studio_album_export.cpp:463.
- Studio window: src/gui/mainwindow.cpp:1050 (Export portable archive) -> :3113 -> src/gui/document.cpp:1850 -> archive.cpp:319.

| Item | Caller | Registered gate test | Promise text checked | Gap |
|------|--------|----------------------|----------------------|-----|
| FR-001 | as above | cli.studio_client_archive_deep_path (cli;tier_gate, Passed); cli.archive_deep_path (tier_gate, Passed) | code checked (archive_deep_path.cmake:123, client_archive_deep_path.cmake:41-50) | none |
| FR-002 | archive.cpp:110-113 | cli.archive_deep_path (Passed) | length, limit and folder checked (archive_deep_path.cmake:127; client script :52) | none |
| FR-003 | client and CLI on the same planted project | cli.studio_client_archive_deep_path (Passed) | - | none |
| FR-004 | archive.cpp:95-106 (only over the limit) | cli.archive_deep_path sweep (Passed) | - | none |
| SC-001 | | cli.studio_client_archive_deep_path (Passed) | - | none |
| SC-002 | | both tests (Passed) | - | none |
| SC-003 | | short-path archive tests pass; the MG-752 parity suite cli.r6_studio_client_cli_parity is labelled cli;full;tier_gate, not in the gate | - | **partial: parity suite not in the gate** |

T005 (audit row): the row exists at 8d6b3e0d23 (tests/test-audit.tsv:2513); the box stays unticked (not this reader's to tick).
Money/privacy/lost work: none (the refusal comes before anything is written, studio_core.cpp:248 comment).
