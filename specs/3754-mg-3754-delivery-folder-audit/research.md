# Research: MG-3754

- Decision: tab-separated manifest. Rationale: readable and editable by a person, no quoting rules, file names may hold
  spaces. Alternatives: SHA256SUMS lines (no room for tracks/programs), JSON (harder to write by hand).
- Decision: track names as the track identity. Rationale: chart exports name every lane track ("08 Electric bass ..."),
  so names say what a musician sees; counts alone would miss a renamed lane.
- Decision: first program per named track. Rationale: MG-3747 writes one program at tick 0 per track; later program
  changes are not part of the declaration.
- Decision: exit 5 for findings, like the other check commands (chart lint, --strict-warnings).
