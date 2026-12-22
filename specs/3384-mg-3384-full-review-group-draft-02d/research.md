# Research: MG-3384

- Decision: keep the unit in the plan (`tempo_beat`), not in the SMF. Rationale: a standard MIDI file stores tempo per quarter note; the plan is what the musician reviews and saves. Alternatives: an SMF text event (changes bytes of every beat-unit export; rejected).
- Decision: written only when set. Rationale: the MG-2550 `tempo_end` pattern keeps every other plan byte-identical; a missing field is the old route.
- Decision: refuse a disagreeing field on load (`plan.tempo_beat`). Rationale: a stale unit would mislead the read-back; the tolerance 0.01 BPM and the 40-200 limit follow the plan's own tempo rule.
- Decision: per_minute = converted tempo / quarters per beat (before the clamp). Rationale: for a range it gives the written midpoint (clarification 3).
- Finding: MG-1408 sets `TempoResolution::quartersPerBeat` and `matched`; the composed song already runs at the converted tempo.
- Finding: backlog.* tests registered in tests/core run in the core build, so no core-step dropped-list row is needed (backlog.mg3329.* has none).
- Finding: no golden in tests/resources is made from a beat-unit prompt.
