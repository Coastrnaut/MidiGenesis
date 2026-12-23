# Research: MG-3921

- Decision: order inside the bank group by controller number (0 before 32), stable. Rationale: the MIDI 1.0 bank select convention
  is MSB then LSB, then the program change; a stable order keeps two MSB values in their stored order. Alternative: keep only the last
  MSB and LSB (changes the event count and the round trip).
- Decision: read the order from the written file (before import). Rationale: the importer could hide a wrong order.
- Decision: role from the channel and program (no mark), as the importer does today.
