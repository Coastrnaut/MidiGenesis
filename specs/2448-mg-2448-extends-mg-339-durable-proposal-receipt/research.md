# Research: MG-2448

- Decision: compare scores by the score component hash (encodeEnvelope(...).score.hash against RevisionRecord::scoreHash).
  Rationale: the stored score hash is canonical; plan, locks and constraints are not part of "landed" (spec assumption). Alternative: envelope hash - an approval may record a different plan state, so it would miss real landings.
- Decision: the candidate's proposed envelope is read from its mg.candidate/1 document ("envelope" field), decoded with every component hash verified (same steps as RequestJournal::proposal).
  Rationale: restores exactly what MG-339 stored. Alternative: going through a proposal id - a candidate has one proposal, but the attempt is the caller's key.
- Decision: the first-parent walk reads RevisionRecord::parents[0] from the head until the base (exclusive); at most 100000 steps.
  Rationale: the branch's own line of versions; merges count through their first parent. Alternative: whole graph search - could report a version on another line.
- Decision: the Original is `snapshotAt(base)` whose revision envelopeHash must equal the stored record's envelopeHash.
  Rationale: immutable stored version by id. Alternative (planted): `snapshot(branch)` = latest head.
- Decision: the request state shown is `outcomeName(classifyOutcome(...))` from MG-341.
