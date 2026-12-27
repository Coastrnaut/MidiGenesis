# Research: MG-3337

## R1 What "voice" means for MIDI
- Decision: the score writer's voice, from the same layer rule, computed by scoreVoices.
- Rationale:
  - MIDI files have no voices.
  - The ask's concrete case (CX014-0183) is two same-pitch unison notes with different releases, which is exactly what the
    writer puts in voice 1 and voice 2.
  - One numbering for both targets lets a musician compare them (CX016-0259).
- Alternatives considered:
  - the MIDI channel: rejected, because both notes share it;
  - voice 0 everywhere: rejected, because it fails the ask.

## R2 Overrun measures and dangling ties
- Finding: the writer pads bars and closes ties, so a song's own export should never contain them. Both kinds exist in the
  reader (musicxml_import.cpp:586, 810) to catch writer faults and foreign scores.
- Decision: the preview reports them whenever the in-memory score contains them. The draft's rows are tested by passing a
  planted score to previewScore. A live song gives them only through a writer fault, and that is what they guard against.

## R3 Where the preview lives
- Decision: a new `studio export preview` row.
- Rationale: `studio export` writes files, and the preview must write none.
- Alternatives considered: `studio export --dry-run` (rejected: it would mix a side-effect command with a read-only one).

## R4 Reuse
- Decision: reuse exportRisks, toMusicXml, scoreNotation and musicXmlLosses as they are. Nothing is moved.
