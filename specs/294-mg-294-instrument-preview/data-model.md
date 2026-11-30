# Data model: MG-294 Instrument preview

## FluidApi (core)
Function-pointer table for the FluidSynth C API subset; `missing()` lists unresolved required entries.
Required: new/delete settings, settings setnum/setint, new/delete synth, sfload, program_change, bank_select,
noteon, noteoff, cc, pitch_bend, write_float, version_str. Optional: set_log_function.

## FluidSynthConfig (core)
`libraryPath` (absolute .dll), `soundFontPath` (absolute .sf2/.sf3), `gain` 0.05..2.0 (default 0.6).

## SoundFontInfo (core)
`path`, `bytes`, `sha256` (lowercase hex). Validation: exists, regular file, 12..1 GiB bytes, `RIFF....sfbk`.

## SoundFont approval (MG-098 manifest entry)
`name`, `file`, `license` (not empty/unknown), `sha256` (64 hex), `approved`, `approver`, optional `approved_on`.
Matching: approved entry with equal sha256 (case-insensitive). Shipped manifest stays empty; user-local manifest
`<AppData>/soundfonts.json` (`schema: midigenesis.soundfont-manifest`).

## InstrumentIdentity (core)
`instrumentSet` (backend name), `channel` 0..15, `bank` (128 if channel 9 else 0), `program` 0..127.
String form `"<set>|ch<channel>|bank<bank>|prog<program>"`.

## PreviewRequest (core)
`trackId`, `mode` (Phrase|Excerpt), `programOverride` (-1 = track program), `tempoBpm` 100, `bars` 4 (excerpt).

## BackendResolution (service)
`backend` (shared_ptr<SynthBackend>), `usingFluidSynth`, `reason` code+text, `fluidVersion`, `soundFontSha256`.

Reason codes: `fluidsynth.not_configured`, `fluidsynth.library_missing`, `fluidsynth.load_failed`,
`fluidsynth.entry_points_missing`, `fluidsynth.version_unsupported`, `soundfont.missing`, `soundfont.invalid`,
`soundfont.unapproved`, `soundfont.load_failed`.
