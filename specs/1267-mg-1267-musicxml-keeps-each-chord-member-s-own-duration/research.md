# Research: MusicXML keeps each chord member's own duration

## R1 Voices or separate staves?
- Decision: extra voices in the same part (`<voice>2</voice>`, `<backup>`, `<forward>`).
- Rationale: MusicXML 4.0 defines voices for independent rhythms on one staff; every notation program imports them;
  the part list and part ids stay the same.
- Alternatives: one part per length (changes the part list, splits one instrument); ties from a shorter chord to a
  longer note (wrong rhythm reading).

## R2 Which layer keeps voice 1?
- Decision: the longest quantized length.
- Rationale: it is what voice 1 already writes, so onsets with one length are byte-identical and existing clipping at
  the next onset still applies to voice 1.
- Alternatives: the shortest length first (changes every existing score with mixed lengths in voice 1).

## R3 Gaps in extra voices
- Decision: `<forward>` with the voice number, not rests.
- Rationale: hidden spacing keeps the page clean; MusicXML 4.0 allows `forward` with `voice`.
- Alternatives: visible rests (clutter, and doubles the rest count of every measure).

## R4 Clipping of extra-voice notes
- Decision: an extra-voice note is clipped to the clipped voice-1 length of its onset.
- Rationale: every extra layer is shorter than voice 1, so it only needs clipping when voice 1 is clipped; voice streams
  then never overlap themselves.
