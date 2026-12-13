# Research: MG-3544

- **R1, where channels collide**: `FluidSynthBackend::render` sent all tracks to one synthesizer by channel. Every playback and render with a SoundFont goes through it
  (`src/qt/playback.cpp`, `src/qt/transport.cpp`, `src/export/package.cpp`, `src/export/export_assistant.cpp`, `src/export/meters.cpp`, `src/cli/studio/studio_listen.cpp`).
- **R2, one synthesizer with more channels or several synthesizers**: several synthesizers load the SoundFont once each, and eight drum lanes would need eight.
  FluidSynth has the setting `synth.midi-channels` (16 to 256) and the function `fluid_synth_set_channel_type` since version 2.0 (read in `fluid_synth.c` and `synth.h` of 2.0.0 and 2.4.0):
  a drum channel takes the drum bank 128 and replaces a missing kit by kit 0. Chosen: one synthesizer with more channels.
- **R3, free channels first**: a moved track takes a free channel below 16 first, so most songs need no more channels.
- **R4, loudness**: more tracks sound with their full volume than before. The existing soft limiter colours a loud mix, so the mix is turned down before it, only when tracks were moved (FR-002).
