# Research: MG-5331

## R1. Where the errors are added

- Decision: in the lint library, called by the command and the MCP tool.
- Rationale: the MCP tool had the right answer and the command did not, because the code stood in one of them only.
- Alternatives: copy the loop into the command (the two answers can drift apart again); let `lintPlan` run the plan check itself (a second
  strict compile for the command, and `studio plan lint` would count every error twice).

## R2. Which list of errors the command uses

- Decision: the merged list of the plan check (loading, stages, engine stage) with the errors that `--brief` adds.
- Rationale: this list decides the exit code today.

## R3. The committed answers of MG-750

- Decision: renew `unknown-chord.lint.json` and `fixable.lint.json` in `ok`, `errors` and `findings`; the check of `fixable` also reads `ok`.
- Rationale: both hold `"ok": true` beside `"validationOk": false`, which is the fault.
