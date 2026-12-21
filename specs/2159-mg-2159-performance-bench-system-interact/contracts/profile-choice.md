# Contract: composite profile choice (MG-2159 extends MG-634/MG-895)

Order: 1 explicit weights (`explicit`); 2 recorded preset with a profile (`project`); 3 declared style `mgl.style`
naming a catalogue profile (`declared_style`); 4 declared genre `mgl.genre` naming a catalogue profile
(`declared_style`); 5 default profile (`default`).

- Catalogue profile: an authored genre profile, a preset profile or an extra catalogue profile. Never `range-...` or `industrial-v2` from a declaration.
- Matching: exact after trimming surrounding spaces; empty = absent.
- Note: non-empty for `declared_style` (names key and value) and `default` (names why, including each unmatched declaration).
- Reported by `midigenesis analyze` as `composite.source` and `profileNote`; by `studio analyze --composite` the same way. Report only; never a target.
