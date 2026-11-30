# Data model: MG-277

- **MutationFamily**: Motif, Rhythm, Harmony, Arrangement, Expression (names "motif", "rhythm", "harmony", "arrangement", "expression").
- **Touch mask** (what an operator may change): Pitch, Onset, Duration, Velocity, Articulation, AddNotes, RemoveNotes, Chords, Program, Controls.
- **MutationOpInfo**: id (`family.name`, unique), family, version (1), description, changes, preserves, touches, pitched (operator requires a pitched track).
- **MutationTarget**: track (index, -1 = automatic), startBar (>= 0), bars (>= 0; 0 = whole piece).
- **MutationReport**: opId, track (-1 for harmony), regionStart / regionEnd ticks, parameter (drawn amount, e.g. semitones or steps; 0 when none), changedNotes, addedNotes, removedNotes (note ids, ascending), changedChords (chord indices, ascending), description.
- **Editable note**: on target track, track unlocked, note unlocked, onset in region, onset not in a locked section.
- **Editable chord**: unlocked, start in region, start not in a locked section.

Errors: `mutation.unknown_op`, `mutation.bad_target`, `mutation.no_material`, `mutation.locked`,
`mutation.not_applicable`, `mutation.out_of_range`, `mutation.size_limit`, `mutation.invalid_result`
(defensive; never expected).
