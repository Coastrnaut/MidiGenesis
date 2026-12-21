# Quickstart (MG-3838)

1. Windows or Linux: build `mg_core_tests`; run `ctest -R "^core\.util_(save_full_flush|save_cut_off|save_atomic_faults|save_atomic_kill|replace_file|place_new_file)$"`.
   Expected: all pass; on Windows the two new tests print that they were skipped; on Linux full_flush shows 0 full flushes.
2. macOS (the Mac lane, this commit): the same command. Expected: full_flush passes with at least 2 full flushes per save and the planted
   plain-only save rejected; cut_off passes.
