# Research: MG-1429 non-ASCII SoundFont paths

## R1 How FluidSynth opens a SoundFont path

- Decision: treat the path handed to `fluid_synth_sfload` as opaque bytes and try lossless spellings in order.
- Rationale: FluidSynth 2.2 and newer convert the UTF-8 path to UTF-16 on Windows; older 2.x builds pass it to `fopen`, which uses the ANSI code
  page, so `Klänge` in UTF-8 names a different (missing) file. The project accepts any 2.x library (`kMinFluidMajor` = 2), so both occur.
- Alternatives: require FluidSynth 2.2+ (rejected: users already run older builds and the refusal would be a regression); copy the SoundFont to
  an ASCII temp folder (rejected: hundreds of MB, and the approved file must stay the one fingerprinted).

## R2 Which spellings are lossless

- Decision: (1) UTF-8 as given; (2) Windows only: `GetShortPathNameW` result when non-empty and pure ASCII; (3) Windows only: the ANSI code page
  spelling (`WideCharToMultiByte(CP_ACP, WC_NO_BEST_FIT_CHARS)` with no default char used) and only if `MultiByteToWideChar(CP_ACP)` gives back
  the exact original path. Duplicates are dropped.
- Rationale: best-fit mapping can turn `ō` into `o`, naming a different file; the round trip rules that out.
- Alternatives: always use the short path (rejected: 8.3 names can be disabled per volume, and paths in logs should stay readable).

## R3 When to say "encoding"

- Decision: `soundfont.path_encoding` only when every spelling was refused, the path has a non-ASCII character, and the file already passed the
  existing checks (exists, RIFF sfbk header, fingerprint, approval). Missing keeps `soundfont.missing` (from `inspectSoundFont`), ASCII refusal
  keeps `soundfont.load_failed`.
- Rationale: AC-2 fixtures fail both a generic message for the encoding case and an unconditional encoding message.

## R4 Test fixtures

- Decision: the substitute `fake_fluidsynth` library already opens paths with `fopen` (ANSI on Windows), so it reproduces the old build. On a
  Western or UTF-8 code page with or without short names at least one spelling of `Klänge` loads. The pure encoding failure is reproduced with the
  in-process mock in `refuseNonAscii` mode and the UTF-8 spelling alone, independent of the machine's code page.
