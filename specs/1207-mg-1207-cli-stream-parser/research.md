# Research: MG-1207 CLI stream-json parser

## R1 Event and field names
- Decision: system/init (session_id, model, tools, mcp_servers [{name,status}], plugins, apiKeySource,
  claude_code_version); assistant/user (message.{id, model, content[], stop_reason, usage}); result (subtype,
  is_error, result, num_turns, session_id, total_cost_usd, usage, modelUsage{model:{inputTokens, outputTokens,
  cacheReadInputTokens, cacheCreationInputTokens, costUSD}}, permission_denials[], stop_reason).
- Rationale: gap analysis sections 2.2-2.4 and amendment v2 section 4 (both from Claude Code headless documentation);
  installed 2.1.332 help lists stream-json and --include-hook-events.
- Alternatives: parse only result (loses tool calls and the init void rule). Rejected.

## R2 mcp_servers shape
- Decision: accept an array of strings or of objects with `name`; compare names.
- Rationale: documentation shows objects with name/status; tolerate both.

## R3 Hook event detection
- Decision: `type` starting with "hook", or type "system" with subtype starting with "hook".
- Rationale: --include-hook-events emits hook lifecycle events as system subtypes (hook_started / hook_response);
  either form voids the cell.

## R4 Usage preference
- Decision: modelUsage[pinned] > result.usage > sum of assistant usage; aux models listed.
- Rationale: modelUsage separates housekeeping models; result.usage may sum all models.

## R5 Usage-limit text
- Decision: case-insensitive "usage limit", "hit your limit", "limit reached" on error result text.
- Rationale: subscription limit messages; anything else is cli.error_result (never a switch).
