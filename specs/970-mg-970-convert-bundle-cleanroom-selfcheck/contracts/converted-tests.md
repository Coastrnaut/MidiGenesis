# Contract: the twelve converted CTests (MG-970)

All: LABELS governance, TIMEOUT 900, PASS_REGULAR_EXPRESSION `r6_<name>: OK`, registered in tests/r6/experiments.cmake
inside `if(Python3_FOUND)` (unchanged), command `$<TARGET_FILE:mg_core_tests> <program> [mode] --mg-evidence
$<TARGET_FILE:mg_evidence> --midigenesis $<TARGET_FILE:midigenesis> --studio-core $<TARGET_FILE:midigenesis_studio_core>
--python ${Python3_EXECUTABLE}`. Values are copied from main after the last `git merge main` (chore C31).

| CTest | Program | Subject | Old file | Sites | Planted failing case (OK-line rule) |
|---|---|---|---|---:|---|
| governance.r6_bundle_canonical | r6_bundle_canonical | mg_evidence bundle | test_bundle_canonical.py | 9 | content part differs from golden-manifest.json (planted edited copy) |
| governance.r6_bundle_verify | r6_bundle_verify | bundle verify | test_bundle_verify.py | 10 | changed/removed/added entry, root, absent, text, no manifest |
| governance.r6_bundle_volatile_split | r6_bundle_volatile_split | bundle | test_bundle_volatile_split.py | 7 | volatile key in content part (planted) |
| governance.r6_cleanroom_compare | r6_cleanroom_compare | cleanroom | test_cleanroom_compare.py | 11 | candidate with planted edit vs compare-golden.json |
| governance.r6_cleanroom_planted_diff | r6_cleanroom_planted_diff | cleanroom | test_cleanroom_planted_diff.py | 14 | each planted diff class |
| governance.r6_selfcheck_planted | r6_selfcheck_planted | selfcheck | test_selfcheck_planted.py | 2 (loop) | each defect of planted-report.json |
| governance.r6_selfcheck_postflight | r6_selfcheck_postflight | selfcheck --phase post | test_selfcheck_postflight.py | 6 | missing result, attempts, deviations, outputs |
| governance.r6_selfcheck_preflight | r6_selfcheck_preflight | selfcheck --phase pre | test_selfcheck_preflight.py | 11 | changed entry hash, fixture, build, outbound probe |
| governance.r6_reproduce_rebuilds | r6_reproduce rebuilds | reproduce | test_reproduce.py | 30 (shared) | stand-in reproduce printing `differs` |
| governance.r6_reproduce_planted_difference | r6_reproduce planted_difference | reproduce | test_reproduce.py | (shared) | planted difference must be found |
| governance.r6_reproduce_timing_tolerated | r6_reproduce timing_tolerated | reproduce | test_reproduce.py | (shared) | timing beyond tolerance (planted) |
| governance.r6_reproduce_wrong_build | r6_reproduce wrong_build | reproduce | test_reproduce.py | (shared) | wrong build must be refused |

Output: one `FAIL <id>: <message>` line per failed check; `r6_<name>: OK checks=<n> [summary]` last and only when no
check failed (HA `Report`). Exit 0 or 1.
