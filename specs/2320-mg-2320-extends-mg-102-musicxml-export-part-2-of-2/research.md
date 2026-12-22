# Research: MG-2320
- Decision: no product change; prove MG-1225, MG-1266 and MG-2246 with named tests.
  Rationale: code reading (src/export/package.cpp toMusicXml; src/export/musicxml_import.cpp identification and harmony
  reading) shows all four items met. Alternative: a second identification field (`<encoding-description>`) for AC-2,
  rejected: the ledger wording repeats AC-1, and one field is what MG-1225 specified.
- Planted faults: comment out the mark write (ac1, ac2), the dynamics write (ac3), the harmony write (ac4).
