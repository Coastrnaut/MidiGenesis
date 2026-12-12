# MG-691 (R6-069) studio album, export, analyze and metrics tests

What this is: the tests of the studio album, export, analyze and metrics commands.
How to run it: build the Release preset and run `ctest --preset windows-msvc-release`; the tests are listed below.

- `studio_album_export_check.cpp`: `core.r6_studio_export_manifest` (mode `export`) and `core.r6_studio_album`
  (mode `album`), Qt-free, in process on an in-memory persistent host.
- `r6_studio_analyze.cmake`: `cli.r6_studio_analyze` through `midigenesis_ws` (temporary project) and
  `midigenesis_studio_core`.

Fixtures: the frozen R6-004 songs `tests/fixtures/r6/main/songs/main-01.mgl`, `main-02.mgl`, `main-03.mgl` (MG-659;
LLM-written plans, provenance in tests/fixtures/r6/README.md). Album files are written by the tests from those songs.
