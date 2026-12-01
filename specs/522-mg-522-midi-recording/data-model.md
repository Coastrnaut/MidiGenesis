# Data model: MG-522 MIDI recording

## `midi::recording::CapturedNote` (core)

| Field | Rule |
|---|---|
| pitch | 0..127 |
| velocity | 1..127 (from note on) |
| channel | 0..15 |
| onMs | ≥ 0, measured from the take origin; earlier messages are clamped to 0 |
| offMs | > onMs; a note still held at stop ends at the stop time |

## Take placement

- `start = secondsToTick(tickToSeconds(takeStart) + onMs/1000)`
- `duration = max(1, secondsToTick(tickToSeconds(takeStart) + offMs/1000) - start)`
- Note ids are allocated by `applyTake`, and recorded notes are never locked.

## Quantize preview

- `nearest = round(start / grid) * grid`, with halves rounding up.
- `start' = start + round((nearest - start) * strength / 100)`, never below 0.
- Duration and pitch are unchanged.

## MidiRecorder state (GUI, in memory only)

The recorder moves through four states:

- **Idle → Armed**: `arm`.
- **Armed → Recording**: `start`.
- **Recording → Pending**: `stop`, or the input is lost.
- **Pending → Armed**: Keep or Discard.

Two further transitions:

- `disarm` from Recording stops first, so the take still goes to Pending.
- Deleting the armed track clears the arm.

Nothing in this state is persisted (FR-012).

## Document effect

Keep makes one `StudioDocument::apply`, labelled "Record notes" or "Record notes (quantized)". In legacy mode that is one undo entry. In attached mode it is one `DocumentBridge::edit`, which commits one version authored by the person.
