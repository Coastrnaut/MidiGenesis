# Data model: MG-440 Motif lane

Transient read model only; fields as in plan.md.

Rules:
- Occurrence building: tagged notes per (track, motifId), sorted by (start, pitch, id). A note continues the current run
  iff its start equals the previous note's end, or equals the previous note's start (then the occurrence is marked
  "simultaneous notes"); runs are split every `length` notes for stored motifs that have no simultaneous notes (unknown
  motifs and simultaneous runs: whole runs).
- Scale steps: tonic and scale from `keyAtBar(song, bar of occurrence start)`; step = oct*n + idx where rel = pitch -
  tonic, oct = floor(rel/12), idx = index of (rel - 12*oct) in the scale's intervals; -1 index => OutsideScale.
- Pitch relation on motif degrees m (n notes) and occurrence steps s (k notes, k <= n; prefix of m used, or suffix
  reversal for retrograde forms only when k == n):
  - Same intervals: s_i - s_0 = m_i - m_0 (Original when the shift is 0, else Transposed)
  - Inverted: s_i - s_0 = -(m_i - m_0)
  - Retrograde (k == n): s_i - s_0 = m_{n-1-i} - m_{n-1}
  - RetrogradeInversion (k == n): s_i - s_0 = -(m_{n-1-i} - m_{n-1})
  - shift = (s_0 - r) modulo the scale size, mapped to -(size-1)/2..size/2, where r is the motif degree the occurrence
    starts on (m_0, or m_{n-1} for retrograde forms); motif degrees are tonic-relative (MG-033 degree 0 = tonic), so the
    octave is not part of the relation and is not reported.
- Rhythm relation (durations d of the occurrence vs motif durations D in the same order as the pitch relation):
  Same: d_i = D_i; Augmented f >= 2: d_i = f*D_i; Diminished f >= 2: D_i = f*d_i.
- k < n: fragment (prefix); only Original/Transposed/Inverted are tested.
- Unknown reasons in precedence: MotifNotStored, SimultaneousNotes, OutsideScale, PitchesDoNotMatch, RhythmDoesNotMatch.
