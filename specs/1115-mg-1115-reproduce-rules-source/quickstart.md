# Quickstart: MG-1115 validation (own build tree, dev fixtures)

1. `ctest -R "^evidence\.r7_reproduce(_tracks)?$"` -> pass; tracks output shows `rules.sha256` equal to the recorded base value and schema v2.
2. The tracks run includes: `--rules-file` pass, mismatched bytes fail with `evidence.validation.rules_pin`, working-tree rules file absent pass.
3. `ctest -R "^governance\.r8_reproduce_rules_readers$"` -> pass (0 open rows).
4. `ctest -R "^docs\.track_b_runbook$"` -> pass.
