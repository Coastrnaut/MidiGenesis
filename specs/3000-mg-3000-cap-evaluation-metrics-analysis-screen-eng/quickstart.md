# Quickstart: MG-3000

1. Build (implementing agent, through the build token): `--target mg_core_tests midigenesis`.
2. Run: `ctest --preset agent-ninja-release -R "^(analysis\.song_context_|cli\.analyze_context$)"` - all pass.
3. By hand: `midigenesis analyze song.mgproj` shows `context` with `roles`, `keys`, `metres` and the three coverages ([contract](contracts/song-context.md)); `midigenesis analyze --all song.mgproj` has no `context`.
