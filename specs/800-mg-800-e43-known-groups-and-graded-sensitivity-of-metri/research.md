# Research: E43

- **Decision**: one `validity levels` call per (song, seed) with every construct and metric. **Rationale**: the
  command plants all constructs and reads every metric per piece; 108 calls instead of 972. **Alternatives**: one call
  per (song, construct, seed) (slower, same values).
- **Decision**: holdout folder as an analysis parameter; default folder only after `holdout verify` reports
  `verified`. **Rationale**: tests never touch the real holdout; the run of record cannot use an unverified set.
  **Alternatives**: a new runner option `--holdout` (changes the MG-666 runner contract for two entries).
- **Decision**: the construct map in the analysis source (mismatch 1). **Rationale**: frozen by the scripts hash the
  runner records; no metric code is read. **Alternatives**: a JSON file beside the analysis (one more file, same
  freeze).
- **Decision**: per-metric permutation p as a sign-flip test of the per-song signed rhos. **Rationale**: under shuffled
  level labels the per-song rho is symmetric about 0; the sign-flip test is the validated `permutation_test` method.
  **Alternatives**: re-ranking shuffled labels per song (same null, more code).
- **Decision**: stand-in holdout songs for the dry run are copies of main-set songs under stand-in names.
  **Rationale**: the MG-776 synthetic songs (two bars) have almost no eligible planting units.
