# Research: Audio level per bar

- Decision: RMS over all channels' samples of the bar, 20*log10, floor -96 dBFS. Rationale: the acceptance text says
  "RMS level per bar in dB"; -96 dBFS is the 16-bit noise floor, below which a WAV export holds nothing. Alternative: LUFS (needs
  K-weighting and gating; not what was defined).
- Decision: bar boundaries from the song's tempo map (tickToSeconds of the bar start ticks). Rationale: exact with
  tempo changes.
- Decision: render with mute and solo off. Rationale: the level describes the song, not the current monitoring state.
- Decision: refuse unless the backend reports an approved SoundFont. Rationale: the acceptance criterion names the
  FluidSynth render; the oscillator would give a different, unlabelled measure.
- Decision: place the view in the Energy curve dock beside the panel. Rationale: "drawn beside, never replacing" and
  no new dock (no panel-catalogue change).
