# Data model: MG-1959

- **Document.style**: optional string; 1-32 characters of `[a-z0-9_]` after lower-casing; at most one per document.
- **Compiled metadata `mgl.style`**: the style string, set only when STYLE is stated (as `mgl.genre`).
- **Brief genre**: optional string read from a brief file (composer brief `genre`, or `hints.genre`); resolved to a
  preset id when it names one by id or name (any case).
- **Brief check result**: diagnostics only: `mgl.brief.genre_mismatch` (error), `mgl.brief.style_mismatch` (error),
  `mgl.brief.no_genre` (note), `mgl.brief.unstated` (note).
