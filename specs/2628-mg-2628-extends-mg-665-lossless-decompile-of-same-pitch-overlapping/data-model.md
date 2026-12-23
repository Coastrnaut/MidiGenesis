# Data Model: MG-2628

- **DecompileOptions.readPickup** (bool, default true): read a pickup-shaped score as PICKUP. false reproduces the MG-665
  output (test seam and planted fault; no CLI option).
- **Pickup score** (derived, not stored): meters()[0] at score bar 0, meters()[1] at score bar 1, bar 0 shorter than
  bar 1, rebuilt meter map identical, no section at bar 0, no chord in bar 0, at least two bars.
- **Bar mapping**: pickup score: plan bar = score bar (0 = pickup); other scores: plan bar = score bar + 1 (unchanged).
- **Note event**: (start, duration, pitch, velocity, articulation), compared as a sorted multiset per original track
  with its overflow lanes folded on by name.
