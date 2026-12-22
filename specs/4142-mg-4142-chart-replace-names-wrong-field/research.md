# Research: MG-4142

## R1 Fault is real on fb5dd0b012
- chart_writer.cpp:1463 `if (!entry.isObject() || entry.size() != (generated ? 3 : 2) || li < 0) return
  fail("chart.replace.lane", where + ": Unknown lane: " + code)`; 1507 the same with 4/3. A missing `notes`, a stray
  field or a `section` in `lanes` therefore reads as an unknown lane, exit 2 (main.cpp:200-205 lists chart.replace.lane
  as a bad argument). Batch P did not change these lines.

## R2 Code and exit
- Decision: new code `chart.replace.field`, exit 5 through the existing default of `chartRefusalCode`.
- Rationale: ledger AC-1 says exit 5; the request is valid JSON that breaks a format rule (MG-3749's split: unknown
  names 2, rule refusals 5).
- Alternatives: reuse `chart.replace.request` (exit 5 too, but the code would not say "field"); rejected for clarity.

## R3 Line
- Decision: message starts with `lanes[I]`, `scopes[I]` or `lanes[I].<field>`; `requestLine` (main.cpp:2434) already
  finds the line where that value starts. A missing field names the entry's line (Clarifications).

## R4 Order of checks
- Not an object → stray field (first in key order) → missing field (lane, section, notes in that order) → lane not a
  string → unknown lane → notes. One refusal per request, deterministic.
