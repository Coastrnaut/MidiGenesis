# Research: selected range (MG-1584)

- Decision: carry whole bars (1-based inclusive) and resolve ticks through the time map. Rationale: bars are the musical
  unit the person selected; the MG-453 instruction already stores bars; ticks derived with one meter would shift after a
  meter change. Alternative: carry ticks; rejected (the AC's failure mode).
- Decision: one Qt-free selection-to-context function. Rationale: every surface gets the same range; testable without Qt.
