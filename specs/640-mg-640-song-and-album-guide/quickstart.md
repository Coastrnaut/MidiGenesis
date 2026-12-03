# Quickstart: validate MG-640

Prerequisite: Release build (`cmake --preset windows-msvc`, `cmake --build --preset windows-msvc-release`).

1. `ctest --preset windows-msvc-release -R "^docs\.song_album_guide"` -> both tests pass
   (`song album guide: ... 0 defects`; `selftest: all N defects detected`).
2. `ctest --preset windows-msvc-release -R "^(governance|docs)\."` -> all pass, including `docs.check` (links and
   mg-verify blocks of the new page).
3. Read `docs/guides/song-and-album.md`: each stage names a command or tool; no quality claim.
