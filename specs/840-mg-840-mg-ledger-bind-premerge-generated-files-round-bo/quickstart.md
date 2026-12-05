# Quickstart: MG-840

```bash
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release --target mg_ledger
B=build/windows-msvc/tools/ledger/Release/mg_ledger.exe
$B premerge check --branch HEAD --base main      # expect OK or findings, < 10 s
$B premerge order feat/a feat/b
$B generated-files check                         # expect "generated_files check: OK"
$B round amend map                               # equal to round6_bootstrap.py amend-map
ctest --preset windows-msvc-release -R "^(governance\.r6_premerge_freshness|governance\.r6_merge_order|governance\.r6_ledger_lint|governance\.r6_generated_files_regenerated|governance\.round6_bootstrap|governance\.ledger_extend_negative|governance\.r6_ledger_cpp_bind_diff)" -j 8
```
Expected: 7/7 pass; never run `bind` or `round amend apply` against the real repository in a check.
