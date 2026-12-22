# Data Model: MG-3026

## generator.preview reply
- schema: "mg.reroll.preview/1"
- base_revision: string
- active_parameters: array of {name, value, origin: "given" | "recorded" | "default" | "explicit" | "role_default"} (strategy uses the ResolvedStrategy words)
- families: array of {family, tracks: [name], removed, added, left_out_for_locks, changed: bool}, sorted by family
- left_out: {collision, protected, register, clipped_at_end} (region-wide, from the regeneration report)
- totals: {removed, added, modified}; these equal apply's notes_removed, notes_added and notes_modified for the same arguments
- pad_bass_repairs: as in apply (optional, only with the guard)
- Determinism: keys sorted, arrays in the stated order.
