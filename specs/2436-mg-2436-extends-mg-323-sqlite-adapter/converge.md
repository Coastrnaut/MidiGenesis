# Converge (first look by the group-2 builder; the converge that counts is the lead's named reader, 5b)

Date 2026-12-24. Commit: the group-2 branch after 79590acdb1 (feat/group-2-song-folder). Outcome: first look; the feature is
test-only (FR-004) and found no loss on the real path, so no product change. One gap against the template: the test opens the
store directly, not through a command.

Entry point of the upgrade: any write open of an old song, e.g. `midigenesis_ws compose DIR ...`
(src/cli_ws/ws_cli.cpp:2362 cmdCompose, :2444 openExistingForWrite, :831) or the studio's File > Open
(src/cli_ws/studio_host.cpp:84) -> src/workspace_qt/sqlite_store.cpp:2027 SqliteWorkspaceStore::open, :2062 openImpl,
:2190 migrate (:1784); the title is read back at :280. A read-only open (ws_cli.cpp:258, `info`, `history`) does not migrate.

| Item | Code | Registered test (`ctest -N`, labels) |
|---|---|---|
| FR-001 title byte-identical across downgrade, upgrade, reopen | sqlite_store.cpp:280 (title read), :1784 migrate | backlog.r8_163.ac01_unicode_title_after_migration (tier_gate), titleSurvivesUpgrade (mixed, emoji256) |
| FR-002 current schema, head and version hashes kept, integrity clean | sqlite_store.cpp:2190 | same test |
| FR-003 planted lossy copy rejected, title named | test-only (compareRecord) | same test, plantedLossyTitleRejected |
| FR-004 test-only unless a loss is found | no loss found (T006) | test_workspace_sqlite (tier_gate) still passes |
| SC-001 2 of 2 titles, 3 of 3 hashes | | backlog.r8_163.ac01 (test-2.log) |
| SC-002 1 of 1 planted copy rejected | | same |
| Product plant | spec-handover/planted-2436-title-read-latin1.patch | red log in spec-handover/MG-2436-plants-run-2026-12-24/ |

Acceptance (research template):

```
PATH   command: midigenesis_ws compose OLD_SONG --seed 7 --rounds 0  (any write open upgrades the song file)
INPUT  a song made at schema 4 whose title is "Cafe\u0301 夜曲 🎹" (and one of 64 x U+1F3B9, 256 bytes)
SEES   the command works on the song; `midigenesis_ws info OLD_SONG` shows the same title
STORED workspace.sqlite at the current schema; title bytes, head and every version hash unchanged
KILL   n/a in this feature (the migration is one transaction of MG-323)
NOT    a lossy title ("Caf? ?? ?") is named as different by the same comparison
TEST   backlog.r8_163.ac01_unicode_title_after_migration (gate tier) - opens SqliteWorkspaceStore, NOT the command: a gap
       against rule 1 of the template
```
