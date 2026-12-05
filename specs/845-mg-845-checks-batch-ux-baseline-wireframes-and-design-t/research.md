# Research: MG-845 (R6-269)

- Decision: negatives as `--self-test` of each subcommand. Rationale: MG-836 precedent; keeps `ctest -N` identical.
  Alternative: one WILL_FAIL test per planted case (rejected: adds test names).
- Decision: tool runs in a `cmake -P` driver passing output/exit/stderr/elapsed to the checker. Rationale: the checker
  starts no process (MG-836 rule); `execute_process` and `string(TIMESTAMP %s%f)` are portable. Alternative: a CTest
  fixture test producing the file (rejected: adds a test name).
- Decision: batch-local header-only helpers for ordered JSON and XML. Rationale: `mg::Json` sorts keys, but the
  scripts render in insertion order; header-only avoids editing the shared helper list while MG-844 runs in parallel.
- Decision: generated-section wording changes after the parity run, in a separate commit. Rationale: parity compares
  the old and new checkers on the same unchanged tree.
- Decision: palette oracle becomes `design-tokens oracle --dump FILE`. Rationale: the reference implementation lives in
  the same subcommand and remains independent of the product palette code in src/pianoroll.
