# Research: every-test audit record (MG-1163)

## R1. Census versus audit table: one home for sign-off

- **Finding**: the MG-1005 census already has review-like columns (`cases`, `assertions`, `consumers`,
  `safety_group`, `disposition`, `reviewer_1`, `reviewer_2`, `reason`) carried across runs with `--previous`.
- **Decision**: `tests/test-audit.tsv` is the one signed, versioned record (clarification 1). The audit tool reads only
  the census facts columns; it never reads the census review columns, and the census output is not changed (spec
  assumption). The census `needs_review` and `fingerprint` values are copied as facts so reviewers see when a signed
  test changed; re-review of changed rows is reported, not enforced, in this feature.
- **Alternatives**: sign in the census (rejected: the census is regenerated per build into a scratch folder and is not a
  versioned file).

## R2. Facts columns from the census

`name`, `config`, `platform`, `registration`, properties (`labels`, `run_serial`, `timeout`, `resource_lock`,
`processors`, `disabled`, joined as `key=value;...` in that order), `timing_s` as wall time, `fingerprint`,
`needs_review`. CPU time: the census has no CPU column; `cpu_s` is `unknown` unless `timing_kind` is `cpu`. Missing
timing gives `unknown` (Edge Cases).

## R3. Which configurations a check sees

- **Decision**: the check compares the table with the census it is given; rows of configurations not in that census are
  neither failed nor marked. `--write` marks `not in census` only for configurations present in the input. The CTest
  check runs on the configuration of the build it belongs to; other configurations are written with their own census
  (the Ninja and VS Release census inputs listed in quickstart).

## R4. Tier entries

- **Decision**: MG-1014's deferred pass (`_mg_tiers_apply` in tests/tiers.cmake) writes `<build>/tiers/entries.tsv`
  (`test\ttier\tdisposition`); `test-audit --check --tiers FILE` fails on any `extended` or `release` entry whose
  DISPOSITION is not an `AUDIT-NNNNN` id in the table. `fast` entries need no id (MG-1014 rule). MG-1014's planted
  examples (`R8-AUDIT-n` in tests/cmake/tiers_test.cmake) are configure-time fixtures, not real entries.

## R5. Governance rows (FR-008)

- **Decision**: for a test named in `tests/governance/dispositions.json`, the table's `consumers` and `mutation_group`
  cells hold `dispositions.json` (a reference) and the check requires the test to have a row there; the MG-1004 values
  are never copied.

## R6. Disposition vocabulary

`keep` (stays in the gate tier), `fast`, `extended`, `release`, `retire-candidate`, `unknown`. `unknown` keeps current
tier membership (FR-007, OD-R8-15). MG-1004's `undecided` maps to `unknown` for governance rows.

## R7. Id assignment

Next id = highest existing `AUDIT-NNNNN` + 1, in census order (configuration, then name) for new pairs; ids of rows
marked `not in census` are kept and never reused.
