# Research: RP-226

## D1. Thresholds
- Decision: long function > 50 lines; branchy function ≥ 15 decision points; every regex call is a site.
- Rationale: 50 lines is about one screen; 15 decision points is a common "hard to test" level (cyclomatic complexity
  style counts put 10-15 as the warning band).
- Alternatives: lines only (rejected: misses dense short functions).

## D2. Retention rules decide timing, not whether a finding is listed
- Decision: every file is audited; the retention rule (thin_wrappers_retained.txt, CLAUDE.md) gives the earliest time
  a change can land.

## D3. Equivalence test kinds
- Decision: removal (no reader), plain-string rewrite (existing CTest plus planted strings), move to C++ (byte-identical
  outputs, old side from a git export as in `tests/r6/runner/oracle_runner.py`). Matches B14's acceptance.

## D4. No committed scan script
- Decision: the scan stays in the session scratch folder; the method is written in words in the findings file.
- Rationale: CLAUDE.md limits repository Python to named exceptions.
