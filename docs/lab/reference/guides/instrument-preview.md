# Instrument preview and the optional FluidSynth backend (MG-294)

MidiGenesis renders audio with its own original oscillator synth by default. Optionally, the studio can render
through a FluidSynth library and a General MIDI SoundFont that **you install yourself**. MidiGenesis never
downloads, bundles or links FluidSynth or any SoundFont, and it makes no network connection for this feature.

## Preview a track's instrument

Open the **Instrument preview** dock (bottom area, next to Quality/Variations/Jobs/Evaluation):

| Control | Purpose |
|---|---|
| Preview track | The track to audition |
| General MIDI program | The track's program (1-128 with its GM family); choose another to audition it |
| Preview mode | *Short phrase* (two bars around the track's median pitch; drum tracks play their own most used keys) or *Track excerpt* (the track's first four bars) |
| Preview instrument / Stop | Render the preview with the active backend and play it |
| Apply program to track | Writes the chosen program to the track as one undo step (refused for locked tracks) |

The preview uses exactly the same backend, MIDI channel, bank and program as a full render, so the instrument
you hear in preview is the instrument of the export ("same instrument": identity
`<instrument set>|ch<channel>|bank<bank>|prog<program>`, bank 128 on the drum channel).

## Optional FluidSynth backend

1. Install FluidSynth 2.x (Windows x64 zip from the official FluidSynth GitHub releases) and a GM SoundFont
   whose license you have reviewed, in a folder of your choice. Do not put them in the MidiGenesis install or
   repository.
2. In *Audio backend*, set the absolute path of `libfluidsynth-3.dll` and of the `.sf2` file.
3. Enter the SoundFont license you reviewed and the approver, then **Record SoundFont approval**. This writes an
   approved entry with the file's SHA-256 to the per-user manifest `soundfonts.json` (in the MidiGenesis
   application-data folder, next to the settings). A changed file has a different SHA-256 and is no longer
   approved.
4. **Apply**. The status line shows `FluidSynth <version> with <SoundFont>` or the reason for the fallback.

Transport playback, instrument previews and bundle WAV export then use FluidSynth; the bundle records the
instrument set (`fluidsynth-<version>/<file>#<sha256 prefix>`). Reverb and chorus are off and rendering is
single-threaded so renders are reproducible for a given library build and SoundFont.

### Fallback reasons

The original oscillator is used, with a reason, when: FluidSynth is not configured; the library path is missing,
relative or not a `.dll`; the file is not a valid x64 library or cannot be loaded; required entry points are
missing; the version is older than 2.0; the SoundFont is missing, invalid (no RIFF `sfbk` header, over 1 GiB) or
not approved; or FluidSynth cannot load the SoundFont.

The library is loaded only from the configured absolute path; its own folder and the Windows system folders are
searched for its dependencies (not the current folder or PATH). Invalid images are rejected before loading, and
Windows error dialogs are suppressed during loading.

### Limitations

- Paths with non-ASCII characters may not be accepted by FluidSynth's SoundFont loader on Windows.
- The CLI (`midigenesis`) is core-only and always uses the oscillator.
- Audibility, sound quality and a check on your own speakers are for you to judge; MidiGenesis records only
  measured render facts.

## Developer validation

- Default tests need no FluidSynth: a mock entry-point table (`test_fluidsynth_backend`, `core.fluidsynth_standalone`)
  and original substitute libraries `fake_fluidsynth*.dll` (`test_fluidsynth_loader`, `test_instrument_preview`,
  `fluidsynth.tool_selftest`).
- Opt-in real test: configure with `-DMIDIGENESIS_FLUIDSYNTH_LIBRARY=<dll> -DMIDIGENESIS_SOUNDFONT=<sf2>
  -DMIDIGENESIS_SOUNDFONT_MANIFEST=<approval manifest>` and run `ctest --preset windows-msvc-release -L real-fluidsynth`.
- Evidence tool: `fluidsynth_tool render --library <dll> --soundfont <sf2> --manifest <json> --out <dir> --pieces 3`
  writes WAVs (not committed) and `report.json` (versions, SHA-256, durations, peak/RMS, non-silence,
  identities, re-render determinism).

License review: `docs/lab/engineering/licenses-review/review-register.md` rows 14-15 and `docs/licenses/THIRD_PARTY_NOTICES.md`.
