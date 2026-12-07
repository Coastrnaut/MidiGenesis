# Research: MG-952 rendering

## R1. Python text forms
- Decision: port `fmt` as `.6g` for floats (std::format "{:.6g}"; inf/nan as Python prints them) and Python str or repr
  for everything else: None, True and False; ints; strings bare at top level and single-quoted with Python's escape
  rules inside containers; lists `[a, b]`; objects `{'k': v}` in insertion order; floats inside containers in Python's
  shortest repr (std::to_chars shortest, with `.0` added for integral values and an exponent form like `1e-05`).
- Rationale: render_md calls fmt on coverage rows (objects or plain values) and on primary fields. Rows can be objects
  (repr).
- Alternatives: require analyses to emit only scalars (rejected: it changes registered analyses).

## R2. Key order
- Decision: the analysis step writes the report unsorted (MG-951 data model). Rendering reads it with an ordered parser.
  result.json is written by mg::Json, sorted, as write_json does.
- Rationale: result.json is sort_keys=True in Python, but repr inside result.md follows the analysis's dict order.

## R3. Wording guard and deviation report
- Decision: call MG-915's wording library on the rendered text and append `wording guard: result.md line {line}
  {rule} ({text})` per finding. Call MG-915's deviation report with run_inputs over the output folder and the
  in-memory manifest (raw_tables added first, as Python adds it before render_section), then merge_section.
- Rationale: one implementation of each rule (MG-915) serves the lint and the run.

## R4. Finish order and exits
- Decision: the run_experiment.py:1445-1481 order. An io failure exits 3 naming the folder relative to the root
  (declared). A non-finite value gives a technical failure, exit 5, naming the field (declared). A missing required key
  gives exit 5.

## R5. Inputs
- Decision: MG-951's planted-root dry runs (S and D), planted result JSON documents (P) for each branch, planted
  result.md texts (P), and the committed result.md files (read only, as the lint does). Never registered mode.
