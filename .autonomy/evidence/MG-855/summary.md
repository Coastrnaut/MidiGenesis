# MG-855 (R6-279) evidence summary

Revision tested: merge commit 199ba0ecd (branch feat/mg-855-checks-round4-5-docs after the final `git merge main`, which includes MG-849 and MG-851).

| Step | Command | Exit | Result / log |
|---|---|---|---|
| Configure | `cmake --preset windows-msvc` | 0 | |
| Release build | `cmake --build --preset windows-msvc-release -j 8` (below-normal) | 0 | |
| Full Release ctest | `ctest --preset windows-msvc-release -j 8` (below-normal) | 0 | 1330/1330 passed; full-release-ctest.log sha256 840e104463346b1fc82761b4e5361ad05933c4ee8972c7cb4d4e88af553523b7 |
| Named tests | `ctest --preset windows-msvc-release -R <the 10 batch tests, batch parity, helpers> -j 8` | 0 | 12/12 passed; named-tests.log sha256 793c040228fea7cab10f63d5ad6f40508b1eca1fece36c3f7c5e983ac6e951de |
| Parity | `python -I .autonomy/evidence/MG-855/parity_run.py <mg_repo_check.exe> out/mg855` (before deletion) | 0 | 71 cases, all equal; parity.md sha256 a37aadbadedd986ea72863b41c9fe09c35098387266caf72df6bcf0edc0c8a85. The current-tree rows are the old-side baseline (T002) |
| Batch parity red | governance.r6_repo_check_batch_parity while the replaced files existed | fail (expected) | red-batch-parity.log (16 DEFECT lines) |
| ctest -N names | before/after switch; after merging main | | 1330 = 1330, ctest-names.diff empty; ctest-names-after-merge.txt is identical to main's list (MG-849 after-merge list), sha256 318aea666f52c96ca8ed325cf90f82eb529bf0af127863ca3d8d9b242f175fbb |
| Count check | `ctest -N -R <section regex>` | 0 | count-check.txt: 11 tests (the 9 named plus the two `_negative` tests the unanchored regex also matches) |
| Portability | grep of the new sources | 0 hits | portability.log |
| Core release | | skipped (B6, gate covers) | |

`git ls-files` lists none of: scripts/panel_reference.py, scripts/prompt_kit_ab_check.py, scripts/songwriter_guide_ab_check.py,
scripts/round4_journeys_report.py, scripts/round4_accessibility_gate_check.py, tests/scripts/test_panel_reference.py (0 lines).

Logs are redacted: slot path shown as `<slot>`, any user profile path as `%USERPROFILE%`.
