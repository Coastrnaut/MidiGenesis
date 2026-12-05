# MG-864 (R6-288) evidence summary

Revision under test: 1a564fb39 (branch feat/mg-864-perf-timing-campaign-cmake, main 73a2ec02b merged).

| Step | Command | Exit | Log (sha256) |
|---|---|---|---|
| Configure | `cmake --preset windows-msvc` | 0 | - |
| Release build | `cmd //c 'start /belownormal /wait /b cmake --build --preset windows-msvc-release -j 8 ...'` | 0 | - |
| Test-count check | `ctest --preset windows-msvc-release -N -R "^(governance\.r6_perf_runner_cmake\|governance\.r6_repo_check_batch_parity)"` | 0 | Total Tests: 2 |
| Named tests + docs.check | `ctest --preset windows-msvc-release -R "^(governance\.r6_perf_runner_cmake\|governance\.r6_repo_check_batch_parity\|docs\.check)$" -j 8` | 0 | named-tests.log (5c12260225644efeb8b592f847e264d117ad8da80efc957ac41e50456f7a78ae), 3/3 |
| Full Release ctest | `ctest --preset windows-msvc-release -j 8` (below normal) | 0 | full-release-summary.log (935a049b7c2d7ad47f1d16f9c71c4a47d2a9e424fe033fb0e085bdc26557d54d), 1332/1332 |
| Core-release build and tests | skipped (B6, gate covers) | - | - |
| Parity | old PowerShell runners beside the CMake runners | - | parity.md (288ca35e007b028bfec13dbdd71302205520fc3a076f07017f56137a3828950e) |

Earlier full run on the first merge (main c6b3a8f54) had 1331/1332: governance.r6_install_without_python failed on its
own (empty r6-281 fixture folders, fixed on main by chore 6fe9081a8); after merging that fix, 1332/1332. During a
loaded governance/docs run governance.r6_premerge_freshness failed once on load and passed alone (75.8 s).
