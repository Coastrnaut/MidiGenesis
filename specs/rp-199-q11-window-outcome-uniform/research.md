# Research: RP-199 Q11 decisions

## D1. Variant

- **Decision**: A (uniform Q1..Q11, every cell) iff the F0 exit receipt for sub-check 11 is PASS, else B (Q11
  descriptive, every cell); rule in H1, outcome in H2 (design v6.5 §6 [v6.2: N1]; b98 §3). b108's "owner's words"
  branch is superseded by v6.5.
- **Rationale**: one endpoint for every cell; Q11 is the only check on the wire record itself (b98 §3 reasons 1-4).
- **Alternatives**: b87 "schema gap -> not estimable -> Q1..Q10 per song" (rejected: per-song mix); b85r6 "Q11
  descriptive" (rejected by b98 §3 reason 4 for the window route).

## D2. Window outcomes

- **Decision**: one value per required window: `accepted` (passing), `accepted_after_recovery` (passing),
  `missing_result`, `truncated`, `refused`, `offline_material`, `contradiction`, `linkage_mismatch`, `not_attempted`
  (all failing). Decision order in q11-rule §4.
- **Rationale**: names b81/b87/b98 cases; one failing value per defect class keeps reports readable.

## D3. Stop reasons

- **Decision**: failing normalised stop reasons `max_tokens`, `length`, `model_context_window_exceeded`, `refusal`
  (refusal only as the pinned signal, design v6.5 §10); failing flags `response.truncated`, `context.exhausted`.
- **Rationale**: r19-07 Q11 row and b98 §3.

## D4. Variant B consequence

- **Decision**: in B, Q10's "accepted answer" requires a successful, non-truncated, non-refused linked wire `result`;
  notes from other answers are `unattributed` (Q10 = 0). Handed to the RP-198 rule as a B-only clause (q10-rule
  unchanged in A).
- **Rationale**: b108 Q11-2 requires Q1/Q10 to still reject truncated accepted material in B.
