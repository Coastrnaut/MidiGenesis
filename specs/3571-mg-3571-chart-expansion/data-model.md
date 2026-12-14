# Data model: MG Chart expansion

- **BuiltNote**: start (int ticks, after looseness), length (int ticks, before trim), pitch 0..127, vel 1..127,
  eventId (written event, "" for derived), useId (occurrence, "" for derived).
- **BuiltEvent**: tick (int), bytes (CC: 0xB0|ch, cc, value 0..127; bend: 0xE0|ch, lsb, msb), builder order.
- **BuiltLane**: lane info (code, track name, channel, looseness, spread), notes, events.
- **BuiltMeta**: tick, kind (0x51 tempo 3 bytes, 0x58 metre 4 bytes, 6 marker text), insertion order.
- **BuiltSong**: title, credit, meta, lanes (26 or 27, lane order), now (end of last section), table (per section:
  name, bars, placed count, lanes used), written (false when no lane has notes).
- **ExpandOptions**: credit override, buildDate (funk, default 2026-12-13).
- Validation: `chart.expand.unknown_drum_pitch` when a KIT pattern holds a pitch with no drum lane.
