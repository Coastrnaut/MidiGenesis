# Data model: MG-1524

- `TextNotation` { `abc`, `ly` (texts); `voices`, `movedToGrid`, `drumsLeftOut` (counts); `keyChanged` (bool) }.
- Voice { name, clef (treble|bass), notes: (start unit, length units, pitch) on the sixteenth grid, no two overlapping }.
- Units: 1 unit = ppq/4 ticks. A bar of n/d has n*16/d units (must be whole, else `notation.meter`).
- Rounding: start' = round(start/unit), end' = round(end/unit), end' >= start'+1.
- Key: tonic 0..11 + scale; major/ionian, minor/aeolian, dorian, phrygian, lydian, mixolydian, locrian kept; other scales map by
  their third (contains a minor third -> minor, else major) with keyChanged = true.
