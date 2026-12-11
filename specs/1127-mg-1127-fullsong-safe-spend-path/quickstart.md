# Quickstart: FS-A fullsong safe spend path

All runs below are mock or dry runs; none reads a key file or sends a paid request.

Build (slot): `cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmd //c "start /belownormal /wait /b
cmake --build --preset agent-ninja-release & call exit %^errorlevel%"`.

Tests (one regex per call through the test pool):

| Test | Proves |
|---|---|
| `fullsong.fsa_mock_route` | US1: five window scripts, both variants, spy 0 |
| `fullsong.fsa_dry_run_w` | US2: real-input W per cell, hand arithmetic, T >= P, spy 0 |
| `fullsong.fsa_song_cap` | US3: song cap 1 send then `real.song_cap`; credit gate 0 sends; start refusals |
| `fullsong.fsa_strict_options` | US4: bad-value table exit 2, recorded values accepted, `--key-file` refused |
| `fullsong.fsa_resume_identity` | US5: no resend of the uncertain request (both variants); defaults-identity golden |

Regression: `test_real_validation_authz`, `test_real_validation_budget`, `test_real_validation_leaks`, `^gen\.`,
`^(governance|docs)\.`.

Golden capture (once, before the code change): `MG1127_WRITE_GOLDEN=1` with `fullsong.fsa_resume_identity` writes
`tests/fixtures/mg1127/defaults-identity.json`.

## Results

(filled at implement)
