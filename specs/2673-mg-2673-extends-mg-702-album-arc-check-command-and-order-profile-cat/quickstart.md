# Quickstart: MG-2673

Build `midigenesis_ws` (agent-ninja-release), then:

```
ctest --preset agent-ninja-release -R "^(cli\.album_arc_recorded_rerun|cli\.r6_studio_album_arc|governance\.r6_order_profiles_frozen)$"
```

Expected: all pass; `cli.album_arc_recorded_rerun` prints `album_arc_recorded_rerun: OK`, the MG-702 golden is
unchanged.

By hand: import `tests/fixtures/r6/main/songs/main-01.mgl` into a project, `studio album create --file
tests/r6/album_arc/fixtures/falling6.json`, then `studio album arc --order-profile rise-v1 --suggest-order --json`:
`result.suggestion.score` 0, `applied` false.
