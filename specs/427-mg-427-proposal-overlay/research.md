# Research: MG-427 Proposal overlay

- **Decision**: Diff by stable note ID over two validated scenes. **Rationale**: notes carry StableIds across
  candidates (workbench/workspace patches preserve them); ID diff is exact and linear. **Alternatives**: positional
  sequence diff (ambiguous for chords), patch-only input (host can convert).
- **Decision**: Non-colour cues = fill pattern + outline style + badge glyph, in the track colour, following the
  change-tracking convention of marking insertions and deletions with distinct decorations rather than colour only
  (S663) and the Qt brush pattern styles (S662). **Alternatives**: colour-only red/green (fails WCAG 1.4.1 and the
  MG-410 rule).
- **Decision**: Staleness by content fingerprint of the displayed scene (not object identity). **Rationale**: an
  undo that restores identical content need not drop the preview, any content change must; the roll has no revision
  token of its own. Hosts may additionally compare their workspace revision tokens.
- **Decision**: Text capped at 500 display lines; counts exact. **Rationale**: lists and screen readers stay usable.
