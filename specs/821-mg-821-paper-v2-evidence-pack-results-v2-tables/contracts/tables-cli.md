# Contract: evidence.py tables

`python -I scripts/experiments/evidence.py tables [--root DIR] [--out DIR] [--family-table FILE]`

- Defaults: root = repository; out = <root>/docs/lab/engineering/rounds/round6/evidence-release/tables;
  family table = <root>/docs/lab/engineering/rounds/round6/evidence-release/family-table.json.
- Writes `<out>/<table-id>.md` per spec and `<out>/numbers.md`; nothing else; never under docs/lab/paper/.
- stdout: `{"outcome": "tables_written", "tables": N, "numbers": K}`.
- Exit: 0 written; 2 usage; 3 io (family table or table-specs folder missing, output folder not writable); 5
  validation (registry problem, spec with an unknown entry, field or schema, repeated spec id). On a non-zero exit no
  output file is written (every fragment is rendered before the first write).
