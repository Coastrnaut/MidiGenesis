# Data model: MG-751

- **GrammarResult**: format (ebnf | json), text (byte-identical to docs/mgl/grammar/mgl-1.ebnf or mgl-1.grammar.json),
  sha256 (hex of text), path (repository path of the matching file).
- **DiagnosticEntry**: the MG-735 registry entry of one code (code, stage, severity, hint, rule, template, example or
  unreachable) plus fixable (bool, code in the MG-750 covered list). List form: codes in registry order.
- **FuzzRun**: mode (grammar | uniform | bytes), seed (uint64), cases_requested (1..5000), counts, findings, outcome
  (clean | findings). Bytes adds parsed, compiled, refused (the legacy fields); grammar/uniform add valid, invalid,
  production_coverage, alternative_coverage, report_sha256.
- **RoundtripResult**: properties [5] {id P1..P5, outcome held | failed | skipped, reason}; outcome holds | fails.
- **ValidateResult**: ok, diagnostics [{severity, code, message, path, line, column, hint?, fixes? (only with --fixes)}].
- **RepairTurn**: info (code | locator | hint | fix), sent (the reduced first error), reply_sha256, errors_before,
  errors_after, outcome (repaired | improved | unchanged | worse | not_applicable), provider_class mock, cost_usd 0.
  Rule: a level never carries a field of a higher level (code < locator < hint < fix).
