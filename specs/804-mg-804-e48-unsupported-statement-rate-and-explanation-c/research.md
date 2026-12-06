# Research: E48 (MG-804)

- **Decision**: one check call per statement (D2). **Rationale**: the verdict maps to the statement id exactly.
  **Alternatives**: one call per song with all statements joined (the splitter would decide the boundaries and its
  errors would leak into the primary).
- **Decision**: frozen alias table for stored facts (D3). **Rationale**: stored fact lists are short text lines; the
  table is small, reviewable and frozen before data. **Alternatives**: a free-text parser in the analysis (opaque).
- **Decision**: no bootstrap (D8). **Rationale**: the entry registers counts and proportions only. **Alternatives**:
  item-clustered bootstrap as the prompt suggests (not registered).
