# Data model: MG-2379

- IterationOptions += maxCollateralNotes (int, -1 off, 0..10000), newFindingSeverity (double, -1 off, 0..1),
  keepObligations (bool), recordPareto (bool).
- IterationRound += collateral (int, -1 = not measured), newFindings (finding keys), paretoNonDominated (optional bool),
  paretoCompared (int).
- IterationObligation {finding key, round}. IterationResult += obligations, obligationsRecorded (bool).
- RoundDecision {accepted, reason, newFindings, resolved}.
