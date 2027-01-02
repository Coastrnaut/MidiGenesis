# Data Model: MG-3026

## generator.preview reply
- schema: "mg.reroll.preview/1"
- base_revision: string
- active_parameters: array of {name, value | text | on (a number, a text or a yes/no; exactly one of them, because a tool's answer schema gives each field one type), origin: "given" | "recorded" | "default", section?, recorded_value?, note?}; engine settings are named "settings.<name>"; strategy and seed are always given
- families: array of {family, tracks: [name], removed, added, modified, left_out_for_locks (context route only), changed: bool}, sorted by family
- left_out: context route {collision, protected, register, clipped_at_end} (region-wide, from the regeneration report); plan route {same_pitch_overlap}; a count the route does not make is absent
- apply_refused_now: string, only when the candidate store is full
- totals: {removed, added, modified}; these equal apply's notes_removed, notes_added and notes_modified for the same arguments
- pad_bass_repairs: as in apply (optional, only with the guard)
- Determinism: keys sorted, arrays in the stated order.
