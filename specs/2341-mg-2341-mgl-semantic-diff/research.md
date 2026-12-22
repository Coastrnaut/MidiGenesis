# Research: MG-2341

## R1 Comparison basis
- Decision: compare `formatSource(text, Text)` outputs; CRLF is removed by the reader the same way format --check does.
- Rationale: MG-156's canonical formatter is the published normal form; using it keeps "same" consistent with `mgl format --check`.
- Alternatives: comparing compiled MIDI (rejected: seed-dependent and says nothing about which statement changed); comparing JSON canonical dumps (equivalent but less readable).

## R2 Diff algorithm
- Decision: trim the common prefix and suffix, then a classic LCS table on the remaining lines; at each change removed lines print before added lines.
- Rationale: deterministic and exact; trimming keeps the table small for typical edits.
- Alternatives: Myers diff (same result class, more code).

## R3 Residual check
- T001 result: at 2b3551dad4~1, `grep -c '"diff"' src/cli/mgl_cli.cpp` = 0 (no `mgl diff` subcommand).
