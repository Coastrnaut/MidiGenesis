# Quickstart: check MG-5235

Configure once (one new test file), then build `mg_studio_tests`, `mg_core_tests`, `midigenesis_ws` and `midigenesis_ws_mcp`. Run offscreen with a time limit:

```text
ctest --preset agent-ninja-release --timeout 900 -R "^(test_mg5235_ask_before_upgrade|test_mg4049_damaged_song_guard|backlog\.mg4049\..*|test_restore_upgrade_copy|backlog\.cap_0104\..*|test_mg4350_recovery_every_door|backlog\.mg4350\..*|core\.workspace_migration_safety_standalone)$"
```

Expected: all pass. Every song is made by the test from the committed version-10 archive, in the test's own temporary folder. No provider is contacted.

## The code before the feature

The commit with only the new test must build and fail in: `startWithSong`, `recentSong`, `otherSongStays`, `nobodyToAsk`, `commandLineSaysIt`, `toolServerSaysIt`.
It must pass in `presentAndNewSongs`, `heldOrDamaged` (nothing was asked there before either) and fail in `copyFails` only because the question is missing.

## By hand

1. Copy the folder of an older song. Start the studio with `--workspace <copy>` and press Esc: the song isn't opened, and the older program still opens the copy.
2. Start again and press Upgrade and open: `migration-backups` has one folder. Follow the guide's way back with the older program.
