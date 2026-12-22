# Research: MG-2722

## R1 What a duplicated note is
- Decision: a note-on (velocity above 0) of a pitch that is still sounding on the same file track and channel.
- Rationale: an identical doubled note and an overlapping restrike both appear this way; doubling on another channel is
  deliberate orchestration.
- Alternatives: same start and pitch only - misses restrikes; across tracks - flags deliberate doubling.

## R2 When a key signature is untrusted
- Decision: the settled tick-0 key is C major from a key signature, no mg:key text, at least 16 onsets off channel 10,
  under 70% of them in C major's pitch classes.
- Rationale: C major is the common DAW default; a tune in a key with three or more accidentals has well under 70% of
  onsets in C major, while a C major tune with chromatic passing notes stays far above it.
- Alternatives: a key estimate from analysis - the midi module must not depend on analysis; any key - only C major is
  the default that DAWs write.
