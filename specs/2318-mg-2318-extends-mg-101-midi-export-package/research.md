# Research: MG-2318

- Decision: the sidecar is opt-in and separate from the mark option.
  Rationale: aiProvenance already changes the MIDI bytes (MG-1225); the sidecar adds a file, so bundles with a mark
  but without the new option keep their file list and manifest bytes.
  Alternatives: always write it with the mark (changes marked bundles' manifests; rejected).
- Decision: with no mark the sidecar says "none_recorded".
  Rationale: never invent involvement; "none recorded" is what the product knows.
- Decision: AC-2 is already met by the V3 writer since chore OPP-14 (smf.cpp skips an undeclared default tempo at tick 0;
  import clears tempoDeclared when no tempo event is at tick 0). The feature proves it with a named test for both
  routes; the V2 writer writes the default tempo at tick 0 and is the planted contrast.
- Decision: meter changes count with tempo changes for the warning (a DAW lengthens the project for either).
- Decision: warnings are printed, not written into any file, so every file keeps its bytes.
