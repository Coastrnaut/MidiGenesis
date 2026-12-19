# Data model: MG-3756

- Document.arrange: "energy" or absent (JSON key `arrange`, omitted when the statement is absent).
- Track PARAM energy_entry: number 0..1, track parameter only.
- SectionContrast: name, energy (optional), playing (count), per track {name, role, onsets, onsetsPerBeat, meanVelocity,
  low, high, plays}.
- ContrastPair: from, to (SectionContrast), belowIntent (bool).
