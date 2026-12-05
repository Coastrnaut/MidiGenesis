# MG-849 (R6-273) evidence summary

Revision tested: `dbb511e50` (branch feat/mg-849-checks-user-guides, after the final `git merge main`, which brought in MG-865
and the studio-pages flake fix). An earlier merge (34adcc243) resolved scripts/guide_facts_check.py (deletion kept; see
parity.md, post-merge re-check). Build: `cmake --preset windows-msvc` then `cmake --build --preset windows-msvc-release
-j 8` at below-normal priority: exit 0, 0 compiler warnings. Core presets: skipped (B6, gate covers).

| Log | Command | Exit | Result | sha256 |
|---|---|---|---|---|
| named-tests.log | `ctest --preset windows-msvc-release -R "<10 named tests + docs.guide_facts_negative + governance.r6_repo_check_helpers>" -j 8` | 0 | 12/12 passed | d6260bccb19afb9632f673d2ff3e8a7ed90b6bc9b48ec4675c27ea7d0e5f31cc |
| full-release-ctest.log | `ctest --preset windows-msvc-release -j 8` (below normal) | 8 | 1329/1330 passed; 1 failure due to load (below) | 6d0c7829f6a42c38b209ae55df68c0bd5718a30ab8a84adbe8edb64f23688030 |
| rerun-load-failures.log | `ctest --preset windows-msvc-release -R "^governance\.r6_premerge_freshness$"` | 0 | 1/1 passed alone | 5b588b6ee4ff5d93f81ec7cfaa9ec7768c7d0afa9f50deaf4e5c0ce9d0731e73 |

Failure due to load in the full run (outside this batch; passes alone): governance.r6_premerge_freshness, timing case
`repository_head_fast` took 12 s against its 10 s limit under -j 8. (The run before the final merge showed the same test plus
governance.r6_ledger_cpp_record_diff case 17-extend-append, which also passed alone.)

Count check: `ctest --preset windows-msvc-release -N -R "<10 named tests>"` gives Total Tests: 10.
CTest names: this change adds and removes none (ctest-names-before.txt vs ctest-names-after.txt: ctest-names.diff
empty, 1329). After the final merge 1330 (ctest-names-after-merge.txt): the one extra name,
governance.r6_owner_tools_cmake, comes from main (MG-865).
Parity: parity.md (82/82 cases equal, plus a post-merge re-check of guide-facts against main's script).
User-home paths: none in the committed evidence (logs redacted to %USERPROFILE%).
