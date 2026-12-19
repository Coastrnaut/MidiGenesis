# Data model: MG-1463

- `ComposeRequest::finalChorusLift` (int, default 0, valid -11..11). 0 = the existing route.
- Final chorus: the last `Section` of `Composition::sections` with `type == "chorus"`.
- Lift start tick: `timeMap.barToTick(finalChorus.startBar)`.
- `KeyChange` (existing): `bar`, `key`. Exactly one is added for a non-zero lift.
- Report note: `final chorus <label>: lifted <+N|-N> semitones (key change at bar <startBar+1>)`.
- Errors: `song.bad_lift` (outside -11..11), `song.no_final_chorus` (non-zero lift, no chorus section).
