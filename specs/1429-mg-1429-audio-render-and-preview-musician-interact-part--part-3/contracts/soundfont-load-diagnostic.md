# Contract: SoundFont load diagnostic (MG-1429)

Header `midigenesis/qt/fluidsynth_loader.h`:

- `struct SoundFontSpelling { QString label; std::string bytes; };`
- `std::vector<SoundFontSpelling> soundFontPathSpellings(const QString& path);` first entry = UTF-8 as given (native separators).
- `Result<SoundFontSpelling> chooseSoundFontSpelling(const exporter::FluidApi& api, const QString& path, const std::vector<SoundFontSpelling>& spellings);`
  returns the first spelling `probeSoundFont` accepts; else fails with `soundfont.path_encoding` (path has a non-ASCII character) or
  `soundfont.load_failed` (ASCII path; message unchanged from the exporter).

Diagnostic code `soundfont.path_encoding`, message form:
`SoundFont <file> could not be loaded because its folder path contains the non-ASCII character '<c>' that this FluidSynth library cannot open; move it to a folder whose path uses plain letters`.

`resolveBackend` keeps its signature; on fallback `code` is the code above and `reason` adds " - using the original oscillator instruments".
The renderer config's `soundFontPath` is the `bytes` of the chosen spelling.

Test: CTest `qt.fluidsynth.non_ascii_soundfont_path` runs `mg_qt_tests test_fluidsynth_loader nonAsciiSoundFontPath`.
