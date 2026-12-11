# Contract: comment rewording rules

1. "Round N" (N any round number) next to a feature id or group id is removed: "MG-922 (Round 7 G4)" -> "MG-922 (G4)".
2. A round-prefixed plan id (`R6-211`, `R8F08-AC04`) is removed when the same comment names an MG id; otherwise it
   stays and is listed in `evidence/kept-lines.tsv` with reason `plan-id`.
3. Comments that name a CTest test or a path under `docs/lab/engineering/rounds/` are not edited.
4. No comment loses its MG id, its contract path or its meaning; no code token changes.
5. String literals are not edited (research R2).
