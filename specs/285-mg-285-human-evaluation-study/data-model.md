# Data model: MG-285

- **StudyScale** `{id, question, levels=7, role}`; role in primary | secondary | exploratory | usability.
- **ExtendedForm** (CSV): header lines `# study`, `# rater`, `# provenance: owner-run|synthetic-test`,
  `# consent: yes|no|` then `position,code,prompt,R1,R2,X1..X5`, then one `U1..U5` usability row (may be `na`).
- **StudyResponses** `{rater, provenance, consent, ratings: [{code, position, scores{id->1..7}}], usability{id->1..7|absent}}`.
- **RatingRecord** `{rater, arm, promptId, seed, scores}`; **RatingData** `{provenance, records}`; JSON schema
  `midigenesis.study-ratings` v1 (`provenance`, `records`), loadable by the tool.
- **ComparisonSpec** `{id "A1 vs A0", treatment, reference}`; difference = treatment - reference.
- **FamilyCell** `{id, p (optional)}`; not-run cells have no p and count as p = 1.
- **ComparisonResult** `{comparison, scale, role, pairs, excluded, zeros, wPlus, wMinus, p, exact, holmAdjustedP,
  rejected, r, ciLow, ciHigh, degenerateResamples, medianSensitivityR, note}`.
- **StudyReport** JSON `midigenesis.study-report` v1: provenance, humanEvidence (bool), label, plan, results,
  limitations.
- **PowerAssumptions** `{pairs, raters, shift, stimulusSd, raterSd, alpha, replications, seed}` -> `{power, mcse}`.
- **Status** `docs/protocol/human-study/status.json` schema `midigenesis.human-study-status`:
  `status` owner-blocked | ready | collected; `participants` 0; `ratings` 0; `prerequisites`; `limitations`.
