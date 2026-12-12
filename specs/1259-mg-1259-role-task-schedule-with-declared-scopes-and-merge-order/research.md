# Research: MG-1259

## Decision 1: layer
- Decision: wrap `runParallelBatch` rather than change it. Rationale: MG-373's contract and tests stay as they are;
  the schedule is a precondition layer. Alternative: add schedule fields to RoleJob (rejected: every caller changes).

## Decision 2: overlap unit
- Decision: track-set x bar-range rectangles; empty track list = all tracks. Rationale: matches IngestScope (bars and
  tracks) so the declared scope can be enforced by ingestion. Alternative: note-level (MG-655) — too fine before work.

## Decision 3: card form
- Decision: text lines `<pos>. <role>: <tracks>, bars <a>-<b>` plus JSON array. Rationale: CLI/MCP/GUI can show either.
