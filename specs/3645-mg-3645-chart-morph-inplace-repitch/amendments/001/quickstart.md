# Quickstart: MG-3645 amendment 001

1. Build Release (agent-ninja-release, through the build token).
2. `mg_core_tests catalog_metadata_tool metadata-check <slot root>`. Expect `0 problems, snapshot fresh and compatible`.
3. `mg_core_tests catalog_metadata_tool metadata-selftest`. Expect `all N checks passed`.
4. Manual removal check (SC-002): delete one class row in a scratch copy of the root, run metadata-check, and expect
   `breaking against the baseline class <id>`. Record the result below.
5. Run ctest with the regex `^catalog\.f(04|05|10)`.

## Recorded results

Recorded 2026-12-18 on slot-6. The Release build used the build token.

- **metadata-check**: `metadata: 293 entries, schema 1, 0 problems, snapshot fresh and compatible`, with 31 rows
  against the fixed baseline.
- **metadata-selftest**: `metadata selftest: all 28 checks passed`. The three planted regeneration cases are among them.
- **Manual removal (SC-002)**: in a scratch copy of tests/catalog with the first row (expect_controlled_surprise)
  removed:
  - metadata-check printed `breaking against the baseline class expect_controlled_surprise: selector -> profile` and
    `1 problems`;
  - metadata-write printed the same change and `nothing written`, exited 1, and left metadata.json unchanged.
- **Re-tally (SC-004)**: census-report wrote 293 rows, with classes profile 204, other 86, action 2 and selector 1. These
  match the note in spec.md.
- **ctest `^catalog\.`**: 32/32 passed.
