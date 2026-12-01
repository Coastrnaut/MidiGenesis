# Data model: MG-383 Version diff

No storage change. Values only (see contracts/version-diff.md).

| Entity | Identity | Change kinds | Fields compared |
|---|---|---|---|
| Note | stable note id | added, removed, moved (start or track), modified | articulation, duration, motif, pitch, start, track, velocity |
| Track | stable track id | added, removed, modified | channel, controls, engine, group, muted, name, program, role, solo |
| Chord | start tick | added, removed, modified | bass, duration, pitch_classes, roman, root, symbol |
| Section | start bar | added, removed, modified | bars, energy, label, tension, type |
| Constraint | constraint id | added, removed, modified | hard, kind, owner, rationale, value |
| Lock | subject + identity | before/after flag | note, track, chord, section locks; region lock entries |
| Plan | (single) | changed | state, content hash, detach reason |
| Song settings | (single) | changed | key, key_changes, meters, ppq, tempos, title |

Order: by identity ascending; lock changes by subject (note, track, chord, section, region) then identity.
