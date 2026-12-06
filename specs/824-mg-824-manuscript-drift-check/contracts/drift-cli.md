# Contract: evidence.py drift-check

`python -I scripts/experiments/evidence.py drift-check [--manuscript FILE] [--tables DIR]`

- Defaults: docs/lab/paper/manuscript.md; docs/lab/engineering/rounds/round6/evidence-release/tables/.
- Reads only; writes nothing.
- stdout: the report JSON (`outcome`: `clean` or `drift`).
- Exit: 0 clean or drift; 2 usage; 3 manuscript, tables folder or a referenced fragment or number missing.
