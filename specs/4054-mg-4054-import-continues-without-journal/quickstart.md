# Quickstart: MG-4054

After a build of `midigenesis_ws`:

1. `midigenesis_ws import old.mgproj --into a --journal torn.mgj` (torn.mgj cut inside its first record): exit 0;
   "warning: torn.mgj: the journal holds no complete snapshot; only the project was imported"; `midigenesis_ws branch list a`
   shows main only.
2. The same with `--json`: `"ok": true`, `"recovered": null`, the warning in `warnings`.
3. `midigenesis_ws import --into b --journal torn.mgj`: exit 5, `ws.import.journal`; folder b does not exist.
4. `midigenesis_ws import old.mgproj --into c --journal missing.mgj`: refused; folder c does not exist.

The slot importTornJournalBesideProject in tests/workspace_qt/test_ws_cli.cpp runs these steps.
