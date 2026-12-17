# Contract: coverage records and receipt (MG-3647)

## Morph (`morph.py`)
- Result field `coverage`: `{summary, receipt}`; `receipt` is `mg.coverage.receipt/1` (data-model.md).
- `--coverage-out PATH` also writes the receipt as canonical JSON (indent1) to PATH.
- The summary line is printed on standard error. Exit codes are unchanged.
- An empty edit scope still exits 2; its error JSON on standard error carries `coverage` with an `empty-scope` record
  (and `--coverage-out` is written).

## Experiment (`experiment.py`)
- Workspace file `coverage.json`: the receipt, rewritten with every `result.json` save.
- Result field `coverage`: `{summary, file: "coverage.json", sha256, status, lead_tested}`.
- Each scored decision row gains `actual_changes` (actual counts and lead facts from its review evidence).
- The summary line is printed on standard error by the command line. Exit codes are unchanged.

## Summary line
`COVERAGE <arm> <status>: tested <n>/<m> eligible lanes (<lanes>); untested <k>; missing <lanes>` followed by
`; LEAD-NOT-TESTED <lead>` when no tested record changed the lead, or `; lead <lead> tested (<n> events)`.

## Merge
`python -I coverage.py merge A.json B.json ... --out ARM.json`: same `parent_sha256` and `lead` required (exit 2 and an
error on stderr otherwise); prints the merged summary; records keep their ids prefixed by the input file stem.
