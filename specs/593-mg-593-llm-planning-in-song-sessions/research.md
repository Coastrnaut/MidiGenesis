# Research: MG-593 LLM planning in song sessions

No new external sources were needed (no source IDs added); decisions rest on existing project contracts.

## R1 Plan format the model returns
- **Decision**: MGL text (the project's plan language) checked with `mgl::checkPlan`, mapped onto the MG-452 `PlanDraft`.
- **Rationale**: the scope says "the MGL plan"; MG-163 already publishes a pinned model reference with proven examples; `checkPlan` is the same check as `midigenesis mgl validate`.
- **Alternatives**: a JSON schema for `PlanDraft` via MG-173 `requestStructured` (rejected: not MGL, duplicates the plan editor's own model); the MG-061 `SongPlan` JSON (rejected: different section model).

## R2 Write-ahead record for plan requests
- **Decision**: additive `plan.llm.request` / `plan.llm.result` / `plan.llm.adopted` events (subject = song workspace id), like MG-452's `plan.revision` events.
- **Rationale**: the MG-340 request journal requires a task and a running session; no task exists before a plan. Same rules: record before send, result before display, request without result = uncertain, never resent automatically.
- **Alternatives**: a fake planning task in a session (rejected: invents work and pollutes the DAG); a schema migration (rejected: unnecessary).

## R3 Repair budget
- **Decision**: one repair turn (2 sends max), as the MG-181 smoke and the MG-221 composer session; failures (refusal, truncation, consent, budget, rate limit, outage) never repaired.
- **Rationale**: lead instruction and MG-173 rule.

## R4 Offline engine
- **Decision**: MG-203 lead composer (`planComposition`) on `composer`-mapped brief fields, formatted to MGL, then the same check path; only with a shown `FallbackAnnouncement`.
- **Rationale**: the existing deterministic offline planner; same validation keeps both paths equal.

## R5 Starting tasks
- **Decision**: approval = `PlanEditor::save` + `start` (MG-359 session, graph = preview) + guided plan approval (MG-367) + root tasks queued -> ready by the system (MG-357 "prerequisites_met" allows the system).
- **Rationale**: reuses every existing authority; nothing dispatches.

## R6 Threading
- **Decision**: `begin`/`receive` run on the caller's (GUI) thread with the store; only `provider.send` runs off-thread in MG-592; `run()` is a synchronous convenience for tests and tools.
- **Rationale**: the store has one transaction at a time and the studio writes on the GUI thread.
