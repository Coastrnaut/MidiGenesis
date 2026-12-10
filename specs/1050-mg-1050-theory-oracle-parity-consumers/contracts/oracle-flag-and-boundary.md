# Contract: consumer interfaces (MG-1050)

## Product check test
`r6_theory_voice_checkers_check <dev dir> <source root> [--oracle <exe> | --python <exe> --reference <script>]`
- `--oracle` wins when both are given; output line `r6_theory_voice_checkers_check: OK ... oracle=ran kind=native`
  (or `kind=python`); an oracle that is missing or exits non-zero fails the test (`oracle error: <path>: <reason>`).

## Oracle test-only subcommand
`mg_oracle_theory compare-number A B REL` -> exit 0 when |A-B| <= REL * max(|A|,|B|), else 1, printing the relative
difference. Not used by consumers.

## Entry boundary driver
`cmake -DORACLE=<exe> -DDIR=<boundary dir> [-DSTUB=<cmake script>] -P EntryBoundary.cmake`
- Each passage: one separate `ORACLE check` process; exit != 0 or invalid JSON -> FATAL_ERROR
  `boundary: <passage>: oracle failed: <reason>`; last line `oracle theory boundary: 6/6 passages`.
