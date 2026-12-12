# Research: MG-3441

- **Decision**: classify with `merge-base --is-ancestor BRANCH BASE` (exit 0 = contained). **Rationale**: exact
  "no commit outside BASE" test, one call. **Alternatives**: comparing tips (misses a branch behind BASE).
- **Decision**: count with `rev-list --count BASE..BRANCH` only on refusal. **Rationale**: AC-1 asks for the count.
- **Decision**: classify before creating the slot worktree. **Rationale**: FR-002, nothing changes on refusal.
- **Decision**: RESET_BRANCH=ON keeps the old `checkout -B` reset. **Rationale**: lead brief; keeps a deliberate
  reset possible. **Alternatives**: check out as it is with the flag (rejected: then no way to reset remains).
