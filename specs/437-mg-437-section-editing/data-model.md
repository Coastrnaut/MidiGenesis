# Data model: MG-437 Section editing

No persisted schema change. New transient types (Qt-free):

| Type | Fields | Rules |
|------|--------|-------|
| `SectionEditRequest` | `op` (Move, Duplicate, Resize, Split), `section` (index in `Composition::sections`, the timeline `SectionEntry::index`; the result lists sections in start-bar order), `value` (Move: destination section index, `sections.size()` = end; Resize: new bars >= 1; Split: offset 1..bars-1; Duplicate: unused), `notes`, `harmony` (FollowSection / StayInPlace) | validated before any computation |
| `SectionEditSummary` | `notesMoved`, `notesCopied`, `notesRemoved`, `notesShortened`, `controlsMoved`, `controlsCopied`, `controlsRemoved`, `chordsMoved`, `chordsCopied`, `chordsRemoved`, `chordsShortened`, `keyChangesMoved`, `keyChangesCopied`, `keyChangesRemoved`, `sectionsBefore`, `sectionsAfter` (lines "label: bars a-b"), `notices` | exact counts |
| `SectionEditPreview` | `baseFingerprint`, `result` (Composition), `summary`, `label` | never persisted |

State transitions (panel): Idle -> Previewed (valid preview, commit enabled) -> Committed (one undo step) or
Invalidated (document changed; commit disabled until a new preview). A refused preview shows the error and keeps commit
disabled.

Errors: `section.bad_index`, `section.bad_target`, `section.bad_size`, `section.bad_split`, `section.overlap`,
`section.meter_varies`, `section.locked`, `section.stale_preview`.
