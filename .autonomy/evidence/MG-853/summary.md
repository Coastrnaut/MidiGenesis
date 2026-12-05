# MG-853 (R6-277) evidence summary

Checks batch: docs check, MGL grammar reference, release docs and online-offer docs ported to `mg_repo_check`
subcommands `docs-check`, `mgl-grammar-doc`, `release-docs` and `online-offer-docs`. Programs the docs check and the
grammar check run go through the job driver `tests/repo_check/drivers/r6-277-jobs.cmake` (`execute_process`), because
mg_repo_check starts no process. Revision: merge commit 5d54f06db (branch feat/mg-853-checks-docs-mgl-release, contains main).
Offline only, no provider, 0 USD.

| Step | Command | Exit | Log | sha256 |
|------|---------|------|-----|--------|
| Names before | `ctest --preset windows-msvc-release -N` (1330 names) | 0 | ctest-names-before.txt | 318aea666f52c96ca8ed325cf90f82eb529bf0af127863ca3d8d9b242f175fbb |
| Parity | `python -I .autonomy/evidence/MG-853/parity_run.py`: docs-check 21/21, mgl-grammar-doc 9/9, release-docs 24/24, online-offer-docs 10/10 equal; write-samples byte-identical | 0 | parity.md | 8a4e8ddf0846e7f209eb6d05cf1b13271a73a29e3e75b24e24a1bccb1f846fe2 |
| Red (planted) | each check broken once, its negative self-test fails, code restored | 0 | red-planted.log | ab73427ec53b3870b8cf7e87fa9921d09836e010b693a1b0e02839843a34ba60 |
| Names after | `ctest --preset windows-msvc-release -N` (1330 names), also identical after merging main | 0 | ctest-names-after.txt | 318aea666f52c96ca8ed325cf90f82eb529bf0af127863ca3d8d9b242f175fbb |
| Names diff | `diff before after` (empty) | 0 | ctest-names.diff | e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855 |
| Portability | grep for windows.h, Win32, COM, cmd, powershell, process calls in the new files (one hit: the driver comment stating the rule) | 0 | portability.log | d9ace752edb9b9ed24b7acf49184c83b31e05d02b2263c5228006147c1e249f4 |
| Count and named tests | prompt regex gives 8 (7 named + docs.check_negative, prefix match); 9/9 pass with governance.r6_repo_check_helpers | 0 | named-tests.log | b50bff44a628017aecd5e138145f769dcdead89c214bf7abfa54f156e5aaebb5 |
| Full Release ctest | `ctest --preset windows-msvc-release -j 8` below normal after the final merge of main (contains MG-849, MG-852, MG-854, MG-855): 1330/1330 (earlier merges: 1330/1330 twice, and 1329/1330 with governance.r6_premerge_freshness load timing passing alone) | 0 | full-release-ctest.log | 8fa1fafed84aa1664c8e9e529a718aa3325d4c02612de63b3ec5608b6b6da211 |
| Core Release | skipped (B6, gate covers) | - | - | - |

Deleted in the switch commit: scripts/docs_check.py, scripts/check_mgl_grammar_doc.py, scripts/release_docs_check.py,
scripts/online_offer_docs_check.py, tests/scripts/test_docs_check.py. Test names, pass expressions and timeouts are unchanged.
No user home paths in any file of this folder.
