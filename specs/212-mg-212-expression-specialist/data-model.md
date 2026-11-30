# Data model: MG-212 Expression specialist

- **ExprShape**: PhraseArch | Crescendo | Diminuendo | MetricAccent | CadenceRitardando | ArticulationContrast (`exprShapeName`: phrase_arch, crescendo, diminuendo, metric_accent, cadence_ritardando, articulation_contrast).
- **ExprProfile**: track, section, firstBar, onsets, meanVelocity, minVelocity, maxVelocity, clipped, velocityJitter (0..1), timingJitter (0..1), articulation counts (by name).
- **ExprFinding**: code (`expr.velocity_jitter`, `expr.timing_jitter`, `expr.flat_dynamics`, `expr.clipped`), severity (warning; info for flat dynamics), bar, section, track, tick, explanation.
- **ExprOptions**: track ("" = every pitched track), maxFindings 500.
- **ExprReview**: profiles, findings, summary, commentary, provenance, error (`orch.expr.no_tracks` | `orch.expr.bad_request`), truncated.
- **ExprRequest**: track, section, shape ("" = all), depth "1..40" (default 16), maxShift "1..PPQ/4" ticks (default 0 = PPQ/12).
- **ExprCandidate**: id, shape, shapedBars (1-based), keptBars (bar + reason), before and after notes of the shaped runs (same order), maxVelocityOffset (from the base), maxShift (ticks), jitterBefore, jitterAfter (velocity and timing), score, rationale, plan (revised mgl::Document), seed.
- **ExprResult**: candidates, dropped, error, provenance.

Errors: `orch.expr.no_tracks`, `orch.expr.bad_request`, `orch.expr.locked`, `orch.expr.infeasible`.
