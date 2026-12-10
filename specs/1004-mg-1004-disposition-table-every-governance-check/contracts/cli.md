# CLI contract: MG-1004

## `mg_repo_check dispositions [--root DIR] --tests FILE [--table REL]`

- `--table` default `tests/governance/dispositions.json`.
- Output lines: `MISSING <test>`, `STALE <test>`, `BAD <test>: <field>` (defects); `NO-MUTATION <test>` (informational).
- Final line: `dispositions: OK (<N> tests, keep <a>, migrate-to-typed-data <b>, retire-candidate <c>, undecided <d>; <m>
  without a mutation group)` exit 0, or `dispositions: FAILED (<k> problems)` exit 1.
- Exit 2 with the path for: table or list missing/unreadable/not JSON, list not ctestInfo 1.x, zero governance tests.
- `--self-test`: `dispositions self-test: OK (<n> cases)`.

## `mg_repo_check run-honesty --log FILE --last REGEX`

- Output lines: `NO-ASSERTIONS`, `FAILED-CASE <name>`, `MISSING-LAST-CHECK (last line: <text>)`, `RETRY-PASS (<why>)`.
- Final line: `run-honesty: OK (<n> case lines)` exit 0, `run-honesty: REFUSED (<k> findings)` exit 1.
- Exit 2: log missing, or regex invalid.
- `--self-test`: `run-honesty self-test: OK (<n> cases)`.

## CTest

| Test | Pass expression |
|------|-----------------|
| governance.r8_dispositions | `dispositions: OK \(` |
| governance.r8_dispositions_selftest | `dispositions self-test: OK` |
| governance.r8_oracle_isolation | `oracle isolation: OK \(3/3 contaminated refused, 1/1 clean accepted, real list clean\)` |
| governance.r8_run_honesty | `run_honesty.cmake: all [0-9]+ cases ok` |
| governance.r8_run_honesty_selftest | `run-honesty self-test: OK` |
