# Research decisions: Argument nodes

- **Decision**: Node per claim as soon as its 4 evidence tasks close (pipelined with WP1). **Rationale**: no idle
  wait. **Alternatives**: after all of WP1 (slower; same result).
- **Decision**: Warrant in Toulmin form (claim, because reasons; warrant; qualifier; rebuttal). **Rationale**: matches the
  owner's because/why definition and standard argument mapping. **Alternatives**: free prose (harder to audit).
- **Decision**: Experiments enter a node only with their numeric result and scope (one machine, no LLM).
  **Rationale**: honest-claims principle. **Alternatives**: qualitative mention (rejected: untraceable).
- **Decision**: Edge relations limited to supports / depends-on / qualifies. **Rationale**: matches the skeleton
  (P1→P2, P3 needs P4, P5 qualifies). **Alternatives**: free labels (inconsistent).
- **Decision**: Adversarial reviewer is a fresh agent given only the node, matrix and counterarguments, not the
  author's reasoning. **Rationale**: unanchored review.
- **Order**: start with the pillar roots (C01, C07, C13) since other nodes depend on them.
