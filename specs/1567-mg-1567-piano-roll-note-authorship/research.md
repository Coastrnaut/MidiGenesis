# Research: Who wrote each note

## Unit of authorship
- Decision: the stable note id; a note's author is the author of the newest version that added it or changed one of
  start, length, pitch, velocity, articulation, motif or owning track.
- Alternatives: per-version diff only (rejected: shows only the last change); storing authors in the song (rejected:
  changes songs and their hashes; the history already records who made each version).

## Model or person
- Decision: same rule as the MG-1225 provenance mark: authorType Agent or a recorded provider model = model; User
  without provider = person; System (imports, creation by the system) = unknown.

## Cost
- Decision: incremental tracker keyed by the last head revision; rebuild from up to 1000 versions only when the head is
  not a descendant of the cached head (branch switch, open).
