# Data model: Song-level theme stream

- **CompileOptions.songTheme** (bool, default false).
- **PhraseStructureEntry**: `track` (string), `section` (string), `sectionIndex` (int, arrangement order), `labels`
  (vector<string>; each `A`..`Z`, then `A2`..; optional trailing `'`; `-` for an empty phrase).
- **CompileResult.phraseStructure**: vector<PhraseStructureEntry>, in track order then section order; empty when the
  option is off.
- **Metadata**: `mgl.theme_stream = "song"` only when the option is on.
