# Research decisions: Evidence round 2

- **Decision**: Order work P1 first (51 reasons: <3 links or 0 direct), C04-R4 (blocked) first among P1.
  **Rationale**: largest reviewer risk. **Alternatives**: claim order (rejected: spends effort on strong reasons).
- **Decision**: "Direct" = tests the mechanism on symbolic music or LLM music generation. **Rationale**: matches the
  round-1 reviewer usage. **Alternatives**: any music study (too loose), only LLM-music (too narrow).
- **Decision**: No-direct closure after >= 6 logged queries across >= 2 sources incl. one chaining step.
  **Rationale**: auditable "searched and found none". **Alternatives**: fixed time budget (not auditable).
- **Decision**: `argument_note` lives on the reason in `lit/C##.json`; `integrate.py` renders it after the reason
  text. **Rationale**: single source, regenerated outline. **Alternatives**: hand-written outline (violates FR-009).
- **Decision**: Re-review only new or flagged links, by a reviewer who did not find them. **Rationale**: cost; round-1
  verdicts stand. **Alternatives**: full re-review of 201 links (deferred to final audit).
- **Decision**: Workers split by claim groups as in round 1 (5 groups of 4 claims). **Rationale**: disjoint files.

- Design-file refresh (2026-12-03): spec.md Clarification added (owner-delegated lead decision): the 4-sentence argument_note limit applies to the note as first written in each evidence round; later review rounds and red-team merges may lengthen notes and their review files record it.
