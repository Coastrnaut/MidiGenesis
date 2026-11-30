# Data model: MG-157 MGL compiler

- **CompileLimits**: `maxNotes` (1,000,000).
- **CompileOptions**: `seed` (uint64, default 1), `registry` (null = built-in), `base` (const Composition*, optional), `limits`.
- **SourceMapEntry**: `kind` (track | section | chord | notes), `scorePath` (`/tracks/i`, `/sections/j`, `/chords/k`,
  `/tracks/i` for notes), `astPath` (`/tracks/i`, `/sections/j`, `/harmonies/h`, `/patches/p`, or `` for locked base material),
  `location` (text location or unknown), `origin` (engine id, `theme:<name>`, `harmony:<name>`, `patch`, `base_lock`),
  `section` (section name for notes, may be empty), `noteIds` (ascending).
- **SourceMap**: `entries`; `forNote(id)` → entry pointer or null.
- **CompileResult**: `composition` (optional mg::Composition), `diagnostics`, `sourceMap`, `patchReport`; `ok()`.
- **RequestProjection**: `request` (gen::ComposeRequest), `diagnostics` (notes `mgl.compile.request_lossy`).

Relationships: every note id in `composition` appears in exactly one `notes` entry; every track/section/chord index has one entry.
