# Data model: Performance curve proposals (MG-2171)

- **PerfCurveRequest**: track (name), section (plan section name), curve (`""` | ritardando | sustain_pedal |
  expression_swell), slowdownPercent (5..50, default 20), bars (1..8, default 2, at most the section length).
- **PerfCurveCandidate**: id (`curve-<name>`), curve, track, tempos [(tick, bpm)], controls [ControlEvent], plan
  (revised mgl::Document), seed (the score's seed), rationale.
- **PerfCurveResult**: candidates (curve order), dropped [reason], error {code orch.expr.*, message}, provenance.
