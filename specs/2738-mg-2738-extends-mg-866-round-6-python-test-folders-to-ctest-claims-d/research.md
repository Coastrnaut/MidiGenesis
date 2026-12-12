# Research: MG-2738

- **Finding** (tests/repo_check/parity/mg-866-*.json, 2026-12-12): negatives per check - claims-docs 23/28,
  style-band-sources 7/9, journey-record-hygiene 4/5, known-answers 2/4 (selftest_only), studio-cli 0/3,
  holdout-sealed 41/46, fixture-manifest 23/27; every negative has exit 1 with defects >= 1 and a non-empty digest,
  or exit 2.
- **Finding**: the retired `tests/cli/studio/core/studio_cli_check.py` (242 lines at 5b7781f10^) raised `Fail` on a
  mismatch and planted nothing; the C++ `studio-cli` self-test plants 6 invalid envelopes with expected reasons.
- **Decision**: scope MG-866 only (clarification 1). Across all 113 recorded checks, 35 record no negatives and
  r6-276 has 5 exit-1 cases with 0 defects; those belong to other features.
- **Decision**: the empty-lines digest is the first 16 hex digits of sha256 of nothing, `e3b0c44298fc1c14`, as in
  every record's current-tree case.
