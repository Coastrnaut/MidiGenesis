# Research: MG-951 `mg_evidence run --entry`

## R1. Where the analysis runs
- Decision: a child `python -I scripts/experiments/run_experiment.py analysis-step --state RUN_OUT/.mg-run/state.json`.
  The interpreter is `--python`, else MG_EVIDENCE_PYTHON, else `python` on PATH.
- Rationale: the scope keeps the analysis step as Python with a thin context (plan MG-951). run_experiment.py already
  holds the helpers the analyses import (MG-909 `write`, `S`, stats helpers; `sys.modules["run_experiment"]`).
- Alternatives: embedding Python (rejected: links Python into the Qt-free tool); a new Python module (rejected: the
  few-files rule).

## R2. How forwarded calls keep the Python record
- Decision: each Context method becomes `mg_evidence run step <kind> --run RUN_OUT --call FILE`. The call file is JSON
  holding the method's arguments. The step answers on stdout with JSON {exit, envelope | answers | stdout | bytes_path,
  error {type, message}}. The step appends attempts.jsonl with seq = previous line count + 1, and writes recorded files
  with call = previous listing count + 1.
- Rationale: the run folder is the state, so a crash between steps leaves a consistent folder, as with the Python
  Context.
- The JSON line form must equal Python's `json.dumps(rec, sort_keys=True)`: ", " and ": " separators, ASCII escapes
  (ensure_ascii=True), and floats in repr form. The canonjson helper gets a `python_dumps` mode with these rules, and it
  is tested on the real captured lines (condition 9).

## R3. Exceptions across the process boundary
- Decision: a step that fails with "no binaries for configuration" or "not a studio CLI program" exits 5 with
  error.type RuntimeError or ValueError and Python's message. ForwardingContext raises that type with that message, so
  Run.analyze's `analysis_error: <Type>` and the deviation text are unchanged.
- An exception inside the analysis is caught by the analysis step and written as {type, text}, where text is the last
  line of traceback.format_exception_only. The tool records it as the old runner does.
- When the step dies without writing analysis.json, the run ends not_run `analysis_error: analysis_step_failed`
  (declared, condition 5).

## R4. Poller hook
- Decision: `poll=True` runs `mg_evidence_poll run --timeout T -- <studio cmd>` (MG-915), passing the request on
  stdin. The poll report fields map to poll_process's block (endpoints, poll without the method texts, poller_start
  {attempts, retries}).
- Rationale: chore C16's order (the poller is ready before the command starts) is built into mg_evidence_poll.

## R5. Equivalence inputs (no-peek)
- Decision: a planted root (tests/evidence/run/plant_root.py) copies the wave 1 analyses, their case files and the
  entries file. It replaces tests/fixtures/r6/main/songs with synthetic MGL songs generated from non-registered seeds,
  and keeps the development fixtures. Both runners run it in dry mode with `--dev-bin` and a fixed clock.
- Rationale: section 1.3 forbids computing outcomes on the 24 R6-004 songs (I class), and the wave 1 analyses would
  compute them.
- Condition 9: every studio key the runner reads appears in captures from the real slot studio on these inputs.

## R6. Song keeping and the run id
- Decision: song_path and keep_song are ported byte for byte. Names are cleaned with `[^A-Za-z0-9._-]+` replaced by
  "-"; the `_2`/`_3` suffixes; sources named .project, .plan.json or the source suffix; index.csv written with
  Python's csv dialect (CRLF row ends, minimal quoting).
- Rationale: index.csv is compared byte for byte. csv.writer's default line terminator is \r\n.

## R7. Result validation order
- Decision: analysis error → cluster gate (clusters from the step's report, only when the method gate was checked)
  → result check → finish. These are run_experiment.py:1495-1519.
