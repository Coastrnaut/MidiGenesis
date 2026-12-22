# Research: MG-3103

## R1 Where is the list cut?
- Finding: `checkPlan(mgl, seed, kMaxTurnDiagnostics)` keeps at most 100 formatted errors and counts all (`total`). The
  MGL reader itself stops after `ParseLimits::maxDiagnostics` (100) and adds one `mgl.too_many_diagnostics` error, and
  the compile and render stages add their own errors, so a turn can count 101 or more.
- Decision: call `checkPlan` with no cut for the turn; the repair message takes its first 20 from the same list as today.
- Alternatives: raise the cut to 1,000 (still a cut; the acceptance asks for the full list).

## R2 Where is an incomplete record refused?
- Decision: `reportFromJson`, the only reader of reports and cells (grep: no other caller outside the benchmark and
  tests), refuses with `bench.turns_incomplete`; the rules are in one public function so other readers can reuse them.
- Alternatives: a separate evidence command (no reader of the report exists there today; more surface for no gain).

## R3 Can the stricter reader refuse committed records?
- Finding: no committed file under tests/, docs/lab/engineering or src holds `diagnostic_count` except the MG-1255
  test, which builds its reports in memory. Records in MidiGenesis-out are outside the repository and not read by any
  test or gate.
