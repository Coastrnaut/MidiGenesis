# Research: MG-927

## R1 Byte-identical JSON layout
- Decision: a small Python-compatible writer (`py_json`): `json.dumps(obj, sort_keys=True, ensure_ascii=False)`
  separators `", "` / `": "`; with `indent=1` item separator `","` and newline; floats as Python `repr` (shortest
  round-trip digits from `std::to_chars` scientific, then fixed notation for exponents -4..15 with at least one
  decimal, else `d.ddde-05` form); integers as integers; escapes only `"`, `\`, control characters (`\n`, `\r`,
  `\t`, `\b`, `\f`, others `\u00xx`).
- Rationale: `mg::Json::dump` writes compact separators and picks the shorter of fixed/scientific (`5e-04` for
  0.0005), which differs from Python.
- Alternatives: tools/ledger pyjson (outside mg_core, not linkable from the core); rejected.

## R2 Number formats and rounding
- Decision: `%.2f`-style texts with `std::to_chars(fixed, precision)` (correctly rounded like Python `%`); Python
  `round(x, 6)` as `to_chars(fixed, 6)` then `from_chars` (Python rounds through the correctly rounded decimal string).
- Rationale: locale-independent and exact on every platform.

## R3 Order of the template list's `labels`
- Decision: read the key order of the `labels` object from the template bytes with a tiny scanner (the README rows and
  problem order follow file order); `mg::Json` objects are sorted maps.
- Alternatives: hard-code the order (rejected: not from the frozen file).

## R4 Seeded stream
- Decision: `mg::RandomStream(20261203)`; `below` matches the Python port (`stats.RandomStream`, documented as the
  same draws).

## R5 Independence check
- Decision: cmake -P script with a list variable, one entry per generator `name|sources|forbidden header regex|
  forbidden symbol regex`; it follows `#include "midigenesis/..."` and local quoted includes transitively, and scans
  each source for forbidden symbols. Self-test: a planted copy including `midigenesis/analysis/critique_faults.h` and a
  planted copy naming `checkCritique(` must both fail.
- Rationale: same style as `governance.r6_construct_levels_frozen` (frozen_check.cmake); no build needed.

## R6 Not ported
- `critique capture` (authoring with a binary; process launch) and the git freeze-order check (git process) stay in
  Python; the AST import scan is replaced by R5.
