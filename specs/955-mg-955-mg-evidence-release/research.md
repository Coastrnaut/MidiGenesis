# Research: MG-955 release assemble/check

## R1 In-process steps vs child processes
- Decision: run-all as a child `mg_evidence run-all`; the other steps as library calls inside a `captured` scope that
  records the exit code, the first JSON document on the captured stdout and the last stderr line.
- Rationale: evidence.py:2673-2687 calls each command in-process; the step records (exit, outcome, error) depend on that
  capture. run-all stays a child because MG-950 isolates the driver.
- Alternatives: every step a child (rejected: error texts and timing change, more processes under load).

## R2 Citation interpreter
- Decision: `--python`, else MG_EVIDENCE_PYTHON, else `python` on PATH, started with `-I`; never recorded.
- Rationale: MG-950's interpreter rule; evidence.py used `sys.executable`, which the C++ tool does not have.
- Alternatives: a fixed path (rejected: machine path in records).

## R3 CLI reference
- Decision: MG-916's catalog page target with the found studio program; step name `cli-reference` kept.
- Rationale: evidence.py's cli-reference command is ported by MG-916; same cli.md bytes.

## R4 of-record result copy
- Decision: kept as evidence.py (copy RUN_FILES of `ran` entries into the results before the claims); tests reach it
  only on the planted root.
- Rationale: identity with the oracle; the results of record are produced only by the lead after MG-769.

## R5 No git
- Decision: the tool runs no git command at all.
- Rationale: the release hold (FR-006); evidence.py's release path runs none either.
