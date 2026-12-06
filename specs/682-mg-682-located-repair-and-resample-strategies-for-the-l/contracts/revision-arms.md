# Contract: revision arms (MG-682)

- Arms: `located_repair`, `resample`. Options: `rounds` 1..8 (else error `revision.bad_options`), `seed_base`,
  `stop_on_satisfied` (default false), optional brief (MG-674 re-check).
- One round = one evaluation (realisation + checks); refused rounds count.
- Round refusals: `tx:<code>`, `compile:<code>`, `span_leak` (located repair only), `recheck_broken`.
- Arm refusal (no round run): `not_located:<code>` when the located track does not play in the bars or has no engine.
- Record JSON schema `midigenesis.r6.revision_arm.v1`: `arm, case, budget, rounds_run, evaluations, unused_rounds,
  initial_distance, final_distance, satisfied, refused, rounds[{index, seed, distance, satisfied, accepted, refusal,
  recheck, hash_before, hash_after}], curve[]` (`hash_*` empty for resample).
- `compareArms`: `revision.budget_mismatch` (budgets or evaluations differ), `revision.case_mismatch`; else
  `{case, budget, curves: {arm: [...]}}`.
- Deterministic; offline; no product behaviour change.
