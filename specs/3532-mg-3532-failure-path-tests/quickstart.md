# Quickstart: MG-3532 validation

1. Configure (`cmake --preset windows-msvc-ninja`) so docs.failure_paths is registered.
2. `ctest --preset agent-ninja-release -R "^docs\.failure_paths$" -V`: passes; the last line is
   `failure_paths: OK ...; 6 planted cases rejected`.
3. `ctest -R "^build\.tiers$"`: passes (the test is on the gate docs list).
4. Product guards: `ctest --preset agent-ninja-product` (tests/ and CMake files changed).

## Result

Run 2026-12-18 on feat/mg-3532-3535 (configure and Release build through the build token, 1155 steps, rc 0):

- tests/docs/failure_paths/failure-paths.tsv: 33 rows, 19 studio, 6 cli, 8 tools; 30 covered, 3 open (S-18 raster
  drawing fallback: no guide section; S-19 studio does not start for a missing DLL or platform plugin: no automated
  test; C-06 killed studio script: no guide section).
- docs.failure_paths: passed, `failure_paths: OK 33 paths (30 covered, 3 open); 6 planted cases rejected` (1.24 s).
- Targeted run (build/t3532.log): docs.failure_paths, docs.soundfont_limits, docs.jargon_check (plus negative and
  selftest) and build.tiers: 6/6 passed.
- `ctest --preset agent-ninja-product` (build/p3532.log): 100% tests passed out of 2386, 7 host skips (the same
  7 as the earlier MG-3529 run: build.parallel_compile, the two MusicXML XSD tests, three DAW evidence tests,
  fullsong.fsc_qualify_local).
