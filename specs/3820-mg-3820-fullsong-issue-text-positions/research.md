# Research: positions in the issue text

## R1 A second formatter, not a changed one
- **Decision**: keep MG-1144's formatter and hash; add one that appends the position.
- **Rationale**: the ruling: a changed text is a new id, and both hashes must be recorded.
- **Alternatives**: edit MG-1144's text (refused by the ruling).

## R2 Written before the privacy layer, tested after it
- **Decision**: append plain words and the song's own track name; the existing layer turns the name into its alias.
- **Rationale**: the layer replaces the JSON path, which is why the position was lost. Words and numbers pass through it. The
  privacy rule stays unchanged.
- **Alternatives**: exempt the path from the layer (changes the privacy rule).

## R3 Bases
- **Decision**: entry and section from 0, bar and beat from 1, stated in the line.
- **Rationale**: the draft's lists and the request's `section` count from 0; `from_bar` and a finding's `bar` count from 1.
- **Alternatives**: one base for all (contradicts what the model reads in the request).

## R4 Removed and changed notes
- **Decision**: only what the draft gives.
- **Rationale**: the draft names an id; its place in the song is not in the draft just checked.
- **Alternatives**: look the note up in the base song (not "from the draft being checked").

## R5 Pin and resume
- **Decision**: both compare the hash of the text in use.
- **Rationale**: a run must not mix texts. An old pin fails before a send, so the change is noticed.
