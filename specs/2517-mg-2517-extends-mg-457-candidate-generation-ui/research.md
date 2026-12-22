# Research: MG-2517

## R1 New files versus durable_critique
- Decision: new header and source; the rule only reads `CritiqueRoundRecord`.
- Rationale: another slot changes the critique loop files; a disjoint file avoids conflicts.

## R2 The fact key
- Decision: (metric, kind, track, bar, bars); measured values excluded (clarification 1).

## R3 Label wording
- Decision: `<metric>, <track> track, bars F-T (first round: value V, typical T): rounds 1, 3; 2 rounds, 1 kept;
  candidates: <branch>` with "bar F" for one bar, the track part only for track slices, "candidate not stored" for a
  kept round without a branch, "no candidate" when none kept. Numbers printed with up to 3 decimals.
