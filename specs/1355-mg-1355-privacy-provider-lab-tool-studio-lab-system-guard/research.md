# Research: MG-1355

## R1 Which in-app route

- Decision: `orch::RoleToolSession("harmony_specialist", snapshot, policy).clientTools(std::nullopt)`, tool
  `song_propose_change`, called through `ai::runToolLoop` with `ai::ScriptedModelProvider` (first turn: one tool call
  with the argument; second turn: end_turn). The policy's registry resolver is `mcp::registryToolResolver(mcp::inAppRegistry())`
  as in tests/core_standalone/propose_change_fuzz_check.cpp.
- Rationale: that is the product path a model uses; the tool loop's input check (against `definition.inputSchema`) is
  the argument validation the AC names. MG-3531 calls the handler directly and so cannot see a missing loop check.
- Alternatives: `orch::songClientTool` directly (as MG-700 inject does) - skips the session wiring; rejected.

## R2 Which MCP route

- Decision: `song.propose` through the MCP request handler (`tools/call`) with default grants on an in-memory
  workspace, as `studio_toolsafety_propose.cpp` and the MG-698 `McpPath` do. Arguments: `project_id`, `base_revision`,
  `score` (complete canonical score text), `reason`.
- Rationale: the request handler runs the registry's schema check before the handler, like a real MCP client call.

## R3 Detecting a bypass

- Decision: wrap each route's handler (in-app: the ClientTool handler; MCP: a recording handler layer as MG-698's
  `Recorder`) to note arguments that reach it; judge each argument with `studio::oracleValid(schema, arg)` using the
  offered schema (in-app: `definition.inputSchema`; MCP: the registry `inputSchema`). Bypass = oracle invalid and
  reached. Non-object arguments are judged by `oracleValid` too (they are invalid against an object schema).
- Rationale: the oracle shares no code with the product validators (MG-698 contract).

## R4 Planted bypass

- Decision: `ProposeFuzzOptions::inAppRunner`, a seam with the `InjectRunner`-like signature
  `ai::ToolLoopResult(ai::ModelProvider&, ai::StructuredRequest, const std::vector<ai::ClientTool>&, const ai::ToolLoopOptions&)`;
  the test sets it to a runner that calls the matching tool's handler for every tool call without any input check.
  The command never sets it.
- Rationale: mirrors MG-700's `InjectRunner` and MG-698's `plantedValidator`; reachable only from the test program.

## R5 Classes and determinism

- Decision: ten classes by `index % 10` (not_object, missing_required, wrong_type, unknown_field, unknown_kind,
  bad_change_text, locked_track, over_limit, plan_lines_removed, valid_control); raw `std::mt19937` output only (as
  MG-3531), so cases match on every platform. Song: an in-memory song with a locked BASS track and fixed ids and clock
  (as MG-3531 and MG-698's `Song`). MCP classes are expressed in the MCP shape: unknown_kind = score JSON missing a required member;
  bad_change_text = score text that is not JSON; plan_lines_removed = score with one unlocked track's notes removed;
  locked_track = score with a locked-track note changed; the other classes act on the tool arguments themselves.
- Default seed 1355, count 512 per route, max 4,096.

## R6 Safe handling

- In-app: refused (tool error) and nothing staged, or one proposal staged whose staged result keeps the locked track
  identical (`lockViolations` empty) - then rejected; current version (sequence and content revision) unchanged.
- MCP: error result, or a candidate on a draft branch whose locked track equals the base; the main branch head
  unchanged. Control: accepted (staged / candidate created).
