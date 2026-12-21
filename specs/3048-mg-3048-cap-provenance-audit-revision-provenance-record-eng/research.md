# Research: MG-3048

- **Decision**: walk all parents, not only the branch's own versions. **Rationale**: a draft merged into the song holds the steps that made the phrase.
  **Alternatives**: `history(branch)` (loses the merged side).
- **Decision**: a version is a step when the phrase differs from that of every parent. **Rationale**: a merge that only takes over the draft's
  phrase is not where the phrase was made; the draft's version is. **Alternatives**: every version with "bass" in its scope text (scope is free text).
- **Decision**: notes are compared by start, length, pitch, velocity and articulation, not by number. **Rationale**: numbers may change in a merge
  while the music stays. **Alternatives**: note numbers.
- **Decision**: the track is followed by its number, and by its name where a merge gave it another number. **Rationale**: MG-3559 renumbers new
  tracks. **Alternatives**: number only (would cut off the draft's steps).
- **Decision**: "closed" means that every parent named by a version could be read and matched its hash, down to a version without parents.
  `snapshotAt` already refuses a content that does not match (ws.store errors), so an altered version makes the walk "open".
- **Decision**: the export writes the bytes that the command prints with `--json` for the record. **Rationale**: SC-002 can compare them directly.
