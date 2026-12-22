# Data Model: MG-3314

- **ImpactTarget**: `tracks` (StableId set; empty = no target track), `start`, `end` ticks ([start, end)).
- **FieldCounts**: `onset, length, pitch, velocity, articulation, lock` (notes changed in that field).
- **TrackImpact**: `track` id, `name`, `notesAdded, notesRemoved, notesChanged, notesUnchanged`, `fields`
  (FieldCounts), `controlsAdded, controlsRemoved, controlsChanged`.
- **ImpactChange**: `track` name, `kind` (note | control), `id` (note id or 0), `tick`, `what` ("added", "removed",
  "changed: pitch, velocity", ...), `locked` (bool).
- **Doubling**: `editedTrack`, `otherTrack` names, `editedNote`, `otherNote` ids, `tick`, `bar`, `beat` (1-based),
  `editedPitch`, `otherPitch`.
- **EditImpact**: `tracks` (song track order of the after side, then tracks only in before), `outsideTarget`
  (ImpactChange list), `lockChanges` (ImpactChange list), `doublings` (Doubling list), `summary()` text.
