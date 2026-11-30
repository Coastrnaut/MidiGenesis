# Research: MG-295 MIDI production enhancements

Access date 2026-11-30. New sources registered as S150-S152 in `docs/research/sources.json`; existing S085
(SMF RP-001 page) and S086 (General MIDI page) are context.

## Sources

- **S150** MIDI Association, *MIDI 1.0 Control Change Messages (Data Bytes)* (official page). Read: 0 bank select
  MSB, 32 its LSB; 6/38 data entry MSB/LSB; 96/97 data increment/decrement; 98/99 NRPN LSB/MSB; 100/101 RPN
  LSB/MSB; 120-127 channel mode messages; 20-31 undefined; 11 expression; 1 modulation.
- **S151** MIDI Association, *Summary of MIDI 1.0 Messages* (official page). Read: note on/off, control change
  (controller 0-119, value 0-127), program change, channel pressure, pitch bend 14-bit LSB first with centre
  0x2000; controllers 120-127 reserved for channel mode.
- **S152** Ableton, *Live 12 Reference Manual*, section 5.2 "MIDI Files" (official page). Read: MIDI files are
  imported from the browser or Create > Import MIDI File; in Arrangement View at the insert marker, in Session View
  into the selected clip slot; imported data is incorporated into the Set without reference to the file; clips can
  be exported with File > Export MIDI Clip. The page read does not state how multi-track files or file tempo and
  meter are handled - this is exactly what the human DAW check must observe.
- Candidates read but not registered: Steinberg Cubase 14 "Expression Maps" and Apple Logic Pro "Articulation
  sets" help pages - only navigation text was retrievable, so no content claim is made; the generic notion of
  articulation-to-keyswitch/controller mapping is our own design, not attributed to them.

## Decisions

- **Reserved controllers (S150, S151)**: lanes may not target 0, 32, 6, 38, 96-101, 120-127. Rationale: bank select
  and RPN/NRPN/data entry are multi-message protocols whose meaning depends on ordering; channel mode messages are
  not automation. Alternative (allow with warning) rejected: silent device-state changes in a DAW.
- **Articulation controller (S150)**: `cc-basic` uses controller 20, listed as undefined, so it does not collide with
  defined controllers. Alternative CC 1/11 rejected (they are expressive lanes users automate).
- **Keyswitch pitches**: 24-29 (C1-F1 with 60 = C4), below the usual playing range; collision with musical notes is
  an error, not a silent shift. Ableton displays 60 as C3, so the checklist prints numbers and both names.
- **Keyswitch timing**: lead = length = max(1, ppq/16); the keyswitch ends when the note starts so most samplers
  have registered it; only changes are written (fewer events, cleaner DAW lanes).
- **Pitch bend (S151)**: lane values -8192..8191 written as value+8192, LSB first (existing writer behaviour).
- **Stems share the conductor**: each stem file = conductor track of the full song + one track; the End Of Track of
  every stem equals the song end, so stems line up and have equal length in a DAW (S152 shows import location is
  user-chosen; equal lengths make alignment checkable).
- **Existing bundle unchanged**: MG-103 `tracks/*.mid` (which recompute the end per track) keep their bytes.
- **Independent reader**: written from the SMF 1.0 structure (header chunk, track chunks, VLQ delta times, running
  status, meta/SysEx lengths); it does not import or copy `src/midi/smf.cpp` or any other repository parser
  (including `tests/oracles/bundle_oracle.py`). RP-001 itself is not in the repository (S085 limitation); the reader
  follows the publicly documented structure and is cross-checked by hand-built byte fixtures.
- **GM program names**: independently maintained 128-entry table for metadata only (S086 limitation noted); it has
  no effect on MIDI bytes.

## Limitations

- No listening or DAW behaviour is claimed; the Ableton import is human-only and pending.
- Sample-library keyswitch conventions vary; built-in profiles are generic examples, user maps cover real libraries.
