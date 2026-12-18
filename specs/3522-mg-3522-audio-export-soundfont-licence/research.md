# Research: MG-3522

## R1 Where sound files are written with a SoundFont
- Decision: cover `exporter::renderWav` with a backend and `exportBundle` (`preview.wav`, `audioBackend`).
- Rationale: these are the product paths that write a sound file from a caller-supplied backend; the GUI production
  export passes the selected FluidSynth backend to the bundle.
- Alternatives: the export assistant's previews (its plan, which the person confirms, is made without the backend; adding
  an unplanned file would break its "files outside the plan are never touched" rule): follow-up. `studio listen packet`
  (listener folder must not name the renderer; key folder provenance already holds the SoundFont hash): unchanged.
  `midigenesis render` and loop/A-B renders use the oscillator only: no SoundFont, nothing to record.

## R2 Where the licence comes from
- Decision: the approval manifest entry's `license` (MG-294), passed into `FluidSynthConfig` by the two places that build
  a FluidSynth backend (qt loader, `studio listen` host).
- Rationale: approval is the moment a person records the licence; the product never reads licence files.
- Alternatives: reading INFO chunks of the .sf2 (ICOP copyright): not a licence, and reading the SoundFont again is
  outside FR-009.

## R3 Record naming and format
- Decision: `<sound file name>.soundfont.json`, schema `midigenesis.soundfont_record/1`, Json dump with indent 1 and a
  final newline, keys sorted by the Json object (deterministic).
- Rationale: one record per sound file even in shared folders; matches other JSON sidecars of the export unit.

## R4 Byte guard
- Decision: write the record only when `SynthBackend::soundFont()` returns a value; the oscillator returns none.
- Rationale: guard rail "render paths Music uses must keep their bytes"; WAV bytes are computed before the record.
