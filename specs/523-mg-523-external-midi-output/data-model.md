# Data model: MG-523 External MIDI output

## `midi::output::TimedMessage` (core)

| Field | Rule |
|---|---|
| seconds | ≥ 0; relative to the playback start point |
| packed | status \| data1 << 8 \| data2 << 16 |

The schedule is ordered by time. When two entries share a time, they go in this order: program change, then controls, then note-offs, then note-ons.

## Safe reset

The safe reset sends these messages, in this order:

1. One note-off (0x8n, pitch, 0) for each sounding (channel, pitch).
2. For each channel 0..15 (`kResetControllersPerChannel` = 4 messages per channel, 64 in total):
   - B0n 64 0
   - B0n 120 0
   - B0n 121 0
   - B0n 123 0
3. Device reset (`midiOutReset`).

## `MidiOutputService` (in memory)

| Field | Meaning |
|---|---|
| state | Off, Connected, Lost or Failed, plus the device name and the reason |
| schedule, next | The pending messages of the current playback |
| startMs | Clock reading at the start of playback |
| sounding | (channel, pitch) pairs that were struck and not yet released |
| playing | True while messages remain to be sent |

Nothing in this table is persisted, except the per-user preselection `midi/outputDevice`.
