# Research: MG-744

- Decision: no merge commit. Rationale: `git merge-base --is-ancestor 4effd7d0 main` succeeds (merged by 1fe09d72,
  2026-12-03). Alternative: an empty merge (impossible: git reports "Already up to date").
- Decision: tempo `merged`. Rationale: 68d69280 (implementation after the red phase e0ccb5c0) is an ancestor of main via
  1fe09d72; `core.prompt_tempo` and the `cli.prompt_tempo_*` tests run in the Release suite. Alternative: `excluded`
  (would contradict the repository).
