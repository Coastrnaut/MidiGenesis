# Research: MG-1222

- **Decision**: no pooling switch in the plan. **Rationale**: owner Q5 strict ("never pooled"); research v2 §4's
  parity-then-pool path is superseded. **Alternatives**: a `backend` stratum flag (gap analysis D3) - rejected by Q5.
- **Decision**: fail (exit 5) lists every defect; malformed input refuses (exit 7). **Rationale**: matches token-bound
  (verdict vs input refusal) and lets one run show every fix. **Alternatives**: first defect only (rejected: slower fix loop).
- **Decision**: references `<cell_id>#<attempt>`. **Rationale**: MG-1221 identity is (cell_id, attempt); a switched cell
  has two records. `#` does not occur in lane cell ids (`row|brief|seed` style).
