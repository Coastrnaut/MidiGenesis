# MG-849 (R6-273) evidence summary

Revision tested: `2bd400488` (branch feat/mg-849-checks-user-guides, after the final `git merge main`, which brought in MG-850;
the conflict in tests/governance/CMakeLists.txt kept both pointer comments). An earlier merge (34adcc243) resolved
scripts/guide_facts_check.py (deletion kept; see parity.md, post-merge re-check). Build: `cmake --preset windows-msvc` then
`cmake --build --preset windows-msvc-release -j 8` at below-normal priority: exit 0, 0 compiler warnings. Core presets:
skipped (B6, gate covers).

| Log | Command | Exit | Result | sha256 |
|---|---|---|---|---|
| named-tests.log | `ctest --preset windows-msvc-release -R "<10 named tests + docs.guide_facts_negative + governance.r6_repo_check_helpers>" -j 8` | 0 | 12/12 passed | ae569e5a7d606509a8c7401b561c3beb141f3d78f483f730f711e378f87743de |
| full-release-ctest.log | `ctest --preset windows-msvc-release -j 8` (below normal) | 0 | 1330/1330 passed | b6d63e4c0d9189489c966405838d4874a9e21273b15740ffc74f151fe8ae7180 |

Earlier full runs, before the last two merges, had failures due to load in tests outside this batch, each passing alone:
governance.r6_premerge_freshness (a timing case over its 10 s limit) and governance.r6_ledger_cpp_record_diff (case
17-extend-append).

Count check: `ctest --preset windows-msvc-release -N -R "<10 named tests>"` gives Total Tests: 10.
CTest names: this change adds and removes none (ctest-names-before.txt vs ctest-names-after.txt: ctest-names.diff
empty, 1329). After the final merge 1330 (ctest-names-after-merge.txt): the one extra name,
governance.r6_owner_tools_cmake, comes from main (MG-865).
Parity: parity.md (82/82 cases equal, plus a post-merge re-check of guide-facts against main's script).
User-home paths: none in the committed evidence (logs redacted to %USERPROFILE%).
