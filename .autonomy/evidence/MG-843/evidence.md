# MG-843 (R6-267) evidence

Revision tested: `119a6a17a` (branch feat/mg-843-oracles-part1; main 51984ce9d merged at 119a6a17a). Slot .claude/worktrees/slot-8.

| Step | Command | Exit | Log | sha256 |
|------|---------|------|-----|--------|
| configure | `cmake --preset windows-msvc` | 0 | - | - |
| Release build (belownormal, -j 8) | `cmake --build --preset windows-msvc-release -j 8` | 0 | build-release-final-tail.log | `4bf29083119bb103c4f8bedc5053b6679f2ae4c06563167a08410c95b46ceb21` |
| count check | `ctest --preset windows-msvc-release -N -R "^(governance\.oracle_independence\|governance\.r6_oracle_metric_family_parity)"` | 0 | Total Tests: 2 | - |
| named tests + oracle.metric_families | `ctest --preset windows-msvc-release -R "^(oracle\.metric_families\|governance\.oracle_independence\|governance\.r6_oracle_metric_family_parity)$" -V` | 0 (3/3) | ctest-named.log | `c9ba2adc1f07f92b19653035396f748d88c4f46375c7dc793937ad2919397397` |
| full Release ctest (belownormal, -j 8) | `ctest --preset windows-msvc-release -j 8` | 0 (1308/1308) | ctest-release-full.log | `829cb9242ac0d07acea2ff8faf058a174ecc5ea98ab66f4bd9c80f07b86d2a1f` |
| core-release build and tests | skipped (B6, the lead gate covers them) | - | - | - |
| test-name list before/after | `ctest --preset windows-msvc-release -N` | 0 | ctest-names-before.txt (1300), ctest-names-after.txt (1302), ctest-names.diff (+2 names only) | `11a7c6191a5e592acb8608dffd1ad7d09bc9319cdbaa49499dc9673d19c0f00e` |
| parity Python vs C++ | see parity.md | - | parity.md | `b90017168b3eee496108cb8a1e48dc0316bb2408ee3b7771896b61c6a5ef6ff0` |

Note: the before list was taken on 274242a9; the after list on the feature before merging 51984ce9d. The merged main added
its own tests (1308 in the full run); the MG-843 diff is exactly governance.oracle_independence and
governance.r6_oracle_metric_family_parity. Logs hold commands, counts and paths only (user name redacted); no credentials.

## Rerun after the final merge of main (d526a434f, merge 0f47b82f7)

| Step | Command | Exit | Log | sha256 |
|------|---------|------|-----|--------|
| configure + Release build | `cmake --preset windows-msvc`; `cmake --build --preset windows-msvc-release -j 8` | 0 / 0 | - | - |
| full Release ctest | `ctest --preset windows-msvc-release -j 8` | 0 (1310/1310) | ctest-release-full-final.log | `d8a653fff720f3dbfc17c92b9c11eb3157a6e39a2434116ea5045489a4d6183f` |
