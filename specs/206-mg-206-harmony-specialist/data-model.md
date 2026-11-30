# Data model: MG-206 Harmony specialist

- **HarmonyChord**: index, bar (1-based), chord symbol, section, key text, locked.
- **VoicingCheck**: chord index, bar, chord, track, pitches (ascending), checked (false = skipped texture), valid, problem (rule name + detail, empty when valid).
- **HarmonicRhythm**: section, bars, chord changes, changes per bar.
- **HarmonyFinding**: code (`harmony.*`), severity, bar, chord index, chord, track, section, explanation, locked.
- **HarmonyReview**: chords, voicings, rhythm, findings, voicingsChecked/voicingsValid, key changes, summary, commentary, provenance, truncated.
- **HarmonyRequest**: harmony name ("" = first used), candidates 1..8, chordsPerBar 1..2, engine ("" = keep).
- **HarmonyCandidate**: id, strategy, bars (chord symbols per expanded harmony bar), changedBars, keptBars, voicingsChecked/Valid, movement, tonicEnding, score, rationale, transaction, source.
- **HarmonyPlanResult**: candidates, dropped reasons, error, provenance.
- **ModulationRequest / ModulationResult**: harmony, target key, bar, voicing style / proposal, changed and kept bars, pivot, method, error.

Errors: `orch.harmony.bad_request`, `orch.harmony.no_harmony`, `orch.harmony.all_locked`, `orch.harmony.infeasible`.
