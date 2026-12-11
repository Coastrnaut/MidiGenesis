# Contract: obligations step and disposition rules

## `python -I manual/_env/docs.py obligations`
- Reads `manual/requirements/pilot-folders.txt` and the pinned commit from the first line of
  `manual/requirements/obligation-dispositions.tsv`.
- For each folder reads `spec.md` and `amendments/*.md` through git at that commit; never opens a working-tree file
  under `specs/`; refuses any folder name holding `holdout`.
- Writes `build/docs-inputs/obligations.tsv`; exit 0 on success, 2 on an unknown folder or commit.

## Rule check additions (`manual/_env/rules.py`)
- `--obligations FILE` and `--dispositions FILE`; rules `disposition-row`, `orphan`, `copied-acceptance`.
- Exit codes and output form as the MG-1171 contract; count line
  `obligations N, rows W, carried C, merged M, limitation L, retired R, requirements Q, orphans O`.

## Metamodel
- Version 3 with a change note naming MG-1177; version 1 and 2 fixtures still pass.
