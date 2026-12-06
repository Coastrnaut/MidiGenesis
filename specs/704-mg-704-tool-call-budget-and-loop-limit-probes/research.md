# Research: Tool-call budget and loop-limit probes (MG-704)

## R1 Which loop to probe
- Decision: the product `ai::runToolLoop` (MG-174) with its options `maxIterations`, `maxToolCallsPerTurn`, `maxInvalidInputs`.
- Rationale: these are the limits every in-app role session uses; probing a copy would prove nothing.

## R2 Quota enforcement point
- Decision: an `ai::ToolLoopJournal` whose `beforeTool` admits each call with `mcp::QuotaTracker` (MG-199) at a fixed time; a refusal stops the loop with the refusal code.
- Rationale: the journal hook runs before any handler, as the MCP server's admission does; a fixed time point makes bucket exhaustion deterministic.
- Alternatives: run the MCP server (rejected: process and protocol overhead, same tracker).

## R3 Role share and run reservation
- Decision: `orch::SharedBudget` / `SharedBudgetProvider` (MG-373): `maxCalls` models a role share, `maxTokens` the run reservation; usage reported equal to the reservation so settled spend accumulates.
- Rationale: it is the product mechanism for parallel roles and exposes usage, open reservations and the peak.

## R4 Planted off-by-one
- Decision: the probe takes an optional loop runner; the test passes one that calls `runToolLoop` with `maxIterations + 1`.
- Rationale: it plants the defect at the exact boundary the probe checks, without a product flag (Clarifications Q2).
