# Data model: MG-845 (R6-269)

- Verdict: exit code (0, 1, 2), defect lines (prefix per check, see plan Assumptions), summary line.
- Planted case: name (the former harness test name), mutation of a temporary copy, expected exit and needle.
- Parity record (`tests/repo_check/parity/r6-269.json`): per check `check`, `tests`, `replaces`, `cases[]` with `case`,
  `old` and `new` = {exit, defects, defects_digest (first 16 hex of sha256 of the sorted defect lines)}; one
  `current-tree` case per check that replaces files.
- Tool output (driver to checker): raw stdout file, exit code (number or CMake timeout text), stderr file, elapsed seconds.
