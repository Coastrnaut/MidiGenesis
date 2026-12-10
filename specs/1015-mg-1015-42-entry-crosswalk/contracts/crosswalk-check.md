# Contract: crosswalk check and retirement query

## Check

`cmake -DREPO=<repo root> [-DCROSSWALK=<tsv>] [-DREGISTRY=<json>] [-DFROZEN=<json>] -P tests/evidence/entries/crosswalk/crosswalk.cmake`

- Defaults: `CROSSWALK=<REPO>/tests/evidence/entries/crosswalk/entries.tsv`,
  `REGISTRY=<REPO>/scripts/experiments/evidence_registry.json`, `FROZEN=<REPO>/scripts/experiments/frozen.json`.
- Each problem prints one line `crosswalk: FAIL <id> <field>: <detail>` (`<id>` is `-` for file-level problems).
- Success prints `crosswalk: commits <verified|not verified>` and
  `r8_crosswalk: OK <n> rows; kit-operation <a>, invariant-tests <b>, retire <c>, research-decides <d>; pending <p>, approved <q>, rejected <r>`, exit 0.
- Any problem: exit non-zero (`message(FATAL_ERROR "r8_crosswalk: <k> problem(s)")`).

## Retirement query

Same command plus `-DRETIRE=<id>`. After the check runs (whether it passed or not) it prints exactly one answer
line: `crosswalk: retire <id>: allowed` or `crosswalk: retire <id>: refused: <reason>`. Exit 0 only when the check
passed and the answer is allowed; otherwise non-zero. So a missing row always gives the named refusal
"no crosswalk row" even though the coverage check fails for the same row.

## CTest

| Test | Command | Pass rule |
|---|---|---|
| evidence.r8_crosswalk | check on the committed file | exit 0 and `r8_crosswalk: OK 42 rows` |
| evidence.r8_crosswalk_selftest | `crosswalk_selftest.cmake` | exit 0 and `r8_crosswalk_selftest: OK` |
| evidence.r8_call_provenance | `mg_evidence_r8_call_provenance_tests` | exit 0, no `FAIL:` line |
