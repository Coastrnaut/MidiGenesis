# MG-847 (R6-271) evidence summary

Revision tested: 88a65f202b77c48fe497b299f3caadaf9d603405 (branch feat/mg-847-checks-a11y-walkthrough after `git merge main` at 60a0d5b6c).

| Step | Command | Exit | Result | Log (sha256) |
|---|---|---|---|---|
| Configure | `cmake --preset windows-msvc` | 0 | ok | - |
| Release build | `cmake --build --preset windows-msvc-release -j 8` (below normal) | 0 | ok | - |
| Full Release ctest | `ctest --preset windows-msvc-release -j 8` (below normal) | 0 | 1328/1328 passed, 0 load reruns needed | full-release-ctest.log (025cd424531b1acc00d2e39de11184a91a478a9501d18ccf532549db8d133556) |
| Named plus related tests | `ctest --preset windows-msvc-release -R <15 names> -j 8` | 0 | 15/15 passed | named-tests.log (956abd9c0739fbe1cafbee1c51006b26b70512a165b9b21dd362bea148948f39) |
| Test-count check | `ctest -N -R "^(governance\.accessibility_review\|...\|governance\.r6_repo_check_batch_parity)"` | 0 | exactly the 7 named tests, no extra matches | - |
| ctest -N names | before vs after the three switches, and again after merging main | 0 | 1328 = 1328, ctest-names.diff empty | ctest-names-before.txt, ctest-names-after.txt |
| Parity | old Python vs mg_repo_check on current tree and every planted case | - | 77/77 identical | parity.md |
| Core release | - | - | skipped (B6, gate covers) | - |

Deleted after parity, each in the commit that switched its registration: scripts/accessibility_review_check.py,
scripts/owner_walkthrough_check.py, scripts/screenshot_inventory.py (`git ls-files` lists none). No Python harness
under tests/scripts/ drove these checks. Home paths in logs are redacted to %USERPROFILE%.
