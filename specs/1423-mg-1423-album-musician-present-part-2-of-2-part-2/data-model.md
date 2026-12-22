# Data model: the low_energy member of `album sequence`

- LowEnergyPlan: lowSet (indices into the measured tracks, ascending energy, ties by album position), zone size z =
  ceil(n/3) (positions 1..z).
- JSON `low_energy`: profile "low-energy-v1"; low_set: [{id, energy}] (ascending energy); opener_zone: [1..z];
  positions: [{id, position}] of the proposed (chosen) order, 1-based; breaks: integer >= 0; keeps_away: breaks == 0;
  statement: plain text.
- Only present when the profile is low-energy-v1 and at least two tracks are measured.
