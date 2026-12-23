# Data model: MG-2303

- HarmonyReportBar: bar (1-based), declared (string | null), played (string | null), state (analysed | no_chord_data |
  unanalysed), declared_change (bool), played_change (bool).
- Transition: from, to, count (>= 1), first_bar.
- Agreement: comparable (int), agreeing (int), share (double, 4 decimals | null), disagreements [{bar, declared, played}].
- Chord-fit group: chord_tone_time (6 decimals | null), tracks (names), reason (null | "no melody track" | "no voicing
  track" | "no chord map").
