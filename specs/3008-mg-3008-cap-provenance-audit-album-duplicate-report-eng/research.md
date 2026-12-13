# Research: The album duplicate alert names what it compared

## R1 Source of the versions

- Decision: take branch and version from the snapshots that the command has already loaded for the notes.
- Rationale: a second read could see a newer head and name a version that was not compared.
- Alternatives: the album's own revision (already shown; it doesn't move when a song is edited).

## R2 Names

- Decision: `tracks: [{id, branch, song_revision}]`, the names of the album export's track list.
- Rationale: one reader handles both. `branch` and `song_revision` are null when the track has no song.

## R3 Place

- Decision: beside `report`, not inside.
- Rationale: the report's schema and the recorded reports that tests read stay as they are.

## R4 How the test rejects

- Decision: one function in the test script lists what an alert lacks. It is given the real alert and copies from which one part was removed.
- Checked parts: one row per album track in order; a version on each row with a branch; every track named in a compared pair has a version; the
  exempted list is there and each entry names song, motif, track and bars; every flag and every limit states its status.
- Alternatives: a schema file (it would not tie the rows to the compared pairs).

## R5 Moving one song

- Decision: the test edits the branch of one track with one added note through `studio edit apply` and compares the two lists.
