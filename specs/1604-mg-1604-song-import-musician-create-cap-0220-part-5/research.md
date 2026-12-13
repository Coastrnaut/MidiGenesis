# Research: reading a damaged MIDI file

- Decision: when the declared length does not lead to another chunk or the end of the file, the track ends at its end mark or before the next "MTrk". Rationale: this
  finds the true end in both directions, too short and too long. The letters can also stand in a text; they are only searched when the length is wrong.
- Decision: no skipping of single bad bytes inside a track. Rationale: with running status every byte can look like a note, so this would invent notes.
- Decision: the strict reader runs first and its limit errors are final. Alternative: only the checks inside the lenient walk; rejected, two ways to the same
  refusal are harder to keep equal.
