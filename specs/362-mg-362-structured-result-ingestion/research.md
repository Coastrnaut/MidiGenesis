# Research: MG-362 Structured result ingestion

All facts were read on 2026-11-30 by read-only page fetches. Details are in
`docs/round3/research/mg-362-structured-result-ingestion.md` and the source register.

## Decision 1: Layer order (isolation -> schema -> semantics)

- **Decision**: Reuse MG-489 `isolateResponse` first (bounds, encoding, injection, offered tools, tool input schema), then MG-173 parsing and schema validation, then musical semantics in code.
- **Rationale**: OWASP input validation (S630) separates syntactic from semantic validation and asks for size/depth limits before parsing, allowlists, and validation at every trust boundary; OWASP LLM05 (S440) treats model output like untrusted user input. The Claude structured-output subset drops numeric bounds (S068), so ranges must be checked in code.
- **Alternatives**: trusting provider strict mode (rejected: local models may not enforce schemas); validating only in consumers (rejected: forgotten paths).

## Decision 2: Tool calls and results are checked like final answers

- **Decision**: Every recorded tool call and tool result is re-checked by the same isolation function, with the request's offered tools as the allowlist.
- **Rationale**: The Claude tool documentation (S631) states that tool results answer tool_use ids, may be errors (`is_error`) and often carry untrusted content that can carry indirect prompt injection; S442 states the offered tools and their schemas are declared per request.
- **Alternatives**: rely on the MG-174 loop's own checks only (rejected: ingestion is the trust boundary into the song and must be independent).

## Decision 3: All-or-nothing quarantine

- **Decision**: Any issue quarantines the whole result or run; quarantined staged candidates are withheld (never deleted).
- **Rationale**: Partial acceptance would present a candidate the model did not propose; OWASP LLM01 (S439) recommends least privilege and human approval for risky actions; a tainted run cannot be trusted piecewise.
- **Alternatives**: accept valid operations and drop invalid ones (rejected: silent change of the proposal).

## Decision 4: Footprint and lock checks reuse the coordinator and state

- **Decision**: `orch::footprintBetween` (MG-206) on base vs candidate and `orch::lockViolations` (MG-202).
- **Rationale**: One definition of footprint and lock across coordinator, workspace service and ingestion (MG-365 extends the same footprint).
- **Alternatives**: a new footprint type (rejected: duplicated authority).

## Decision 5: Persistence of the outcome

- **Decision**: An optional append-only `task.result` event (codes, counts, hashes, ids). Candidate persistence is MG-363.
- **Rationale**: No migration needed (another agent owns migrations 0005+); events are already the audit trail for tasks (MG-359/361).
