# Quickstart: verify MG-3699

1. Build: `cmake --build --preset agent-ninja-release --target mg_evidence` (through the build token).
2. Equivalence: `ctest --preset agent-ninja-release -R "core\.(review_modules|experiment_rows)_equiv"`; expect both pass.
3. Targeted: `ctest -R` over the experiment, review cli and `mcp.chart_cli_parity` tests; expect all pass unedited.
4. Planted run (by hand): MG-3696's planted funk-002 run before and after on the same binaries, compared with the
   masking of spec FR-006; expect no difference.
5. Re-record (only on purpose): `review_modules_equiv_test.py --record OLD_DIR f571f1fe9` with OLD_DIR a snapshot of
   the base revision's review folder.
