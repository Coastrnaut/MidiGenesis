# Research: MG-3483

## Decision 1: what "both versions" are
- Decision: the renderer's version (FluidSynth `fluid_version_str`) and the SoundFont file's format version (SF2 `ifil`).
- Rationale: the sound depends on both; the product version is build-dependent and already in generation_settings.json,
  so putting it in the byte-identical manifest would break MG-1041 repeat-export identity across builds.
- Alternatives: product version (rejected, above); SoundFont `INAM` name (not a version).

## Decision 2: where the entry lives
- Decision: `manifest.json` → `audio.renderer`, written only when the backend plays a SoundFont.
- Rationale: `audio` is the bundle's preview entry; conditional writing keeps every oscillator manifest byte-identical.
- Alternatives: adding versions to the MG-3522 record (rejected: changes a passed schema).

## Decision 3: reading the SF2 version
- Decision: a 4 KiB header read in the core, walking `LIST/INFO` sub-chunks for `ifil` (SoundFont 2.04 spec, section
  5: the INFO list is the first chunk of `sfbk`, `ifil` is mandatory, wMajor/wMinor little-endian WORDs).
- Rationale: no dependency, cheap, deterministic; any oddity gives `unknown`.
- Alternatives: asking FluidSynth (no API for the file version).

## Decision 4: the check
- Decision: extend `checkBundleFiles` (MG-2609), the check the CLI already runs, keyed on the record being listed.
- Rationale: AC-2 names the bundle check; oscillator bundles have no record and keep passing.
