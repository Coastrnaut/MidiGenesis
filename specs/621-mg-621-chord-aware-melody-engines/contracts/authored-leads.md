# Contract: authored-lead snap (MG-621 amendment 2026-12-03, second)

`std::vector<AuthoredLeadAddition> mgl::snapAuthoredLeads(Document& doc)` (header `midigenesis/mgl/authored_leads.h`,
Qt-free):
- Adds `chord_snap = 1` per the data-model rules; returns one entry per addition; a second call returns none.
- Never changes a track that is not a lead, an engine without the parameter, or a present `chord_snap` value.
- The document still validates if it validated before.

`bool mgl::engineTakesChordSnap(std::string_view engine)`: true when the registered engine declares `chord_snap`.

Callers: `composer::generationPlanText`, `orch::planComposition`. One-step plans: `ai::requestFromPlan` sets
`ComposeRequest::roleParams[TrackRole::Lead]["chord_snap"] = 1`; `gen::composeSong` applies a role parameter only when
the role's engine declares it. Hand-written MGL, MCP tools and the CLI `compile` path do not call it.
