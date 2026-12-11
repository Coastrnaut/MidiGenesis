# Contract: needs rules (extension of the MG-1171 rule check)

## New options of `manual/_env/rules.py`
- `--workflows FILE`: check `manual/requirements/workflows.tsv`.
- `--inventory FILE`: check `manual/requirements/recovery-inventory.tsv`.
The MG-1172 docs command's `rules` step passes both.

## New rules
`need-source`, `need-uncovered`, `need-coverage-stale`, `workflow-step`, `inventory-row` (meanings in data-model.md).
Exit codes and output form unchanged from the MG-1171 contract (0, 1, 2; `file: record: rule: message`).

## Count line
After the findings: `needs N, linked L, none yet Y, workflows W, steps S, inventory observed O inferred I proposed P`.

## Metamodel
Version 2 with a change note naming MG-1176; older version-1 fixtures still pass.
