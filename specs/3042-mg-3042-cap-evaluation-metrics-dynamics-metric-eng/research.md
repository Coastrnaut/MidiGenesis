# Research: MG-3042

- Decision: a separate report, not a change to `expressive.dynamic_range` / `expressive.accent_consistency`. Rationale: both are read by the CHART (range_profile.cpp:309 lists `expressive.`); a changed meaning would need an @2 metric and a registry row (decision 325). Alternative: widen the metrics (needs research or owner ruling).
- Decision: CC7 and CC11 only. Rationale: the General MIDI controllers for channel volume and expression; other controllers (modulation, breath) do not set a level in every synth. Alternative: CC1/CC2 (left for a ruling).
- Decision: per-bar readings (velocity mean of notes starting in the bar; controller value in force at the bar's end). Rationale: the same bar grid the song-wide dynamic range uses; a controller reading at the end of the bar is what the next bar starts from.
- Decision: accent step = at least 12 louder than the previous note of the same part (time order; for notes starting together, the loudest is the step candidate after the previous onset's loudest). Rationale: within-instrument comparison is the ask; 12 steps is about one dynamic marking apart on a 127 scale.
- Decision: note-weighted means; spread = max - min. Rationale: simple and checkable by hand.
