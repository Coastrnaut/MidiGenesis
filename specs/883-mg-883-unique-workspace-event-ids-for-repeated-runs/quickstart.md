# Quickstart: MG-883

1. `midigenesis_ws import song.json --into P`
2. `midigenesis_ws studio branch create --name b1 --project P --seed 7 --clock 2026-01-01T00:00:00Z --json` -> exit 0
3. the same with `--name b2` -> exit 0 (before MG-883: exit 3, `ws.store.constraint`)
4. `ctest --preset windows-msvc-release -R "^(core\.ws_event_ids_per_run|cli\.r6_studio_pinned_rerun|cli\.r6_song_create_resume_pinned)$"`
