# Research: origin of accepted notes

## Where the origin comes from

- Decision: from the versions and the text that an acceptance already records ("partial <version> <selection>", "promote <version>").
- Rationale: no migration, works for existing songs, nothing to keep in step.
- Alternatives considered: a field on every note (changes the format and every hash); a side table (can disagree with the versions).

## Notes keep their number, mostly

- Decision: a note is the same in an older version when it has the same number in the same track, else when it sounds the same there.
- Rationale: a merge may give new notes new numbers (MG-3559); within a branch numbers are stable, so an edit is recognised by number.

## When is a held note a problem

- Decision: only when the result has two notes of one pitch sounding together on one track that neither the song nor the candidate has.
- Rationale: that is the one case in which the selection itself damages the music. Other held notes are reported, not refused.
- Alternatives considered: refuse every held note at an edge (blocks ordinary pads); cut the note (writes music nobody proposed).
