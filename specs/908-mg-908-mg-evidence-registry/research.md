# Research: MG-908

## D1 Index rows without `re.M`

- **Decision**: The experiments file is split into LF lines. evidence.py's INDEX_ROW is matched against each line
  with std::regex_match. The pattern is the same, with the `^`/`$` anchors implied by a whole-line match and the
  trailing `\s*` kept. Entry texts follow freeze.entry_texts: a `## Exx` line up to the next `## ` line, trailing LFs
  stripped.
- **Rationale**: std::regex has no portable multiline flag on every toolchain. A per-line match gives the same rows
  because INDEX_ROW never spans lines.

## D2 Byte-equal JSON

- **Decision**: Registry, check, order and selfcheck documents use MG-906's `pretty` form, which is Python's `dumps`
  with indent=2 and sort_keys. Transcript records use `compact-ascii`, which is studio.py `canonical`.
- **Rationale**: Both forms are already proven byte-equal by evidence.r7_skeleton.

## D3 Observer

- **Decision**: `mg_repo_check offline-probe watch --allow-loopback --timeout 120 -- <probe argv>`. Its JSON record
  supplies the endpoints, which are judged by the evidence.py `violates` rule. The record is written as
  selfcheck-probe.json as `{command: [name], endpoints, observer: {exit_code, samples, observer_error}}`.
- **Rationale**: The observer is the repository's MG-857 tool. mg_evidence starts it through the process helper and
  links nothing new.
- **Difference**: selfcheck-probe.json differs from Python's content (environment part, rule 5.3). Only the check's
  status and detail are compared.

## D4 Python oracle in tests

- **Decision**: tests/evidence/registry/oracle.py takes `<function> <args>` (check, write, order, reuse, selfcheck,
  verify, secret) and prints canonical JSON. selfcheck is called with the same probe command, so the outbound check is
  compared on status only.
- **Rationale**: It keeps the comparison in one place and is easy to delete in R.

## D5 Condition 9 inputs

- **Decision**:
  - The real registry and experiments file of the repository.
  - The real E35 dev run folders (MG-907 tests/evidence/equiv/real) arranged as a pipeline run folder for postflight.
  - The slot's real `--version --json` output for evidence_build.
  - A session recorded by `studio.py op plan` against the real studio host on dev inputs, for transcript verify.

  keys.txt lists each key the port reads. A key absent from every real fixture fails the test. Fields that no dev run
  emits before the freeze (primary.interval, primary.mde) are checked in the producer source instead (the runner's
  result check).
