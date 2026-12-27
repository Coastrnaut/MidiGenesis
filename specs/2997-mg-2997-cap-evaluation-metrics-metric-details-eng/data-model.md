# Data Model: MG-2997 (`mg.metric.details/1`)

- Common: schema, metric, raw (number or null), value (number or null), unknown_reason (string or null).
- harmony: tracks[] {name, role, overlap_ticks, chord_tone_ticks, chord_tone_share}; chord_source {kind: "song chord events" | "none", count, first, last, span_bars}.
- form: blocks[] {statement_start_bar, repeat_start_bar, length_bars, lag_bars, tracks_statement[], tracks_repeat[]}; covered_bars; compared_bars; cap_reached (bool); compared [first, last].
- alignment: pairs[] {lead, other, excess (signed), share, reference}; span [1, n]; track (selected or null); track_mean (number or null).
- grid: sampled_bars, sampled_slots, full_bars, coverage_share (0..1, 3 decimals).
