# Quickstart (MG-3838)

1. Windows or Linux: build `mg_core_tests`; run `ctest -R "^core\.util_(save_full_flush|save_cut_off|save_atomic_faults|save_atomic_kill|replace_file|place_new_file)$"`.
   Expected: all pass; on Windows the two new tests print that they were skipped; on Linux full_flush shows 0 full flushes.
2. macOS (the Mac lane, this commit): the same command. Expected: full_flush passes with at least 2 full flushes per save and the planted
   plain-only save rejected; cut_off passes.

## Results 2026-12-21 (slot 5, Windows, Release, agent-ninja-release)

- Passed on Windows: core.util_save_full_flush (prints skipped, all counts 0), core.util_save_cut_off (skipped), core.util_save_atomic_faults, core.util_save_atomic_kill, core.util_replace_file, core.util_place_new_file, core.util_save_atomic_race.
- Not run here: AC-1 needs a macOS run of core.util_save_full_flush (expects at least 2 full flushes asked and the planted fsync-only save rejected) and the Linux run (0 full flushes, at least 2 plain flushes, planted save rejected; cut_off active).
