# Research: MG-3679

## R1: One envelope code for a C++ driver and a Python driver

- Decision: a Qt-free C++ module plus `midigenesis envelope write --draft FILE --dir DIR`; the Python driver writes a
  draft of facts only.
- Rationale: owner amendment 2026-12-06 (experiment logic in C++, Python a short script of steps); one checker for
  both drivers (FR-009).
- Alternatives: a Python envelope writer (two implementations to keep in step; rejected); moving the arm driver to C++
  (outside this feature's scope).

## R2: Detecting hand edits

- Decision: `envelope_sha256` = sha256 of the canonical JSON (sorted keys, no whitespace) of the envelope without that
  field; the check recomputes it.
- Rationale: any edit of a value, an added key or a removed key changes the canonical bytes. The writer is the only
  producer of the hash, so a matching hash means the bytes came from the writer (or from someone who recomputed it on
  purpose, which the study check cannot rule out; the pin-lock record is research's protection against that).
- Alternatives: write-once files (conflicts with resumable arms); signatures (no key management in scope).

## R3: Overrides

- Decision: a closed schema: unknown keys at any level of the fixed objects are refused (`envelope.override`), and the
  names `override`/`overrides` are refused anywhere, including inside `parameters` and `scope`, which are otherwise
  free objects.
- Rationale: R9-12 and the lead's rule (the study check refuses hand edits and overrides).

## R4: Controls

- Decision: controls are a list separate from outcomes; a control's `cell` field does not exist, so it cannot be an
  attempt. Agreement is "all repeats of one (kind, fixture, build) share one output hash". Deterministic treatments need
  at least 3 `unchanged` and 3 `same_seed` per (fixture, build) of their cells; `gen` needs none, and its `repeat`
  controls are listed only.
- Rationale: R9-11 (drift alarm, not a precision estimate; generation repeats descriptive only).

## R5: Build identity

- Decision: `builds.made` and `builds.scored` hold `{id, program_sha256}`; id = engine version + "@" + source commit
  (BuildProvenance). The factory uses the running program's file (argv[0]) for the sha256, or `unknown` when it cannot be
  read; the Python driver passes its `midigenesis.exe` hash from `tool_hashes`.
- Alternatives: a new platform executable-path seam (not needed for this feature).

## R6: Dialect for factory runs

- Decision: from the MG-3653 brief pool's profile when the run's pool schema is `mg.factory.pool/1` (funk ->
  `funk`, industrial profiles -> `industrial`), otherwise `unknown` unless the arm names `dialect`.
- Rationale: cells lists carry no dialect; study arms must name it (study.label).
