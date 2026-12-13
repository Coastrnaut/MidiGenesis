# Research: MG-3544

- **R1, where channels collide**: `FluidSynthBackend::render` sent all tracks to one synthesizer by channel. Every playback and render with a SoundFont goes through it
  (`src/qt/playback.cpp`, `src/qt/transport.cpp`, `src/export/package.cpp`, `src/export/export_assistant.cpp`, `src/export/meters.cpp`, `src/cli/studio/studio_listen.cpp`).
- **R2, one synthesizer with more channels or several synthesizers**: the setting for more channels exists, but a channel above 16 is not a drum channel by itself, and making it one
  needs a function that is not in the table. Several synthesizers of 16 channels need nothing new. Chosen: several.
- **R3, free channels first**: a moved track takes a free channel of the first player, so most songs still need one.
- **R4, loudness**: players are added sample by sample. The existing soft limiter colours a loud mix, so the mix is turned down before it, only when tracks were moved (FR-002).
