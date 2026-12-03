# Data model: Gate failure reasons

## ResolvedInstrument (theory, value)
- `profile`: catalogued InstrumentProfile (name, low, high)
- `source`: `Program` (role+program matched) | `RoleDefault`

## DeclaredRegister (analysis, value)
- `low`, `high`: MIDI 0..127, low <= high (otherwise ignored)
- `text`: as written in the plan, e.g. `D1..D3`
- Keyed by track name in `GateConfig::declaredRegisters`; owned by the caller (plan), read-only to the gate.

## GateConfig additions
- `std::map<std::string, DeclaredRegister> declaredRegisters` (default empty)
- `int maxRangeReasonsPerTrack = 32` (>= 1)

## Gate reason (existing Diagnostic)
- `gate.range` per note: severity Error, trackId, noteId, tick, message naming track, pitch (name and number), bar,
  instrument, range (names and numbers), source, optional REGISTER.
- `gate.range` summary (only when a track exceeds the cap): noteId 0, tick of first omitted note, count/lowest/highest.

## Reasons JSON (CLI, export)
`hardGateReasons`: array of `{ "code", "message", "track" (name or ""), "tick" }` for error-severity diagnostics.
