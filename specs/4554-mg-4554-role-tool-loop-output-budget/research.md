# Research: MG-4554

- **Decision**: reuse MG-1954's loop rules. **Rationale**: built and tested in the loop; the gap is only that the role path does not set them.
  **Alternative**: a new check in LoopBudgetGuard (would duplicate the loop's withholding).
- **Decision**: minimum = the turn allowance. **Rationale**: a tool round shorter than a normal turn is likely cut off; no new setting to explain.
  **Alternative**: a fixed number (e.g., 256): arbitrary across models.
- **Decision**: keep `budget.tokens`. **Rationale**: the person's words and records stay the same (FR-003).
