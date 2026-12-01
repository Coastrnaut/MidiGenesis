# Data model: MG-514

Decision table (`decideInstrumentSource`):

| Requested | FluidSynth usable | Configured | useFluidSynth | fellBack | code | banner starts with |
|---|---|---|---|---|---|---|
| oscillator | any | any | no | no | instrument.oscillator_selected | "Original oscillator instruments" |
| fluidsynth | yes | yes | yes | no | fluidsynth.ok | "FluidSynth with an approved SoundFont" |
| fluidsynth | no | any | no | yes | FluidSynth cause | "FluidSynth was selected but cannot be used (cause)" |
| automatic | yes | yes | yes | no | fluidsynth.ok | "Automatic: FluidSynth" |
| automatic | no | no | no | no | fluidsynth.not_configured | "Automatic: original oscillator instruments" |
| automatic | no | yes | no | yes | FluidSynth cause | "Automatic: FluidSynth is configured but cannot be used (cause)" |

`SoundFontRights`: name, file, sha256 (lower case), license and approver. Only entries that are approved, with a license, an approver and a SHA-256, are included. Entries are deduplicated by SHA-256 and sorted by name.

Setting: `audio/instrumentSource` ∈ {automatic, oscillator, fluidsynth}. Any other value is read as automatic.
