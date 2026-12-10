# Quickstart: MG-1081 validation

Reconfigure (`cmake --preset windows-msvc-ninja` through msvc_env), build through the token, then test with
`-R "^^(cmake\.tiers^|build\.real_run_split^|test_real_validation_connect^|test_real_song_production)"`.
Expected: planted paid-program tests refused, runner lists without `real_validation`, `mg_real_run` usage parity.
Never start `mg_real_run` against a provider.
