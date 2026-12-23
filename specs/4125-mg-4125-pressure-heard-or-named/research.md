# Research: MG-4125

## The fault, read at the branch tip

- src/export/fluidsynth.cpp:378-383: the control loop of FluidSynthBackend::render queues program changes (kind 0),
  controllers (3) and pitch bends (4); `default: break;` drops ChannelPressure and PolyPressure. Real.
- src/cli/main.cpp:1052-1053 writes `expression`; tests/core_standalone/mgl_pressure_check.cpp checkMpe tests
  analysis::expressionReport only; no CTest script runs `midigenesis analyze` and reads `expression` or `mpeZones`
  (searched tests/ for "mpeZones" and "expression\"": only the library test). Real.

## Decisions

- **Play, do not only name.** The FluidSynth API has `fluid_synth_channel_pressure(synth, chan, val)` and
  `fluid_synth_key_pressure(synth, chan, key, val)`. MidiGenesis already refuses libraries below major version 2
  (kMinFluidMajor). Both calls are bound as required entry points, so a library without them is refused by
  FluidApi::missing() with their names (the message the person already sees for a missing call). Alternative: bind them
  optionally and count unheard events; rejected, because the render result has no place for a note and every caller
  (playback, previews, listen packet, meters) would need one, while every accepted library has the calls.
  To verify on a real library before a release: the two names in the library's export table (opt-in real-fluidsynth label).
- **Order at one sample**: pressure is a control, so it goes with the controls before note-offs and note-ons (rank 0),
  as controllers do today.
- **Channel**: the channel the player gives the track (`channels[i]`, MG-3544); key pressure keeps its key (clamped
  0..127 like the other values the player sends).
- **Stand-in response**: level factor (1 + value) / 128 per channel and per (channel, key), reset to 1 at a new synth.
  Pressure 0 gives about -42 dB; 127 gives the level of today.
- **AC-2 path**: `midigenesis mgl compile plan.mgl --out plan.mid --project plan.mgproj`, then `midigenesis analyze
  plan.mgproj` (the song exactly as compiled; the MIDI file is analysed too, as a person would do with the file).

## Runs on the gated base programs (fb5dd0b012), 2026-12-22

- The guide's example through `mgl compile --out plan.mid --project plan.mgproj`, then `analyze`: both the project and the
  MIDI file give `{"channelPressure": 3, "mpeZones": [{"bends": 2, "channel": 1, "notes": 2, "pressure": 3, "timbre": 1,
  "voices": 2}], "polyPressure": 0}`. A plain song (one note, a bend, CC 7) has no `expression` key.
- tests/cli/analyze_expression.cmake run once by `cmake -P` against those programs: `analyze_expression: OK` (its PF-3
  check, the output without `expression`, fails the checks as it must). US2 asks nothing new of the product: it is the
  missing test.
- T001 (refute): the pressure skip at src/export/fluidsynth.cpp:382 is real at the branch tip; no other path of the
  FluidSynth player sends pressure (grep `ChannelPressure` in src/export: only smf-side writers and this switch).
