# Quickstart: MG-2608

1. Build `midigenesis` (and for the MG-640 check `midigenesis_ws`, both MCP servers and `mg_repo_check`).
2. `ctest --preset agent-ninja-release -R "^(backlog\.r8_335\.ac01|docs\.song_album_guide_(mg640|negative))$"`
3. Expected: 3 tests pass; `song_album_sections: OK` and `song album guide: ... 0 defects`.
