# Data model: MG-2239 AC-1

- **Musician constraint** (ordered): `range` (low..high; loosest 21..108), `max_leap` (loosest 127), `end_pitch_class` (-1 = tonic; loosest: any), `chord_tones_on_strong_beats` (loosest: off).
- **Conflict answer**: `enum { Feasible, BackgroundOnly, Conflict }` plus the ordered names (Conflict only). Feasible: the exact check finds a melody. BackgroundOnly: impossible with every constraint loosened.
