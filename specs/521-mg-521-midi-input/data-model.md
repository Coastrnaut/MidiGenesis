# Data model: MG-521 MIDI input

## `mg::midi::live::ShortMessage` (core, value type)

| Field | Type | Rule |
|---|---|---|
| kind | `MessageKind` | One of NoteOff, NoteOn, PolyPressure, ControlChange, ProgramChange, ChannelPressure, PitchBend. |
| channel | int | 0..15 |
| data1 | int | 0..127 (pitch, controller or program). For pitch bend, the LSB. |
| data2 | int | 0..127 (velocity or value). For pitch bend, the MSB. For program change and channel pressure, 0. |
| timeMs | int64 | Driver timestamp in ms since the device started. |

Rules:
- Decoding status byte 0x9n with data2 = 0 gives a NoteOff with velocity 0.
- Status bytes 0xF0..0xFF give no message.
- A data byte with the high bit set makes the message invalid, and it is dropped.

## `MidiInputService` state (service layer, in memory)

| Field | Meaning |
|---|---|
| state | Off, Connected, Lost or Failed |
| deviceName | Disambiguated name of the chosen device (empty when Off) |
| reason | Machine code of the last failure or loss: `midi.device_busy`, `midi.device_missing`, `midi.open_failed` or `disconnected` |
| messageCount | Number of messages delivered since the last choice |
| lastMessage | The most recently delivered message |
| generation | Incremented on every open and close; stale posts are dropped |

Transitions:
- Off → Connected: by choosing a device.
- Off → Failed: a device is chosen but the open fails.
- Connected → Off: by choosing None.
- Connected → Lost: an unplug, a close the service did not request, or the presence poll no longer finds the name.
- Lost or Failed → Connected: by choosing again.
- Lost or Failed → Off: by choosing None.

## Persistence

`midi/inputDevice` is a string in the per-user settings. It is written whenever a device is chosen (empty when None is chosen) and read only to preselect the dialog. There is no song or workspace data and no migration.
