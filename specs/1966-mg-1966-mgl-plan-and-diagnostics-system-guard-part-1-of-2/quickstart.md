# Quickstart: MG-1966

Build (agent): `cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_core_tests midigenesis`

Test: `ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^(mgl\.(silent_span|precondition_parity|phrase_end_report)|ai\.plan_brief_precheck|cli\.mgl_phrase_ends)$"`

Manual:
1. `midigenesis mgl compile tests/fixtures/mgl/mg1966/silent_9_16.mgl --out x.mid` prints `song.silent_span: bars 9-16 ...`.
2. `midigenesis mgl validate tests/fixtures/mgl/mg1966/c_major.mgl --brief tests/fixtures/mgl/mg1966/brief_d_minor.json` exits 5 with `mgl.sem.brief_key_mismatch`.
3. `midigenesis mgl phrase-ends tests/fixtures/mgl/mg1966/two_phrases.mgl --json` shows two ends with the expected flags.
