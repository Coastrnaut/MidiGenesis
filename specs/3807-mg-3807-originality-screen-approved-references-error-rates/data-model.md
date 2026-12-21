# Data model: MG-3807

- **Entry of `sources`** (added fields):
  - `version`: the stated version (1 to 128 characters, one line), or `sha256:` and 64 hex digits
  - `version_source`: `stated` or `content`
  - `approval`: `own_work` (provenance "original") or `approved` (provenance "approved:...")
  - `approved_by`: the stated name (1 to 128 characters, one line); otherwise `not named`; for own work without a name
    `not needed: own work`
- **Entry of a reference list**: optional `version` and `approved_by`, with the same limits.
- **`error_rates`**:
  - `detector` {`name`, `version`, `outcome_rules`: the versions of the rules that decide the outcome of the mode}, `mode`
  - `basis`: planted synthetic pairs; not rates for real music
  - `threshold`: the threshold of the measurement (0.35); `threshold_matches`: whether this run used it
  - `false_hits` {`count`, `of`}: pairs without a copy that were a hit
  - `misses` {`count`, `of`}: pairs with a copy that were clear
  - `adjudication`: the rule that says what counts as a copy
- **Planted pair**: `kind`, `copy` (yes or no), a song and a reference.
