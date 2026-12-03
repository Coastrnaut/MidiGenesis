# Contract: MGL plan lint (MG-619)

API (mg_core, `midigenesis/mgl/lint.h`): `LintReport lintPlan(const Document&, const LintOptions& = {})`,
`std::string formatLintFinding(const LintFinding&)`, `Json lintReportJson(const LintReport&)`,
`EngineProbe probeEngine(engine, role, low, high, registry)`, `const std::vector<std::string>& lintRules()`.

| rule | severity | flags | needs valid plan |
|---|---|---|---|
| lint.names.duplicate | error | a second section/harmony/track, or theme/phrase, with an existing name | no |
| lint.channels.budget | error | more melodic tracks without CHANNEL than free melodic channels | no |
| lint.range.role_gate | error | engine-track REGISTER, or theme-track pitches, outside the hard gate's role range | no |
| lint.register.engine_minimum | error | an engine (default or override) refuses the register as too narrow | no |
| lint.register.missing | warning | non-drum engine track without REGISTER | no |
| lint.band.sustained_overlap | warning | two sustained harmony parts (harmony role, engine with probed mean polyphony >= 0.75) overlapping > 50% of the narrower register in one section | yes |
| lint.theme.bar_sum | warning | played theme/phrase length not a whole number of bars | no |
| lint.theme.barline_crossing | warning | a played theme note sounding past the next bar line | no |
| lint.theme.loop_length | warning | theme bars and harmony loop bars are not multiples of each other | yes |
| lint.theme.section_length | warning | section bars not a multiple of the theme bars | yes |
| lint.theme.strong_beat_chord | warning | theme note on beat 1 (or 3 in 4/4) not in the sounding plan chord | yes |

Guarantees: deterministic; never modifies the plan; no I/O, no network, no Qt; drums/percussion excluded from range,
register, band and channel-budget counting; output bounded.

CLI: `midigenesis mgl validate PLAN --lint [--json]`. Text: validation diagnostics, then one line per finding
(`<line>:<col>: <severity> <rule>: <message> (fix: <hint>)`), then `lint <PLAN> errors=N warnings=M`. JSON: the
`lintReportJson` object on stdout plus `"validation"` diagnostics. Exit: validation exit code when validation fails;
otherwise 5 when lint has errors; otherwise 0.

MCP: `mgl.lint` (read_only, `mgl.read`), input `{"source": string 1..262144}` (no other properties), output
`{"ok": bool, "parseOk": bool, "errors": int, "warnings": int, "findings": [...], "rulesSkipped": [...]}`;
findings items `{rule, severity, line, column, path, message, hint, track, section, theme}`.
