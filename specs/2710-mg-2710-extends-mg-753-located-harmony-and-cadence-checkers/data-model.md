# Data model: MG-2710

CadenceAudition (`mg.theory.cadence_audition/1`): coverage_floor (number), rows[] sorted by tick.
Row: tick (int), bar (int, 1-based), beat (number), realised (subtype | null), chord_map (subtype | null), agree (bool; null unless both modes have a finding),
ambiguity_source (none | realised_unlabelled | realised_low_coverage | realised_unknown | key_differs | no_chord_map |
not_applicable | classification), coverage {penultimate, final} (6 decimals | null), closure {realised, chord_map}
(closed | open | none | null), closure_rule ("tonic/1": closed means that the harmony ends on the tonic), not_applicable_reason (string | null).
Versioned cadence family: MG-753 result JSON + definitions_version (1 | 2; present only for 2), definitions_sha256,
preprocessing ("pre/1", when applied), off_grid_notes_after_pre1 (number of different onset ticks per track whose note starts off the grid).
