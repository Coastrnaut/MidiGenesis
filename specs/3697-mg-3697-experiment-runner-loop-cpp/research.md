# Research: MG-3697 runner loop

## R1. What moves and what stays

- **Decision**: the C++ makes the decisions; Python does the work (spec, "Why the loop is split").
- **Rationale**:
  - The comparisons run review_queue.prepare, a Python review module that MG-3699 moves later.
  - Tests replace `ex.q.Pressure`, `Pressure.busy`, `ex.subprocess.run` and the `sleep` argument in Python.
  - A C++ engine fed by events can be replayed exactly.
- **Alternatives considered**:
  - The whole loop in C++, starting the Python helpers as processes. Rejected: it bypasses the test doubles and
    reverses the tooling direction.
  - The pool in C++ threads. Rejected: the work on those threads is Python.

## R2. Output order and identity

- **Decision**: Python owns the report, the rows and the rounds. The C++ answers with ordered edits on paths:
  - `set` and `update` (a key list in order);
  - `setdefault_from` (copy the keys of one row into another, skipping listed keys, in the source's order);
  - `copy` (a reference copy of a Python-owned value, for example the finalist fields or `decisions`);
  - `append`.
  The C++ keeps a mirror of the values for its decisions. It never writes back a sub-object that Python produced, such
  as a row's `delta`, `scores` or `acceptance`; it uses `copy` instead.
- **Rationale**:
  - stdout and the returned report are `json.dumps` with no sorting, so their bytes depend on insertion order.
  - The result files are canonical, but the stdout and the fixture's report are not.
  - mg::Json objects are sorted maps, so a C++-built dict would reorder keys.
- **Alternatives considered**:
  - Send the whole state as ordered text each step, as slice 1 does for single answers. Rejected: the cost grows with
    the run, and the row object identity of `report["decisions"]` is lost.

## R3. Clock and machine readings

- **Decision**: the step script reads the clock at the old points and sends each reading as `now`. The old points
  are:
  - the start;
  - each interruption check;
  - each dispatch cap;
  - each completion;
  - the checkpoint and save tests;
  - the verification start.
  CPU readings (`cpu_seconds`, `process_cpu`) are sent at begin and at each save. `wait_for_capacity` runs in Python
  and its `(why, waited)` is sent.
- **Rationale**: the recorder replaces `ex.time.monotonic` with a scripted list. Byte identity then needs the same
  number of reads in the same order. The replay test asserts that the scripted list is used up exactly.

## R4. Numbers

- **Decision**: the existing `pyRound` (pyfmt) gives `round(x, 4)` and `round(x, 3)`. `round(x)` to an int uses Python's
  half-even rule. `int(stop_at - now)` truncates toward zero. `max` and `min` keep Python's int or float type. Floats
  print with `pyFloatRepr`.
- **Rationale**: the time fields go into result.json, and with a scripted clock they must match exactly.

## R5. Exceptions

- **Decision**:
  - A worker's exception arrives as {type, text}. The C++ applies the old rule: `TimeoutExpired`, or text containing
    "timeout", "timed out", "budget" or "work incomplete", gives `budget`. Anything else fails the row with
    `text[:400]`, counted in Python code points.
  - A helper's exception during verification arrives the same way. It gives "reproof failed: " plus `text[:300]`.
  - A `require` failure inside the engine comes back as {"raises":"ValueError","message":M}, as in slice 1.
- **Rationale**: the stop strings and row reasons are part of the result.

## R6. Sessions

- **Decision**: `runner.begin` creates an engine and returns an id. `runner.step` feeds it, and `runner.end` frees it.
  The server holds engines in a map keyed by id. A stopped server loses its sessions, and the Python raises the slice 1
  RuntimeError.
- **Rationale**: arm.py makes several runs in one process. morph_stdio makes one run per tool call.

## R7. Prologue order and pre-server errors

- **Decision**: the prologue keeps its check order. Before `runner.begin`, Python runs:
  - `main()`'s argument parsing and JSON loading;
  - `run()`'s `safe(root)`.
  Everything after that is driven by the engine, in the old order: the `max_wait` check, then calls to `budget_for`
  (it stays a Python function, because tests import it), the minimum_gain check, `expand`, `check_groups`, the
  workspace identity, the lock, `normalized`, the `cov.requested` calls, `cov.expected`, `original_scores`, the intent
  and build pins, and then `entry` per choice. Python-only steps are call actions. The pure checks between them are in
  C++, with the old messages.
- **Rationale**:
  - The first failing check decides the error message, so the order must not change.
  - entry_points_test runs with an empty bin dir, so its expected errors must appear without the server.
  - The `--status` check on an empty workspace loads JSON first, as before.

## R7: Reaching the rows decisions (implementation)

- **Decision**: the engine calls experiment.py's rows wrappers through call actions; it does not link experiment_rows
  directly.
- **Rationale**: the wrappers' answers are Python dicts whose insertion order reaches the report bytes. The engine
  holds mg::Json objects, which are sorted by key, so a direct call would change the output order.
- **Alternatives considered**: calling experiment_rows in C++ and sending the answers as ordered text. Rejected: it
  doubles the order bookkeeping, and the wrappers already exist and are tested by core.experiment_rows_equiv.
