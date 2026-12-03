# Quickstart: validate MG-639

1. Configure: `cmake --preset windows-msvc` and `cmake --preset windows-msvc-core`; the output shows
   `MidiGenesis: compiler cache absent` on a host without sccache.
2. Detection and guard tests: `ctest --preset windows-msvc-release -R "^build\."` and
   `ctest --preset windows-msvc-core-release -R "^build\."` (both pass; the cache-present scenarios use labelled stubs).
3. Project count: count `.vcxproj` entries in `build/windows-msvc/MidiGenesis.slnx` (expected at least 20% fewer than
   the 2305 before).
4. No behaviour change: diff `ctest -N` and `mg_*_tests --list` of a before tree and the after tree (identical); run
   the full Release suite and the core Release suite.
5. Timings: `scripts/build_timing.ps1` for both presets in fresh directories; results in
   `.autonomy/evidence/MG-639/`. On an idle machine the lead can rerun the `ctest` step to compare with 500 s.
