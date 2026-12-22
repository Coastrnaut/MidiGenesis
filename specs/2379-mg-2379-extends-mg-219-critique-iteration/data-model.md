# Data Model: MG-2379

| Entity | Fields | Rules |
|--------|--------|-------|
| IterationOptions (extended) | maxCollateralNotes (-1 off, 0..10000), newFindingSeverity (-1 off, 0..1), keepObligations (bool), recordPareto (bool) | validated by validateIterationOptions; defaults are off |
| IterationRound (extended) | collateral (-1 unmeasured), newFindings (keys), paretoNonDominated (optional bool), paretoCompared (int) | JSON only while the policy is on |
| IterationObligation | finding (key), round (1-based) | added when an accepted round resolves the finding; result keeps them in round order |
| IterationResult (extended) | obligations, obligationsRecorded | `obligations` in JSON only when recorded |
| RoundDecisionInput | before, after, measures, margin, brokenBrief, collateral, policies, obligations | pure input |
| RoundDecision | accepted, reason, newFindings, resolved | reason from the first rule that holds |
| Minimal candidate | round index | earliest accepted round whose after load equals final load to 6 decimals |

State: a round is decided once; an accepted round's resolved keys join the obligation set before the next round.
