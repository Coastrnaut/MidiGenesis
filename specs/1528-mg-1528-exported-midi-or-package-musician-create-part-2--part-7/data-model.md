# Data model: MG-1528

- **AssistantQuestion**: `key` (songMidi, trackMidi, stemMetadata, audioPreviews, noProgramChanges, excludeMuted,
  sectionClips), `text` (the dialog's label without '&'), `defaultYes` (true for the first three, false for the rest).
  Order fixed as listed (the dialog's order).
- **Answers**: one bool per question + name. Mapping to `AssistantChoice`: the same names, except
  `programChanges = !noProgramChanges`; `sectionClips` is false when the song has no sections.
