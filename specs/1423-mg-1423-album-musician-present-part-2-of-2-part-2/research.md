# Research: MG-1423

- Decision: a sequence-level advisory profile outside the frozen MG-695 catalogue. Rationale: the catalogue is frozen
  (MG-702) and adding a profile needs a deviation record; the AC asks for an offered profile on the sequence, which the
  MG-1418 user profile already shows can live beside the catalogue. Alternative (a fourth catalogue profile) rejected:
  touches a frozen record.
- Decision: low set and zone size ceil(n/3). Rationale: one song for albums of up to 3, two for 4-6, three for 7-9;
  always avoidable because n - ceil(n/3) >= ceil(n/3) for n >= 2.
- Decision: weight 1,000,000 per break (the MG-1418 constant), so profile breaks dominate the lexicographic objective.
- Decision: energy = `TrackReadings::energy` of the measured readings (combined plan energy, notes per second and
  velocity), the reading every order profile uses.
