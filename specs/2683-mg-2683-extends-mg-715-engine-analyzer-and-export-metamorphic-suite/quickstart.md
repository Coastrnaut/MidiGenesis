# Quickstart: core.r6_mt_song (MG-2683)

From the slot root, through the build and test tokens:

```text
cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_core_tests
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -DSLOTS=3 -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^core\.r6_mt_(song|engines|export)$"
```

Expected: `core.r6_mt_song` passes with `r6_mt_song_check: OK`; the MG-715 suites pass unchanged.

Regenerate the record after an intended engine change (review the diff of `verdicts.json`):

```text
build/windows-msvc-ninja/Release/mg_core_tests.exe r6_mt_song_check tests/r6/metamorphic/song/pairs.json tests/r6/metamorphic/song/verdicts.json --write
```
