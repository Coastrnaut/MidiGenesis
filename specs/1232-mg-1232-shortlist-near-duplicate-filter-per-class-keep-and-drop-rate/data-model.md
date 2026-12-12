# Data model: MG-1232

- Planted member: name (`anchor`, `octave_up`, `octave_down`, `up_fourth`, `inversion`, `retrograde`), class
  (`anchor`, `near-copy`, `distinct`), notes (16 eighths, D minor, velocity 90).
- Decision: member, kept (bool), nearest distance to the already kept items (1.0 when none kept).
- Class row: class, kept, dropped, keep rate = kept / (kept + dropped), drop rate = dropped / (kept + dropped); `n/a`
  when the class is empty. The anchor is reported in its own row and is always kept (first item).
