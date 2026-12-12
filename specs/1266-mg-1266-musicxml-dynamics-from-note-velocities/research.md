# Research: dynamics from velocities

## R1 Band table
- Decision: eight equal 16-wide bands from 24 (ppp 1-23, pp 24-39, p 40-55, mp 56-71, mf 72-87, f 88-103, ff 104-119,
  fff 120-127).
- Rationale: matches the common MIDI convention (pp ~33, p ~49, mp ~64, mf ~80, f ~96, ff ~112) with each nominal value
  inside its band.
- Alternatives: per-song relative bands (not stable across songs); six levels (loses ppp/fff).

## R2 When to write a mark
- Decision: first onset of the part and every change of level; one level per onset (loudest note).
- Rationale: matches engraving practice (a mark holds until the next); AC-2 requires one mark (or none) for a flat part.

## R3 Playback value
- Decision: `<sound dynamics>` = round(100 * velocity / 90), the MusicXML convention (100 = forte velocity 90).
