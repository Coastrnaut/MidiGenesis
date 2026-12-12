# Data Model: MusicXML keeps each chord member's own duration

## Voice layer (in memory, per part)
- `start` (tick, quantized onset), `dur` (tick, quantized own length, clipped as voice 1), `pitches` (sorted, unique
  within the layer), `articulation` (of the layer's first note in track order), `voice` (1-based).
- Rules: layers of one onset are ordered by length (longer first); layer k of an onset has voice k+1.
- Report: `chord_duration` items are no longer produced; `overlap_truncated` unchanged.
