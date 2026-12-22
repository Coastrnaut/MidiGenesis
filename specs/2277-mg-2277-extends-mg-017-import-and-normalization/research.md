# Research: MG-2277

- Decision: keep ticks, re-anchor bars. Rationale: timing must not change (AC-1); bar numbers are notation. Alternative
  (keep bar numbers) moves later items in time when the bar length changes; rejected.
- Decision: rebuild the time map from the same PPQ and tempo list, then place later meter changes in order, each at the
  bar of the new map at its old tick. Rationale: a later meter's tick depends on the earlier meters.
- Decision: section end (start bar + bars) must also land on a bar start, so a section keeps its length in time.
- Decision: refusal codes `notation.bad_key`, `notation.bad_meter`, `notation.would_move`; the reason names the item and
  its bar (1-based) as a person reads it. The time map's own meter check is reused through its exception.
- Decision: chords are tick-anchored (ChordEvent.start), motifs are not time-anchored; neither is changed.
