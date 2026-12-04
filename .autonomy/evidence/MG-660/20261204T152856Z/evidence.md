# MG-660 (R6-047) evidence

Revision (tree tested): cbbada897d778a32f56b955ba0a2f6b5b13c42a6 (branch feat/mg-660-privacy-redaction, main merged at cbbada89)
Slot: .claude/worktrees/slot-1; preset windows-msvc-release; below-normal priority, -j 8. Core-release: skipped in slot (B6, the lead gate builds and tests it).

| Step | Command | Exit | Log | sha256 |
|---|---|---|---|---|
| red phase build (before implementation) | `cmake --build --preset windows-msvc-release -j 8 --target mg_core_tests` | 0 | .autonomy/evidence/MG-660/red/red-phase-build.log | d108859d9a579482a9a684b1d8dfcdf5c627a5178e1a46747e4bc063faf4e136 |
| red phase named tests (expected to fail: 11/19 planted values leaked, bind checks failed) | `ctest --preset windows-msvc-release -R ^(core\.r6_tool_result_redaction\|core\.r6_loopback_bind_check)` | 8 | .autonomy/evidence/MG-660/red/red-phase.log | a754652d380db3dbe6991470c34a7013e2f53c914c022400a194529d13657647 |
| release build (first merge of main) | `cmake --build --preset windows-msvc-release -j 8` | 0 | .autonomy/evidence/MG-660/20261204T152856Z/build-release.log | 41b4318828112c83f8cab7e6aab0f572cea8784ad84cd6b239391194c77904be |
| test-count check | `ctest --preset windows-msvc-release -N -R ^(core\.r6_tool_result_redaction\|core\.r6_loopback_bind_check)` | 0 (Total Tests: 2) | .autonomy/evidence/MG-660/20261204T152856Z/count-check.log | 608ca71d43ad587bbe957d73b780d4ee77260169dc0e91135849c6bed5748a98 |
| named tests on the final build (2/2 passed; leaked 0 of 19 planted values) | `ctest --preset windows-msvc-release -R %R6RX% -j 8 -V` | 0 | .autonomy/evidence/MG-660/20261204T152856Z/named-tests.log | b5d05adf29ff2b93d04015905127c53ae21d9a6254078371d81277e71b232cf4 |
| release build after final merge of main | `cmake --build --preset windows-msvc-release -j 8` | 0 | .autonomy/evidence/MG-660/20261204T152856Z/build-release-final.log | 4d3f35cb8376631b4bcf348a5e37fcf4a74394f2c9468debb60ed67917aa3c73 |
| full Release ctest after final merge (1236/1237; only ux.studio2_first_song failed, under load) | `ctest --preset windows-msvc-release -j 8` | 8 | .autonomy/evidence/MG-660/20261204T152856Z/ctest-release-full.log | c4eb14d1285ad8963da4ea3e80c38515eae46e3b26f1577c6eb1641a8dddda8d |
| load failure rerun alone (1/1 passed) | `ctest --preset windows-msvc-release -R ^ux\.studio2_first_song$` | 0 | .autonomy/evidence/MG-660/20261204T152856Z/ctest-rerun-alone.log | 0dfd30d987c4ec5257a3e8ebf1aca02ea9e2d51b92f23dad19283d4c60ffd91f |

Fixtures and logs contain only invented fake values (no real credential).
