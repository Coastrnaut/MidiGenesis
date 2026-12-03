# Quickstart: validate MG-626

Prerequisites: slot configured (`cmake --preset windows-msvc`, `cmake --preset windows-msvc-core`).

1. `cmake --build --preset windows-msvc-release -j 16` and `cmake --build --preset windows-msvc-core-release -j 16`.
2. `ctest --preset windows-msvc-core-release -R "mcp_authoring|mcp_song_workspace" -j 16` - the journey check prints
   the four calls (song.read, mgl.compile_candidate, song.export refused, song.export) and
   `mcp_authoring_check: OK`. The person's approval is a labelled test simulation through the service API.
3. `ctest --preset windows-msvc-release -R "mcp|candidate|workspace|cli\." -j 16`.
4. `midigenesis_mcp --print-catalog` equals `docs/mcp/tool-catalog.md` (CTest docs/mcp catalog check).
