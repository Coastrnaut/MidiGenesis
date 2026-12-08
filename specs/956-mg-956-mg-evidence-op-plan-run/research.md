# Research: `mg_evidence op plan/run/studio/status` (MG-956)

## R1 Output form

- Decision: `op` is a raw command (its words reach the verb unparsed); stdout is studio.py's document,
  `json.dumps(doc, sort_keys=True)` + "\n", reproduced by a new canonjson form `Spaced` (separators ", " and ": ",
  ASCII escapes, no indent).
- Rationale: O9 requires the same arguments, exit codes and stdout/stderr contract; the evidence envelope would change
  every byte.
- Alternatives: an `--operator-output` flag on a normal command (rejected: the shared option parser refuses unknown
  options studio.py passes through to the studio command).

## R2 Child start

- Decision: `mg_evidence_poll exec --spec FILE` (OA, run_state.cpp launch shape) with `env_set.PATH = <qt bin> +
  sep + PATH` (prepend: the poller's `path_append` appends), `cwd` the scratch folder, stdout and stderr files, timeout
  900 s. The spec and output files live in `<session>/.op/` (removed after each child, never in the scratch folder, so
  they are not counted as child output files).
- Rationale: the process helper has no timeout, environment or working folder; the poller is the allowlisted launch
  path OA uses.
- Alternatives: extend the process helper (rejected: shared tooling, out of scope).

## R3 Repository root and interpreter

- Decision: `{repo}` is the first folder at or above the evidence tool's folder holding scripts/experiments/studio.py
  (fallback: current folder); the runner interpreter is MG_EVIDENCE_PYTHON, else `python` on PATH, recorded as
  `{python}`.
- Rationale: studio.py's REPO is its own checkout; in-tree builds sit under it. Same interpreter rule as OA.

## R4 Path forms

- Decision: Path.resolve() is ported with run::resolvePath (final on-disk case on Windows); anchors compare generic
  ('/') strings case-sensitively, as studio.py; `{home}` is USERPROFILE (Windows) or HOME; Qt bin folder strings keep
  the native form (backslashes on Windows) because studio.py records `str(Path)` when no anchor matches.
- Rationale: the env digest and anchors must match byte for byte.

## R5 Regular expressions

- Decision: catalog `pattern`s and the secret patterns use std::regex (ECMAScript); the catalog patterns are simple
  character classes and anchors that both engines read alike (same note as MG-908's transcript schema).
- Alternatives: a Python re engine port (rejected: no pattern in the catalog needs it).

## R6 Test harness

- Decision: tests/r6/r7/op_check.py (Python test harness, as OA's run_all_check.py) runs the oracle and the new tool
  on: the MG-666 planted runner root (tests/r6/runner/plant.py, entry E93) with `--clock` pinned, and dev sessions
  recorded against the studio host built in the tree from the reference_plan MGL fixture; plus planted refusals.
- Rationale: inputs 5.1 only; the harness itself is not checked (checklist 5.4).

## R7 Further declared differences (converge)

- Line ends of the printed output: studio.py prints stdout and stderr in text mode (CRLF on Windows); mg_evidence
  writes LF. The documents are otherwise byte-identical; the harness reads CRLF as LF on both streams.
- Internal errors (exit 1, op.internal): the stdout document is equal; the stderr `internal error: <type>: <text>`
  names a Python exception type in studio.py and a C++ one here, so stderr is not compared on exit 1.
- `op client-api` (and its `studio.py client-api` alias) regenerates or checks the Python client block inside
  studio.py; it belongs to the Python client, stays with studio.py and is not ported. mg_evidence answers it as an
  unknown verb (op.usage.unknown_verb, exit 2).
