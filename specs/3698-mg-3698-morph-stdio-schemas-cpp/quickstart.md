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

Filled in at implement time.
