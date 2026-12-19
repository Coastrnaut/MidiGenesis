# Data model: MG-3728

- **Part** (one per source track and channel): `track` (0-based source track index), `track_name` (string or null),
  `channel` (1-16), `program` (0-127 or null, the channel's program at the channel's first note), `drum` (channel 10),
  `notes` (count), `lane_from` (`track_name` | `drum_pitch` | `program` | `order`), `lanes` (lane codes, primary first).
- **Diagnostic**: `code` (`chart.import.lane_by_program` | `chart.import.lane_by_order`), `count` (parts), `track`
  (first part's source track). Reported only; never a refusal.
- Ordering: parts by (track, channel); diagnostics by code.
