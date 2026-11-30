# Quickstart: MG-294 Instrument preview

## Default (no FluidSynth)

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-debug -j 16
ctest --preset windows-msvc-debug -R "fluidsynth|instrument_preview"
```
Expected: mock-table, substitute-DLL and fallback tests pass; no FluidSynth needed.

## Real FluidSynth (opt-in)

1. Install FluidSynth (zip) and an approved SoundFont outside the repository (see docs/guides/instrument-preview.md).
2. Configure: `cmake --preset windows-msvc -DMIDIGENESIS_FLUIDSYNTH_LIBRARY=<abs dll> -DMIDIGENESIS_SOUNDFONT=<abs sf2> -DMIDIGENESIS_SOUNDFONT_MANIFEST=<abs approval manifest>`.
3. `ctest --preset windows-msvc-release -L real-fluidsynth` → `real_fluidsynth.render` passes with non-silent output.
4. Evidence: `fluidsynth_tool render ... --out .autonomy/evidence/MG-098/real-fluidsynth/<stamp>` (WAVs are not committed; the report is).

## Studio

Instrument preview dock: set the library and SoundFont paths, record the approval (license + approver),
Apply; pick a track and press Preview instrument. The status line names the backend or the fallback reason.
The local speaker check is a separate human step.
