# Research: MG-2119

## R1 Where the score loses a key change
- Decision: report the replaced and the same-signature changes. The score bytes stay the same.
- Rationale: MusicXML has one key per measure in a part. Writing both changes would need a mid-measure key, which readers handle
  poorly.
- Alternatives considered: a mid-measure `<key>` element (rejected: it changes the bytes of existing scores, and readers differ).

## R2 Bank order
- Decision: test first. V3 already writes the order.

## R3 Atomic export
- Decision: test through the studio fault switches. The writer-level kill test already exists.

## R4 Plan fields in the file
- Decision: two new song-mark kinds under the existing opt-in.
- Rationale: default bytes are kept, and the format matches mg:chord.
- Alternatives considered: a sequencer-specific meta event (FF 7F; rejected: less readable, and no existing reader in the code).

## R5 Neighbours
- Decision: test first. The token rule already guards the previous folder.
