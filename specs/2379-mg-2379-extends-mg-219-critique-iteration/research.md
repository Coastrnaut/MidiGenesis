# Research: MG-2379

- Decision: one pure decision function. Rationale: planted before/after pairs (AC-2, AC-3) need decisions without a
  seeded regeneration that happens to create the fault. Alternative: plant through the revision specialist (rejected:
  not controllable).
- Decision: policies opt-in. Rationale: MG-219 results, stored JSON and the studio/MCP outputs built on them must not
  change. Alternative: default-on policies (rejected: changes passed behaviour; would need a version bump).
- Decision: AC-4 split. Rationale: it is a set of CLI/MCP/evolve surfaces (ws compose --rounds, song.compose_draft,
  evolve.*) owned by other groups; not a change to the loop.
