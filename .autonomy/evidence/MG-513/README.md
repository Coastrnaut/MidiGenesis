# MG-513 Tempo and meter playback: evidence

Worktree agent run, 2026-11-30, on top of MG-512 (commit e0cfe0e). The playback-phase divergence ahead of MG-497..MG-511 is recorded in the MG-512 spec and plan.

- `red-phase-build.log`: `test_tempo_position` failed to compile (40 errors, for example C2039 `tickToMicros` is not a member of `mg::TimeMap`). The fixture, oracle and tests existed before the implementation.
- `configure.log` is in `red-phase-build.log`. `build-release.log`: Release build (/W4 /WX), with no warnings or errors. Debug is not built in worktrees.
- `ctest-release-targeted.log`: 37/37 passed. This covers `oracle.tempo_map` (an independent exact-fraction recomputation of all 35 probes and 18 inverse probes, plus a mutation self-test), `core.tempo_position_standalone`, `test_tempo_position` (fixture probes, rational round trip over 20 bars for every case, invalid positions, overflow refusal, double path within 1 µs, render onset after a tempo change), the transport tests including musicalPositionFollowsMap, the studio/workbench/preview suites, and the regression guards `test_core_model`, `test_export`, `regression.*`, `oracle.*`, `test_playback_library` and `test_audio_listening`. Existing outputs are unchanged (SC-004).
- `oracle-tempo-map.log`: a stand-alone oracle run.
- `core-configure.log`, `core-build-debug.log`, `ctest-core-debug.log`: the Qt-free core preset.
- `arch-check.log`, `research-check.log`: the architecture rules are clean. S481 and S085 (bibliographic only) now also inform MG-513.

Fixture provenance: `tests/fixtures/tempo_map/reference_v1.json` was generated with a scratch tick-by-tick accumulation (a different algorithm from the committed oracle's segment sums), and its key probes were checked by hand. The render onset check is offline-buffer evidence, not listening evidence.

Core-preset note: `ctest-core-debug.log` shows 222/223 passed (including `core.tempo_position_standalone` and `oracle.tempo_map`). The one test not run is `core.instrument_source_standalone`, an MG-514 red-phase test already registered in this worktree. Its implementation did not exist yet, so its executable was not built. That is not an MG-513 failure, and MG-514 records its own run.
