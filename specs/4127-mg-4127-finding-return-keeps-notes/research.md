# Research: MG-4127

- **Decision**: keep the notes in the view history place recorded on opening. **Rationale**: going forward and back
  again, and nested openings, each find their own notes; no extra shell state. **Alternatives**: one shell member
  (loses nested returns); keep notes in every rested place (Alt+Left would then change selections the person moved on
  from).
- **Decision**: "nothing new chosen" = every note the roll holds is among the remembered ones. **Rationale**: simple,
  and the drop only ever removes notes. **Alternatives**: compare with an exact snapshot after opening (more state, same
  result in practice).
- **Decision**: announce a scope drop from `setEditScope`. **Rationale**: the one place every scope change passes.
  **Alternatives**: announce from the shell (misses other scope changes).
