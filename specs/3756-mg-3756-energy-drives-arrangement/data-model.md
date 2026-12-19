# Data model: MG-3756

- Document.arrange_energy: bool, default false (JSON omitted when false).
- Track PARAM energy_entry: number 0..1, track parameter only.
- SectionContrast: name, energy (optional), playing (count), per track {name, role, onsets, onsetsPerBeat, meanVelocity,
  low, high, plays}.
- ContrastPair: from, to (SectionContrast), belowIntent (bool).
