# Data model: MG-1022

- Explicit input: `command`, `option`, `what`, `required` (true; stats power only in the `--entry` form). Source of truth:
  contracts/explicit-inputs.md (8 rows).
- Docs-reads check: scanned files (7, spec Clarifications); a finding is `DEFECT docs_read <file>:<line>: "<literal>"`.
