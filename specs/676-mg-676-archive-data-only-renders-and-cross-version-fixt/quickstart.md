# Quickstart: MG-676

1. Build Release (agent-ninja-release).
2. `ctest --preset agent-ninja-release -R "^(core\.r6_archive_data_only|core\.r6_archive_cross_version)$"`.
3. By hand: `midigenesis_ws import tests/fixtures/r6/main/songs/main-01.mgl --into p`,
   `midigenesis_ws studio export --project p --format archive --out out --json`; open `out/song.mgarchive` with any
   ZIP tool: `renders/index.json`, `renders/rev_*.mid` (plays in any MIDI player), `renders/rev_*.notes.json`.
