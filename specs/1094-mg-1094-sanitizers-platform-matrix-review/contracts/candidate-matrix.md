# Contract: `mg_repo_check candidate-matrix`

Inputs: `--dir docs/lab/engineering/release/r8-candidate` `--sanitize-set tests/reliability/sanitize_set.txt`
`--suppressions tests/reliability/sanitizer_suppressions.txt` `[--tests <ctest json-v1 listing>]`.

Findings: `cell-missing`, `cell-no-log`, `row-commit`, `undeclared-skip`, `identity-claim`, `review-missing`,
`walkthrough-state`, `suppression-invalid`, `set-missing`. Exit 0 none, 1 findings, 2 unreadable input.
Offline; reads only the given files.
