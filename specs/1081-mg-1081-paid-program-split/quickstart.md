# Quickstart: MG-1081 validation

Reconfigure (`cmake --preset windows-msvc-ninja` through msvc_env), build through the token, then test with
`-R "^^(cmake\.tiers^|build\.real_run_split^|test_real_validation_connect^|test_real_song_production)"`.
Expected: planted paid-program tests refused, runner lists without `real_validation`, `mg_real_run` usage parity.
Never start `mg_real_run` against a provider.

## Notes (2026-12-10, slot-5 agent)

- T009 (by hand, SC-003): `cmake --preset windows-msvc-ninja -B build/r8-off -DMIDIGENESIS_BUILD_REAL_RUN=OFF` (through
  msvc_env, configure only) exited 0; `build.ninja` holds no `mg_real_run` edge, still builds the `mg_real_validation`
  library, and the CTest file registers `test_real_validation_connect` and `test_real_song_production`. The temporary
  build folder was removed afterwards.
