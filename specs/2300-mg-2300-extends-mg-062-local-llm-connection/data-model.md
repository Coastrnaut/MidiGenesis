# Data model: MG-2300

- **Play status message** (transient text, not stored): `<describe> (<source>)`.
  - `<source>` = `FluidSynth <version>` when FluidSynth plays.
  - `<source>` = `original oscillator synth` when the oscillator plays and nothing fell back.
  - `<source>` = `original oscillator synth; FluidSynth cannot be used: <cause>` when `fellBack` is true.
- Inputs: `describe` (transport description), `BackendResolution` (`usingFluidSynth`, `fluidVersion`, `fellBack`,
  `cause`). No new fields; nothing persisted.
