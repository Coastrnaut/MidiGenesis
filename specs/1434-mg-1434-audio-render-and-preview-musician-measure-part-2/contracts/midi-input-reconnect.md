# Contract: MIDI input reconnect and measured latency (MG-1434)

`midigenesis/qt/midi_devices.h`, `MidiInputService`:
- `void setReconnectSameName(bool on);` `bool reconnectSameName() const;` turning it on while Lost restarts the presence check.
- `int reconnects() const;`
- `std::optional<int> inputLatencyMs() const;` median of the last 32 samples; `int latencySamples() const;`
- `QString latencyText() const;` "input latency N ms, measured" or "input latency not measured yet".
- `void setClock(std::function<std::int64_t()> clock);` test hook for the handling clock (default: ms since open).
- After an automatic reopen: `state()==Connected`, `reason()=="reconnected"`, `stateChanged` emitted.

`MidiRecorder`: `arm` turns the reconnect mode on, `disarm` off; on Lost → Connected with `reason()=="reconnected"` while armed the status is
"MIDI input <name> is back: <track> is armed on it again (<latencyText>)".

Test: `gui.midi_input.reconnect_same_name` → `mg_studio_tests test_midi_input_reconnect`.
