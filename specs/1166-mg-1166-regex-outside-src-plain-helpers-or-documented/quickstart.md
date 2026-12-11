# Quickstart: validating MG-1166

1. Before converting a file, run its check or tool on its planted pass and fail inputs and keep the output hashes.
2. After converting, the same runs give the same hashes (`evidence/conversions.tsv`).
3. `governance.regex_budget` passes and prints the allowlist size (below the baseline).
4. `governance.regex_budget_negative` fails on each planted case except the test-data case.
5. `core.plain_text` unit tests pass.
