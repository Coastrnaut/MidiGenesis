# Research: MG-3515

## R1 Separate summary file versus new report fields
- Decision: separate opt-in summary file.
- Rationale: check.cmake:82-87 compares the pass report byte for byte with expected-pass.json; new report fields would break the gated MG-1153 test.

## R2 Share representation
- Decision: integer parts per million, rounded down, plus the raw over_bound and compared counts.
- Rationale: canonical JSON with integers only; the exact ratio stays recoverable.

## R3 "Every recorded call"
- Decision: `--expect-calls N` refusal; research passes the record count of its runs.
- Alternatives: reading run folders directly (rejected: out of scope, the writer already exists, MG-1330).
