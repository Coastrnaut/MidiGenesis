# Data Model: MG-317 Workspace ADR

The feature produces a document, so the "entities" are the ADR's structured parts that the checker validates.

| Entity | Fields | Validation (checker) |
|---|---|---|
| ADR header | title line `# ADR R3-0001: ...`, `Status:` line, `Date:` line | Status in {Proposed, Accepted}; date YYYY-MM-DD |
| Decision | a line starting `**Decision**:` | present exactly once; names Qt Sql and `mg_workspace_qt` |
| Alternative | table row in section `## Alternatives` | >= 3 data rows, >= 8 criteria columns plus name |
| Source citation | `S3dd` tokens | every token in S360..S379 and present in docs/research/sources.json |
| Availability finding | table row in `## Local availability` | >= 4 rows; one row says absent/not downloaded |
| Ownership row | table row in `## Ownership of musical state` | rows for StudioDocument, composer session, coordinator state, workbench, MGL editor, CLI, MCP workspace sessions, library index |
| Rule statements | required phrases | "no competing mutable score copies", "compare-and-commit", "detached", "never authorization", "VACUUM INTO", "3.37.0", "synchronous=FULL", "foreign_keys=ON" |
| Divergence note | section `## Sequencing divergence` | mentions MG-302 and MG-316 |

State transitions: ADR Status Proposed -> Accepted only by the lead/owner; this feature writes `Proposed`.
