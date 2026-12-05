# Data model: MG-851

- **Planted case** (`gov::Plant`): name, tree builder (copies of live inputs plus one mutation), expected exit code,
  needles (the expected rule prefix such as `ERROR H4 ` / `ERROR R5H2 `, or the expected message), extra args.
- **Verdict**: exit code, sorted defect lines (output minus summary lines), defect count, 16-hex sha256 digest.
- **Parity record** (`tests/repo_check/parity/r6-275.json`): batch `R6-275`, mg `MG-851`, per check: tests, replaces,
  cases[{case, old verdict, new verdict}]; must include a `current-tree` case.
- **Ledger input**: `features[]` (id, state, real_validation.state), `round3`/`round4`/`round5` blocks
  (baseline_count, new_count) as read by the old checks.
