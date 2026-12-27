# Research: MG-1983

- Decision: move onsets on a copy and call the frozen measures unchanged. Rationale: the frozen code files must keep
  their hashes, and E17 reads the unhumanised realisation through the plain reading. Alternative (a window inside the
  measure) rejected: it changes frozen code and needs a deviation entry.
- Decision: default window = HumanizeOptions{}.maxOffsetTicks (20), read from the humaniser's options so the two stay
  equal. Range 0..480 (one beat at 480 ticks per quarter); window 0 reproduces the plain reading.
- Decision: nearest boundary wins, the earlier on a tie; notes already on a boundary are not counted as moved.
- Decision: a new command rather than an option of `album boundaries`, so its default does not change MG-1422 output.
