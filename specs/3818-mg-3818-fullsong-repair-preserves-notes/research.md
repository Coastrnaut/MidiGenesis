# Research: full-song repair reports changes to notes that were correct

No outside source was needed; the points come from the code of MG-1144.

## R1 Where to compare

- **Decision**: in the one check function that every arm's answers pass through.
- **Rationale**: the three arms cannot differ, and answers inside an attempt (feedback arm) are covered as well.
- **Alternatives considered**: after the run, from the stored answers. Rejected: the feedback arm keeps only an attempt's last one.

## R2 How to recognise a note

- **Decision**: exact match first, then same track and start, then same track and pitch.
- **Rationale**: answers give notes no id. A person would call a note at the same start with another pitch "changed".
- **Alternatives considered**: by position in the list. Rejected: a dropped note would shift all others.

## R3 Song version

- **Decision**: the hash of the workspace revision the window was checked against, taken at every check.
- **Rationale**: it is the identity the workspace already uses for stale writes.
- **Alternatives considered**: a new hash of the notes. Rejected: a second identity for one thing.

## R4 What to write down

- **Decision**: kind, number and changed field names.
- **Rationale**: enough to find the note; no track name or model text enters the record.
