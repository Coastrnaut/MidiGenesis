# Research: MG-592 AI song creation flow

No new external sources (no source IDs added); decisions rest on existing project contracts and Round 4 owner decisions.

## R1 Where the guide lives
- Decision: first AI composer tab "Compose with AI" (catalogued).
- Rationale: docks are checked against the panel catalogue and View menu (MG-584 owns that); tabs in the composer are already catalogued with accessibility checks (MG-465).
- Alternatives: a new dock (rejected: catalogue/menu coupling); wrapping the composer tabs in a container (rejected: breaks the dock-content contract tests and redirects); a modal wizard (rejected: hides the existing panels the person reviews in).

## R2 Generation through the roles
- Decision: the MG-221/MG-330 composer session from the approved plan's MGL.
- Rationale: it runs the role coordinator over an MGL plan, stages every change, persists it before listing (MG-330) and already has approve/reject with lock and base checks.
- Alternatives: MG-375 full-song study workflow (rejected: fixed reference study, ignores the plan); new generator (rejected: duplicates).

## R3 Edited plan to MGL
- Decision: rewrite the proposed MGL's title, key, tempo, metre and sections, keep everything else, validate with checkPlan.
- Rationale: keeps the model's harmony/tracks; refuses edits the roles cannot run.

## R4 Provider seam
- Decision: `AiSongFlow::ProviderSource`, default = composer session `grantProvider()` (same factory chain and consent as MG-221).
- Rationale: MG-587..MG-590 replace or wrap the source without touching the flow.

## R5 Threading
- Decision: stores on the GUI thread; provider send on a QtConcurrent worker (as the composer session runs its coordinator).
