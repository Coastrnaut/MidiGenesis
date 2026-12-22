# Quickstart: MG-2321

```
cmake --preset windows-msvc-ninja   (after adding the test file: the glob is CONFIGURE_DEPENDS)
cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_qt_tests
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -DSLOTS=3 -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^(backlog[.]r8_048[.]ac01|test_mg2321_batch_take_origin|test_playback_library)$"
```
Expected: all pass. Planted: with the MG-105 code (no take index or origin), backlog.r8_048.ac01 fails on the first
take-index comparison.
