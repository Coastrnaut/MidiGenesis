# Research: MG-199 Tool fuzz and quotas

Sources from the register (accessed 2026-11-30): S075 (MCP specification 2026-07-28, tools page: "servers MUST validate all tool
inputs, implement access controls, rate limit tool invocations, sanitize tool outputs"), S077 (JSON-RPC 2.0 error codes), S069
(Anthropic tool use: strict schema-conformant inputs are a client-side guarantee, so the server must still validate).

## R1 - Where quotas are enforced

- Decision: in `McpServer::toolsCall`, after the permission decision and before argument validation; refusals are tool results
  (`isError: true`) so the model can see them; nothing runs.
- Rationale: S075 asks servers to rate limit tool invocations; protocol errors would be read by hosts as server faults.
- Alternatives: transport-level throttling in `main.cpp` (rejected: would also block ping/lists and is untestable without a
  process); per-tool limits (rejected: no tool is expensive enough to justify per-tool tables; time budget covers cost).

## R2 - Algorithm

- Decision: token buckets (capacity = burst, refill = rate per minute, fractional tokens kept as microtokens in integers) for the
  server and for each session, plus a per-session call total. Retry hint = ceil(time until one token).
- Alternatives: fixed windows (burst at window edges), sliding logs (memory proportional to calls).

## R3 - Error codes

- Decision: `mcp.quota.arguments_too_large`, `mcp.quota.rate_limited` ("retry after N ms"), `mcp.quota.session_exhausted`;
  registry: `mcp.tool.invalid_arguments`, `mcp.tool.internal_error`, `mcp.tool.timeout`, `mcp.tool.bad_output`. All error texts
  of tools already use `mcp.<area>.<reason>: ` (tool_support `fail`); the fuzz test enforces the pattern for every result.

## R4 - Fuzzing method

- Decision: schema-directed generation (types, bounds, enums, required/extra properties, known id patterns filled with real ids
  from a fixture session) in four modes; fixed seed; 48 sets per tool; replay through the full server path; plus a hand-written
  adversarial line corpus for parser-level hostility (the parser-level noise fixture of MG-184 stays).
- Alternatives: coverage-guided fuzzing (libFuzzer) - rejected for the gate: not deterministic in count/time on MSVC CI and needs
  instrumentation builds; can be added later outside the gate.

## R5 - Concurrency

- Decision: documented bound "1": `main.cpp` reads a line, answers it, then reads the next; `McpServer` is single-threaded by
  contract. Proven by construction and by `mcp.stdio_interactive` (answers in order while stdin stays open).

## R6 - Timeout fixture (implementation note)

- Decision: two deterministic cases in `test_mcp_fuzz::timeoutFixture`: a real tool (`metrics.catalog`) under an already expired
  budget answers `mcp.tool.timeout`; a synthetic test-only tool that sleeps 60 ms under a 10 ms budget answers
  `mcp.tool.timeout` and is audited as an error.
- Rationale: an evolution search under a 1 ms budget (the clarified first idea) finishes or times out depending on machine speed,
  so it cannot pin one outcome; the fuzz run already exercises the evolution tools under a 2 s budget.
