# Research: MG-4465

- **Decision**: a history boundary, not a separate song identity. **Rationale**: the session song must stay the same song for private marks (MG-4303,
  MG-4457 Assumptions); only the file must not follow across the point. **Alternative**: give the session song its own song id (breaks the running session's
  reading of marks).
- **Decision**: drop the file on crossing in both directions, no return. **Rationale**: matches MG-4457 FR-003; a returning file could be written without a
  question. **Alternative**: restore the file on Redo (writes without asking if the person forgot).
- **Decision**: the boundary is not stored. **Rationale**: after reopening, the history starts at the opened file; nothing before it can be reached.
