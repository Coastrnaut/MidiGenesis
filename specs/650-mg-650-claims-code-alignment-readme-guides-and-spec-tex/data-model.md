# Data model: MG-650

## ReadmeStatus
- `round` (int): value after `<!--status:round-->Round `; expected = max N of ledger keys `round<N>`, 1 when none.
- `records` (int): value after `<!--status:records-->`; expected = number of ledger feature records.
- `breakdown` (map round -> count): each `<n> Round <K>` in the README; expected from the ledger `baseline_count`s.

## TriggerClaim
- `trigger` (enum name from `probeTriggerName`), `policy_class` (never | always | after_acceptance, from the case
  return expression), `phrase` (README phrase), `claimed_class`.
- Valid when every trigger has a phrase, the phrase is present and `policy_class == claimed_class`.

## DeterminismSection
- `bullets` of the guide section; `libm_files` (count of generator files with floating-point library calls).
- Valid when `libm_files == 0`, or ED1-ED3 hold.

## SpecAmendment
- `path` = specs/215-mg-215-genre-specialist/amendments/001.md, `commit` = 872a6615, `full_deviation` and
  `warn_deviation` (must equal song.h constants), `original_line_present` (bool).

## EvidenceRecord (claims-docs-check.json)
- `feature` MG-650, `revision`, `created_utc`, `checks[]`: {`name`, `command`, `exit_code`, `log`, `log_sha256`,
  `ok_line`}, `all_passed` (bool).
