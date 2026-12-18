# Quickstart: MG-3698 validation

Prerequisites: a Release build (`agent-ninja-release`), with its binaries copied out of the slot into a bin folder
together with the review package (`mg_offline_experiment` copies the Python).

1. **One-time old-against-new comparison (SC-001)**:
   - Before the adapter is thinned, run the planted request file through the old adapter. Run it with and without
     `--handoff-root`, and keep the reply lines.
   - After the change, run the same requests through the new adapter and compare the reply lines byte for byte.
   - Expected: 0 differing lines. The result is noted under "Evidence" below.
2. **Lasting tests**:
   ```
   ctest -C Release -R "core\.review_stdio|mcp\.chart_cli_parity|core\.experiment_(contract|entry_points)|cli\.morph_score_batch"
   ```
   All of them pass.
3. **Hand-run review scripts (SC-002)**: review_stdio_test.py, suggest_test.py, catalog_review_test.py,
   morph_batch_test.py, curve_edit_test.py and dual_mode_edit_test.py each pass with the bin folder as their argument.
4. **Size (SC-003)**: `wc -l scripts/experiments/review/morph_stdio.py` is below 426, and the file has no `PARAMS`,
   `SUGGEST_FIELDS` or `inputSchema` literals.

## Evidence

Implement-time evidence, 2026-12-18 (slot-7).

**One-time comparison.**
- The old adapter ran on its pre-change binaries (slot7-bin-3698-old) and the new adapter on the new build
  (slot7-bin-3698).
- Each side got the same 120 planted requests, once without and once with `--handoff-root`.
- `cmp` found the output files identical:
  - without handoff: sha256 prefix b8c8adb34ff17089;
  - with handoff: sha256 prefix 38b8a4d0bbda76ad.
- Both listings were included, so 240 of 240 reply lines are equal and 0 differ.

**Lasting tests.**
- `review_stdio_parity: 240 replies, 0 differ`.
- `review_stdio_check: OK`.

**Size.** morph_stdio.py went from 426 lines to 313. It has no PARAMS, SUGGEST_FIELDS or inputSchema literals.

**Ordering note (research R4).** The planted inputs included bad morph plans (cases 27 and 28). Their replies are
equal.

**Registered tests.** The targeted run gave 32/32 passed (log slot7-targeted-3698). It covered:
- core.review_stdio, core.review_stdio_parity, mcp.chart_cli_parity, cli.morph_score_batch;
- core.experiment_* (contract, entry_points and the rest), cli.chart_* and core.review_queue_unit.

**Hand-run review scripts (unregistered).** Each ran with the old bin folder (old adapter) and the new one:
- suggest_test and dual_mode_edit_test pass with the new adapter.
- Four scripts fail identically under old and new, so the failures predate this change:
  - catalog_review_test: line 43;
  - curve_edit_test: line 543;
  - morph_batch_test: "unexpected profile field or event";
  - review_stdio_test: line 129, "primary comparisons incomplete" (seconds=9).
- Run alone, the review_stdio_test outputs of the old and new adapters are byte-identical (`diff`).
- None of these failures involves a moved check: every failing call passed its argument checks and failed in the
  review work itself.

**After merging proto P18 (34cd0363b).**
- Two governed listings gained the new command. The studio action audit maps `midigenesis review-stdio tools` and
  `check` as legacy_lab (tests/cli/studio/audit/coverage-map.json), and the regenerated interface index lists them
  under MG-3698. Both generated references were rewritten with their write modes.
- The targeted run gave 37/37 passed (log slot7-targeted5): the set above plus the audit pair and
  core.r7_linux_build_part1.
- The product guards (`ctest --preset agent-ninja-product`, log slot7-product11) ran 2386 tests. The only failure was
  governance.interface_index, fixed by the regenerated index above. Its rerun with the selftest and the audit pair gave
  4/4.
