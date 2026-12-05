# MG-707 (R6-136) evidence, 2026-12-05 (feature agent, slot-6)

- branch: feat/mg-707-metamorphic-relations; build and full suite on c467bc080 (main abd0ade18e902588beab952a82a6fe7f6f22c9c3 merged); named tests and count check on 2f67d7cdc (later commits change specs/ docs only)
- core-release build/tests: skipped (B6, the gate covers windows-msvc-core-release)

| step | command | exit | log | sha256 |
|---|---|---|---|---|
| build-release | `cmake -DMODE=wait -P cmake/build_token.cmake -- cmd //c "start /belownormal /wait /b cmake --build --preset windows-msvc-release -j 8"` | 0 | build-release.log | 2704a7505c971b4f72ea8fcb7493968d246ad5dc66c46c89aed080e643b824c3 |
| count-check | `ctest --preset windows-msvc-release -N -R "^(core\.r6_metamorphic_transforms|core\.r6_metamorphic_inverse)" (Total Tests: 2)` | 0 | count-check.log | e7a24fa16a021045df5b4e95b100198106ff69942c7c8d8671850b0a9fbfdc90 |
| named-tests | `ctest --preset windows-msvc-release -R "^(core\.r6_metamorphic_transforms|core\.r6_metamorphic_inverse)" --timeout 900 -V (2/2 passed)` | 0 | named-tests.log | addd50f12bba642e5771e6b63339cb14e3cdeb35bd1916172e1db660f12ff6cc |
| full-release-ctest | `cmake -DMODE=wait -P cmake/build_token.cmake -- cmd //c "start /belownormal /wait /b ctest --preset windows-msvc-release -j 8 --timeout 900" (1321/1321 passed, 1 skipped)` | 0 | full-release-ctest.log | f73c539dd031cd40bef618ae5e8cb0690a55238194ffac0457fe9a3dd5a3b06c |
