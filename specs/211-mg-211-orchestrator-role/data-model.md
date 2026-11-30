# Data model: MG-211 Orchestrator role

- **OrcLayer**: Foreground | Harmony | Bass | Rhythm (`orchestraLayerName`: foreground, harmony, bass, rhythm).
- **OrcAssignment**: track, layer, instrument (name), program, low, high, maxPolyphony, source (`plan` | `program` | `role_default` | `rhythm`).
- **OrcSection**: section label, firstBar (1-based), active tracks, counts per layer (foreground, harmony, bass, rhythm), maxVoices (simultaneous pitched notes), lowest and highest pitch.
- **OrcFinding**: code (`orc.range`, `orc.polyphony`, `orc.articulation`, `orc.crowded_foreground`, `orc.no_foreground`, `orc.masking`, `orc.doubling`), severity (warning; info for `orc.no_foreground` and `orc.doubling`), bar, section, tracks, tick, pitch, explanation.
- **OrcOptions**: section ("" = all), maxFindings 500.
- **OrcReview**: assignments, sections, findings, summary, commentary, provenance, error (`orch.orc.no_tracks`), truncated.
- **OrcRequest**: track, section, instrument ("" = keep), allowDoubling (false), candidates 1..8, strategies (optional).
- **OrcCandidate**: id, strategy, seed, instrument, program, notes (section notes), median, separation, centrality, metrics, distanceToCurrent, score, rationale, transaction.
- **OrcResult**: candidates, dropped, instrument, error, provenance.

Errors: `orch.orc.no_tracks`, `orch.orc.bad_request`, `orch.orc.locked`, `orch.orc.infeasible`.
