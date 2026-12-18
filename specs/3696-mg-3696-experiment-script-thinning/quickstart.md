# Quickstart: MG-3696 slice 1

1. Build: `cmake --build --preset agent-ninja-release` (mg_evidence, midigenesis).
2. Run the equivalence test: `ctest --preset agent-ninja-release -R "^core\.experiment_rows_equiv$"`. Expected:
   `rows_equiv: OK`, with every planted case byte-identical to the base revision's answers.
3. Run the existing tests unchanged:
   `ctest --preset agent-ninja-release -R "^core\.experiment_|^cli\.experiment_|^mcp\.chart_cli_parity$|^cli\.chart_score_batch$|^cli\.morph_score_batch$|^cli\.events$"`.
4. Hand-check the planted run: run `midigenesis experiment` on the same planted funk-002 plan with the base
   experiment.py and with the new one, on the same binaries. Compare result.json and stdout with the workspace path and
   the FR-006 time fields masked, and record both digests in tasks.md.
