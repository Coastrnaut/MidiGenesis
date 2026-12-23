# Quickstart: MG-3474

```text
cmake -P cmake/msvc_env.cmake -- cmake --preset windows-msvc-ninja
cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -DMAX_WAIT=3000 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_qt_tests
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -DSLOTS=3 -DMAX_WAIT=3000 -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^(backlog\.mg3474\.|test_mg3474_redaction_parity$|test_fault_consent_race$|core\.redaction_parity$)"
```
Expected: all pass; ac01 prints `planted fault (surface skips the personal term): caught (consent_preview_planted)`.
