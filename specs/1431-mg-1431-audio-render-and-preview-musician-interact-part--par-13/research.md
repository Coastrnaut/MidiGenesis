# Research: See the articulation events before the export

## R1 How the list stays equal to the file

- Decision: record each event where it is made, not in a second calculation.
- Rationale: two calculations can drift apart.
- The test does not trust this: it reads the written files with the independent reader.

## R2 Form of the list

- Decision: one event per line, `key=value` words, each line naming its track.
- Alternatives considered: JSON. Rejected for now: a person reads this first; the words are easy to split.
