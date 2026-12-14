# Research: MG-3573

## R1 Where the text lives
- Decision: in the score metadata (`mgchart.source` and siblings), part of the version's content hash.
- Rationale: the envelope already stores and hashes the score; no new blob kind and no second store.
- Alternatives: a new blob kind (rejected: schema change); the plan slot (rejected: holds MGL documents only).

## R2 Placement text location
- Decision: re-read the text with readChart; the placement id `s<section>.l<statement>.p<position>` gives the line; the reader's own splitting of several placements on one line (comma followed by a letter or underscore) gives the item; the first word of the item is the pattern name.
- Rationale: the same rules as the reader, so the edited item is exactly the placement the id names.

## R3 Option edit
- Decision: replace the value of an existing `key=` word in the item, or append ` key=value` at the item's end; the rest of the line and file is untouched.

## R4 Private copy
- Decision: the pattern's definition block is the lines from its PAT line up to (not including) the next PAT, SECTION, LAYER or END OF SONG statement line; it is copied verbatim with the name word replaced and inserted after the block; line endings follow the file's first line ending.

## R5 Where the protection runs
- Decision: inside WorkspaceService's commit checks, after the declared-scope check, by calling checkAiChartNotes(base score, proposed score, kind, caller).
- Rationale: every engine, agent and command path ends in commit; a check elsewhere could be skipped.

## R6 What counts as touching a note
- Decision: an AI-written note of the base (by note id) that is missing in the proposed score or differs in start, duration, pitch, velocity or motif id.
