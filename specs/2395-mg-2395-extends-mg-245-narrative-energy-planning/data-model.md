# Data Model: MG-2395

- **EnergyBoundary**: from, to (section labels); planned (to.energy - from.energy); measured (e_to - e_from, or null when either section is silent); difference (measured - planned, or null).
- **SectionRegister**: label; lowest, highest (MIDI pitch or none); mean (one decimal in text, or none); change (mean - previous mean, or none when either is none); raised (label starts with "chorus" and change > 0).
- **Layer.arts**: one articulation per pitch, same order as pitches.
