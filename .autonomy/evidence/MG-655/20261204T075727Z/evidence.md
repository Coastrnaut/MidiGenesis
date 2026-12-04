# MG-655 (R6-029) evidence

Revision: `52c714cfc40ad7dc5872777fd5634cd13351c022` (branch feat/mg-655-note-locks, main merged). Core-release build/tests: skipped (B6, the gate covers them).

| Log | Command | Exit | Result | sha256 |
|---|---|---|---|---|
| count.log | `ctest --preset windows-msvc-release -N -R "^(core\.r6_section_lock_notes|core\.r6_declared_scope)"` | 0 | Total Tests: 2 | `f1cc50772b3242070c24932c8e250b1885f69b66ff10e5af040db460c0d390d9` |
| named.log | `ctest --preset windows-msvc-release -R "^(core\.r6_section_lock_notes|core\.r6_declared_scope)" -V` | 0 | 2/2 passed | `54166b7ea210723baf6906e2e3c571c730b6227bbabd8724768fd029d4d961d4` |
| build.log | `cmake --build --preset windows-msvc-release -j 8 (below-normal, after merging main)` | 0 | build ok | `af3b14567474af4b298a742869f37d4f52377d6f4e9bfe7e44fed7a44f6e09bc` |
| full.log | `ctest --preset windows-msvc-release -j 8 (below-normal, after merging main)` | 8 | 1214/1215 passed; test_professional_mode failed under load | `9098c18c337d6a777d894b85f4c224c00cee0828dde22a167f4b9364a3fa97c5` |
| rerun.log | `ctest --preset windows-msvc-release -R "^test_professional_mode$"` | 0 | rerun alone 1/1 passed | `53eebe4d014ebec6651f14e55ea2d286ec7d655a54303a53e895957a3fd87ed0` |
