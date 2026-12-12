# Data model: MG-1265

- LabTarget: + `rawUnits` ("semitones" or empty), + `rawScale` (N > 0 from the formula, 0 = none).
- LabCandidate: + `rawValues` (per target, optional; set only for semitone targets with a known value).
- Raw band: rawLow = low * N, rawHigh = high * N (only when rawScale > 0).
