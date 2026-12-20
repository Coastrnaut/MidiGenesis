# Data Model: Licence register primary sources (MG-1738)

**Licence source** (item of a claim's `licence_sources` array):
- `kind`: one of `project-licence-file`, `project-licence-page`, `upstream-author-statement` (primary);
  `third-party-summary` is refused by name; any other value is refused as unknown.
- `origin`: non-empty text naming where the file comes from (project, version or tag).
- `file`: non-empty file name or page.
- `sha256`: 64 lowercase hex characters, the SHA-256 of the file as reviewed.

**Scope**: a claim whose `dependencies` contains exactly `FluidSynth` or `SoundFonts` must have a non-empty
`licence_sources` with at least one primary source and no summary or unknown kind.
