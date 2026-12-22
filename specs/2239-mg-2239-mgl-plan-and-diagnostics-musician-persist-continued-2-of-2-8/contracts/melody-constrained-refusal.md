# Contract: melody.constrained refusal text (no anchors)

On `search.infeasible` from the constrained melody search:

- Conflict: `search.infeasible: <existing message>; minimal conflict set: <n1>, <n2>...` (names from range, max_leap, end_pitch_class, chord_tones_on_strong_beats, in that order).
- BackgroundOnly: `...; no constraint set is to blame: the bars, key and chords allow no melody`.
- Feasible (beam search only): `...; a melody exists, but the search found none within its beam width`.

Every other refusal and every success answer: unchanged.
