# Data Model: MG-2045

SharedMotif
- offsets: ticks from the window's first onset (4 values, first 0)
- durations: ticks (4)
- intervals: semitones between consecutive notes (3)
- parts: [{track (index in the score), start (tick of the first place), first_pitch, transposition (first_pitch minus
  the first part's first_pitch)}], at least 2, track order

Result: entries ordered by earliest start, then key; at most 64; `truncated` when more exist.
