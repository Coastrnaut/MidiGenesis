# Research: E29 (MG-787)

- Decision: O = 12 `single` runs at seeds S..S+11. Rationale: the entry takes O's realisations in frozen seed order
  and needs the note-level share per realisation; `auto run --arm best-of-n` records only satisfied/hard totals per
  candidate. Alternative: best-of-n candidates (rejected: no per-check results).
- Decision: per-evaluation checks from `studio auto log`. Rationale: the MG-762 log records each evaluation with its
  checks; `auto curve` has only best-so-far totals over every hard check (plan-level included).
- Decision: census k over the O single-pass shares. Rationale: research ruling 2026-12-06 (k < 5 -> not testable).
- Decision: `objective_seam_ids` in the manifest block and out of the guard report. Rationale: research ruling; the
  product guard ids are seam metrics plus `recurrence.exact_ceiling` (MG-761 e29HeldOutGuardIds).
- Alternatives considered: one `best-of-n` run per cell (no per-realisation checks); `auto curve` alone (totals over
  every hard check, plan-level fields included, so the note-level share cannot be read); a separate seam detector
  (out of scope: the guards are the product's held-out ids).
