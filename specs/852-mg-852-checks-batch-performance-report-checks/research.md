# Research: Checks batch: performance report checks (MG-852, R6-276)

## R1 Where the Python semantics differ from naive C++

- Decision: reuse `tools/repo_check/helpers/py_json.h` (MG-845) for JSON values, equality, `str`/`repr`, `json.dumps`
  and float formatting; add only batch-local helpers in `checks/perf_report.h`.
- Rationale: the scripts depend on `json.loads` keeping int vs float, on `bool` being an `int` subclass in
  `isinstance(v, int)`, on `1 == 1.0`, on f-string float repr and on `json.dumps(indent=2)` for `gate.json`; py_json.h
  models all of these and is already proven by MG-845/862 parity.
- Alternatives: `mg::Json` from mg_core (no int/float distinction in output, no Python repr); a new helper (rejected:
  the brief asks to reuse helpers).

## R2 The PERSONAL regular expression

- Decision: hand-written scanner equivalent to `(?i)([a-z]:\\users\\|/home/|/users/[^/]+/|[\w.+-]+@[\w-]+\.[\w.]+)`.
- Rationale: `std::regex` ECMAScript `\w` is ASCII-only and its `icase` is locale-dependent; a scanner is exact for
  ASCII and follows the batch convention (non-ASCII counts as a word character, as `pystyle.h`).
- Alternatives: std::regex with an ASCII class (differs on non-ASCII); full Unicode tables (no consumer needs them).

## R3 Exceptions

- Decision: map uncaught Python exceptions (traceback, exit 1) to `py::Error` caught per report: stderr line, exit 1.
- Rationale: the verdict (exit code, stdout `ERROR` lines) stays equal; stderr is not part of the verdict.

## R4 Gate output

- Decision: build the summary as an ordered `py::Value` object in the script's insertion order and write it with
  `py::dumps(v, 2)`; render `gate.md` line by line.
- Rationale: byte-identical output is the acceptance test (SC-005); insertion order and float repr are the only risks.
- `f"{t:g}"` equals C `%g` (precision 6, trailing zeros removed, exponent `e+06`): `std::to_chars(chars_format::general, 6)`.
- `round(bytes / 2**30)` uses round-half-even: `std::nearbyint` in the default rounding mode.

## R5 Registrations and test names

- Decision: move the sixteen checker/record registrations into `tests/repo_check/batches/r6-276.cmake`, keeping the
  Qt condition around the memory-budget and startup-resume pairs; keep the smoke tests in `tests/performance.cmake`.
- Rationale: batch files are the per-batch convention of MG-836; names and presets' lists stay identical.

## R6 Callers

- `tests/perf/*_smoke.cmake` (6), `scripts/run-performance-gate.ps1` (MG-864 will replace it), `scripts/owner/
  owner-common.ps1`, `scripts/owner/gpu-console-check.ps1` (comment) (`docs/lab/owner/owner-validation.md` is research-owned:
  handed to the research session). No `tests/scripts/` harness exists for these scripts.
