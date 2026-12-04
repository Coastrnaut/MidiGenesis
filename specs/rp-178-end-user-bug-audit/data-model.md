# Data model: RP-178

- **Finding** (`F<area>-<nn>`): area, severity {blocker, major, minor, polish}, title, user impact, reproduction
  (exact command + observed output, or file:line trace), expected, actual, code location (file:line), proposed fix,
  acceptance test (pass/fail observable), dedup {new | covered:<id>}, verification {run | trace} and, for
  blocker/major, lead outcome {confirmed, downgraded, withdrawn} with reason.
  Validation: every field present (SC-002); blocker/major need a lead outcome (SC-003).
- **Lead** (`L<area>-<nn>`): suspicion, why not verified, what would verify it.
- **Flow** (`W<area>-<nn>`): name, steps, walked {yes | code-only | not exercisable}, coverage {covered: tests |
  partial: missing part | none: proposed test}.
- **Area file**: header (area, auditor, tree commit, program build 04c1082c, date), flows, findings, leads.
- **Summary**: counts by severity × area, coverage totals, leads, handoff table (finding, placement, date sent,
  engineering reply).
State: Finding draft → verified (auditor) → lead outcome → handed over → engineering reply recorded.
