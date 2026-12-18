# Quickstart: MG-3645 amendment 001

1. Build Release (agent-ninja-release, through the build token).
2. `mg_core_tests catalog_metadata_tool metadata-check <slot root>`. Expect `0 problems, snapshot fresh and compatible`.
3. `mg_core_tests catalog_metadata_tool metadata-selftest`. Expect `all N checks passed`.
4. Manual removal check (SC-002): delete one class row in a scratch copy of the root, run metadata-check, and expect
   `breaking against the baseline class <id>`. Record the result below.
5. Run ctest with the regex `^catalog\.f(04|05|10)`.

## Recorded results

(filled in after implementation)
