# Research: MG-1051

## R1 Engine placement
- Decision: new subcommand `release-checklist` in its own source file. Rationale: release_readiness.cpp is a byte-exact
  port (MG-857) with its own tests; F03 (MG-1087) retires it with an assertion map. Alternative: a new verb inside
  release_readiness.cpp (rejected: mixes two report schemas in one 1,454-line file).

## R2 Candidate and tree state
- Decision: the driver passes `--candidate $(git rev-parse HEAD)` and `--tree-clean yes|no` from
  `git status --porcelain --untracked-files=normal` (untracked files count as dirty: they can change a build).
  Records carry their own `candidate` and `tree_clean`. Rationale: repo_check starts no process.

## R3 File digests
- Decision: the bind mode copies each evidence file into `<evidence>/<area>-<kind>-<n>/` and records its relative path
  and SHA-256 (CMake `file(SHA256)`); the engine recomputes with the oracle SHA-256 already linked in mg_repo_check.
  Copying freezes the log the record refers to; a path outside the evidence folder is refused.

## R4 Tags (RR4)
- Decision: read `refs/tags/**` and `packed-refs` from `--git-dir` (the driver passes `git rev-parse
  --git-common-dir`, which also works in worktrees). Without `--git-dir` the report says `tags: not checked` and the
  authority area gets reason `tags not checked` (status not_run).

## R5 Status order
- Decision: blocker > stale > passed_on_rerun > unavailable > not_run > human_observed = technical_pass. Rationale: a
  worse fact about the same candidate is never hidden by a later pass (spec edge case).

## R6 Kind vocabulary
- Decision: kinds and allowed recorders live in the checklist file (`kinds` object), so MG-1052 adds
  `candidate_run`, `mutation_map` and `performance` by data plus their own checks. Human kinds (`human_task`,
  `host_report`, `rights_review`) allow `owner`; `research_signoff` allows `research`; `review_signoff` allows pm,
  research, qa, owner; technical kinds allow engineering.
