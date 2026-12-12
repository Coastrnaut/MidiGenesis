# Research: MusicXML keeps doubled pitches

## R1 Where does a repeated pitch go?
- Decision: the next voice of the same part (one more layer).
- Rationale: MusicXML cannot hold two identical pitches in one chord meaningfully (notation programs merge or flag
  them); a second voice shows a unison exactly as engravers write it (two stems).
- Alternatives: a second part (changes the part list); keep merging and only report (the current loss).

## R2 Two-track doubling
- Decision: no change needed; each pitched track is its own part, so both notes are written. The test checks it so
  that a later merge of parts cannot regress it.
