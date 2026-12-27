# Quickstart: MG-4384

Build: `--target mg_qt_tests midigenesis_ws_mcp midigenesis_ws` (after a configure).
Run: `ctest -R "^backlog\.mg_4384\."` through the test pool (`ctest -N` first).

| Check | Test | Planted fault (spec-handover patch) |
|---|---|---|
| propose refused with the words of `midigenesis_ws command`, database byte-identical | backlog.mg_4384.ac01_propose_refused | planted-4384-no-start-check.patch (no check at start and none before a write) |
| merge and promote refused the same way | backlog.mg_4384.ac01_merge_refused | the same patch |
| reading works, song.info names it, start-up line | backlog.mg_4384.ac02_reading_names_damage | planted-4384-reading-refused.patch (reading tools refused too) |
| damage after start is refused at the next write | backlog.mg_4384.fr003_recheck_before_write | planted-4384-no-recheck.patch (check at start only) |
| undamaged song unchanged | backlog.mg_4384.fr007_undamaged_unchanged | none (control) |

Damage: one changed byte in a stored blob, through a separate SQLite connection after the song is closed.
