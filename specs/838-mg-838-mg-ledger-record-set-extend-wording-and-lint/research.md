# Research: mg_ledger record, set, extend, wording and lint (MG-838)

## R1 Comparable timestamps
- Decision: a test clock. `mg_ledger` reads `MG_LEDGER_NOW`; the harness runs `ledger.py` through
  `tests/ledger_cpp/fixed_now.py`, which imports ledger.py from its path, replaces `now()` and calls `main()`.
- Rationale: `record`, `set` and `wording` write the current second; two sequential runs can straddle a second, so
  byte identity needs one clock. Wrapping keeps the live script unchanged.
- Alternatives: normalising timestamps in the harness (weakens "byte-identical"); adding an environment hook to
  ledger.py (edits the live tool before its cutover).

## R2 Per-case arguments and extra outputs
- Decision: `CASE_ARGS` per case with an `@SIDE@` placeholder, `COMPARE_FILES` for extra outputs, and stdout
  normalisation of the side folder (both slash forms) to `@SIDE@`.
- Rationale: one CTest test per named test must cover several commands and argument sets; `extend --write-manifest`
  prints the path it wrote, which differs by side.
- Alternatives: one CTest test per case (changes the named test list).

## R3 Exercising `extend`'s append path
- Decision: plant the real ledger cut to its first 643 records with `round6` and `round6_amendments` removed.
- Rationale: the real ledger already declares round 6, so only refusals would be reachable; the cut copy is exactly
  the Round 6 baseline shape and the committed manifest `ledger-append.json` is up to date (checked: `extend --round
  6 --check-manifest` prints `manifest up to date (184 records)`).

## R4 Line endings
- Decision: write cases use `NATIVE_EOL` (MG-837 A1); `save` keeps the input's form.
- Rationale: ledger.py writes the platform newline; the harness gives both tools a platform-newline input.

## R5 Frozen part of lint
- Decision: port `premerge_check.frozen_findings` into the lint command (same git calls, `errors="replace"` UTF-8
  decoding of git output as premerge_check does).
- Rationale: `ledger.py lint` without `--no-frozen` includes it; the R6-250 rule "a pass feature whose spec changed"
  is this part.
