# Quickstart: MG-964

Prerequisites: the commands of plan.md's verb table on main, MG-962 `Report status: complete`, a Release build.

1. `ctest --preset agent-ninja-release -R "^(research\.r7_evidence_slim|governance\.r6_journal_resume|governance\.r6_bundle_canonical)$" --timeout 900` -> all pass; `r7_evidence_slim: OK`.
2. `ctest ... -R "^governance\.r6_(cli_reference|bundle|journal|selfcheck|pipeline)" -j 8` -> pass.
3. `ctest ... -R "^governance\.r7_thin_wrappers$"` -> no evidence.py logic site outside exemptions.
4. `git diff <old rev> -- scripts/experiments/frozen.json scripts/experiments/multiplicity_registry.json scripts/experiments/evidence_registry.json docs/lab/experiments` -> empty.

All builds and ctest runs go through cmake/build_token.cmake at below-normal priority.
