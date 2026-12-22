# Data model: MG-2517

**CritiqueFactGroup** (derived, never stored)
- metric, kind (bar | track | phrase), track ("" unless kind is track), bar (>= 1), bars (>= 1)
- rounds: round numbers in round order (>= 1 element)
- kept: count of kept rounds
- candidates: one entry per kept round: its candidate branch, or "candidate not stored"
- label: the words of research.md R3

Input: the `CritiqueRoundRecord` list of one loop (MG-374), unchanged.
