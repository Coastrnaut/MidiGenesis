# Research: MG-1401

## R1 Error refusal or warning
- Decision: warning `mgl.compile.no_effect`.
- Rationale: docs/mgl/grammar/versioning.md rule 1: refusing a document that was valid is a major change (MGL 2, a
  migration step, an owner decision; Known breaks needs an owner decision). FOLLOW TRACK and THEME beside ENGINE occur in
  repository fixtures and version-corpus documents. The AC's fail condition is a note-only or silent report, which the
  warning closes; VOICING without room already uses exactly this warning (MG-1518).
- Alternatives: error refusal (rejected for now: breaking, owner decision); realising FOLLOW TRACK (no defined musical rule).

## R2 Where to report
- Decision: in `directiveNoEffectDiagnostics`, the one analysis shared by compile, preview and lint.
- Rationale: `reportUnrealized` runs in compile only, so preview and lint never showed these; one place keeps every
  surface identical (directives.h contract).

## R3 When FOLLOW HARMONY on an ENGINE track is realised
- Decision: realised when the track's engine cells all play sections whose harmony (default `main`) is the named one (or
  no name), no SNAP/TRANSPOSE is given, and the track has no theme cells (theme cells of an ENGINE track are not bent,
  because the theme follow applies only to engine-less tracks).
- Rationale: the engines already follow the section harmony, so the notes do follow the named harmony.

## R4 GENRE
- Decision: unchanged note. GENRE sets song metadata and engine/instrument defaults (MG-1396, MG-3763).
