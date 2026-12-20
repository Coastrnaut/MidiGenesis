# Data model: MG-1452

- **ReimportCounts**: notesAdded, notesRemoved, notesChanged, controlsAdded, controlsRemoved, tempoChanges (all
  non-negative integers). Equal music gives all zero.
- **ReimportCandidate**: origin (version id and sequence), branch (the new draft branch record), commit (the new
  version), source (file name, SHA-256, dropped items, warnings), counts, originFromManifest (bool).
- Lifecycle: refused (nothing stored) | stored (one branch record, one version). The draft is later promoted or left
  alone by the existing candidate flow.
