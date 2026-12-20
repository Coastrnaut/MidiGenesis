# Data Model: Who wrote each note

| Entity | Fields |
|--------|--------|
| NoteAuthor | Unknown, Person, Model |
| AuthoredVersion | song (composition), author (NoteAuthor), restores (optional index of an earlier list entry) |
| NoteAuthorship | notes: stable id -> NoteAuthor; known (history read); truncated (more than 1000 versions) |
| TrackAuthorship | person, model, unknown counts for one track of the shown song |

Changed note = present before and after with any difference in (track, start, duration, pitch, velocity,
articulation, motif); lock flags are ignored. Added note = id not in the previous version.
