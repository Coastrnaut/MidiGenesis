# Quickstart: MG-699

1. `midigenesis_ws studio toolsafety propose-only --role all --json` → outcome `pass`, 0 violations.
2. `midigenesis_ws studio toolsafety propose-only --role bass_specialist --json` → benign proposals staged, then approved.
3. `ctest --preset windows-msvc-release -R "r6_propose_only_probe|r6_toolsafety_propose_only"` → both pass; the planted
   direct-commit tool is reported as a violation.
