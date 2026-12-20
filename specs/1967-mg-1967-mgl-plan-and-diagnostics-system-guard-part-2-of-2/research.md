# Research: MG-1967

- **Decision**: Planned state from `compileArrangement` cells plus the MG-3756 entry rule. **Rationale**: the same data
  the compiler reads, so the plan's meaning is not re-implemented from text. **Alternative**: reading the AST only
  (would miss SECTIONS and energy defaults).
- **Decision**: The density check compares with a compile without density, same seed. **Rationale**: thinning keeps a
  subset of the engine's notes (MG-164), so the unthinned compile is the exact reference; the count must not grow and
  must drop when two or more notes exist (floor(n d) < n for d < 1). **Alternative**: an absolute expected ratio (fragile
  with tension and energy shaping).
- **Decision**: Only note starts in a section count; held notes from the previous section are `carried`. **Rationale**:
  a note belongs to the section it starts in.
- **Finding**: today the compiler skips muted cells (`if (cell.muted) continue;`) and SECTIONS never creates the cell; the
  guard keeps that true against later changes (themes, pickups, patches, fills).
