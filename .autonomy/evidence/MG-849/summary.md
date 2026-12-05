# MG-849 (R6-273) evidence summary

Revision tested: `7a98ff885` (branch feat/mg-849-checks-user-guides, after the final `git merge main`, commit 34adcc243).
Build: `cmake --preset windows-msvc` then `cmake --build --preset windows-msvc-release -j 8` at below-normal priority:
exit 0, 0 compiler warnings. Core presets: skipped (B6, gate covers).

| Log | Command | Exit | Result | sha256 |
|---|---|---|---|---|
| named-tests.log | `ctest --preset windows-msvc-release -R "<10 named tests + docs.guide_facts_negative + governance.r6_repo_check_helpers>" -j 8` | 0 | 12/12 passed | 0fbe794679e010d292173d551858b0a9b60cb3ad2551363265df2969d42485be |
| full-release-ctest.log | `ctest --preset windows-msvc-release -j 8` (below normal) | 8 | 1327/1329 passed; 2 failures due to load (below) | 3d57eb7a2767bf3e245c58ee4111f6e8056a2a5c6e754d81973d19bad7048476 |
| rerun-load-failures.log | `ctest --preset windows-msvc-release -R "^governance\.(r6_premerge_freshness\|r6_ledger_cpp_record_diff)$"` | 0 | 2/2 passed alone | fbd54f21611ded74d32c1e85d7ab472cdb442197d4e14733a5383b9e8f576f64 |

Load-related failures in the full run (both outside this batch, both pass alone):
- governance.r6_premerge_freshness: timing cases `repository_head_fast` (17 s) and `repository_slot_hook_args` (12 s) over
  their 10 s limit under -j 8 load.
- governance.r6_ledger_cpp_record_diff: case `17-extend-append` gave different py/cpp ledger copies under load.

Count check: `ctest --preset windows-msvc-release -N -R "<10 named tests>"` gives Total Tests: 10.
CTest names: 1329 after the merge, identical to ctest-names-before.txt (ctest-names.diff empty).
Parity: parity.md (82/82 cases equal, plus a post-merge re-check of guide-facts against main's script).
User-home paths: none in the committed evidence (logs redacted to %USERPROFILE%).
