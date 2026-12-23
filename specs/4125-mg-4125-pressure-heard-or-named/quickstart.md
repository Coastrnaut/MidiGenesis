# Quickstart: MG-4125

    ctest -R "^(core\.fluidsynth_standalone|backlog\.cap_0103\.ac01_express_pressure_mpe_mgl|qt\.fluidsynth\.pressure_is_heard|cli\.analyze_expression|test_fluidsynth_backend|test_fluidsynth_loader|test_instrument_preview|fluidsynth\.tool_selftest)$"

- `qt.fluidsynth.pressure_is_heard`: the stand-in library opened by the Studio's loader plays bar 2 at least 6 dB below
  bar 1 after `PRESSURE 0 AT BAR 2`; the planted player without pressure does not.
- `cli.analyze_expression`: the guide's MPE example gives `expression` with channelPressure 3, polyPressure 0 and one
  zone (channel 1, voices 2, notes 2, bends 2, timbre 1, pressure 3); a plain song gives no `expression`.
- By hand, with a real FluidSynth 2 and an approved SoundFont: play a held pad with `PRESSURE 0 AT BAR 2` in the Studio;
  the pad gets quieter or changes timbre as the SoundFont maps pressure (not claimed by the tests).
