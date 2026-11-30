# Research: MG-174 Strict tool use

Official Anthropic documentation fetched on **2026-11-30** (living documents; re-verify at MG-181/MG-298).

| Page | URL (accessed 2026-11-30) | Facts verified |
|---|---|---|
| Handle tool calls | https://platform.claude.com/docs/en/agents-and-tools/tool-use/handle-tool-calls.md | Response has `stop_reason: "tool_use"` and `tool_use` blocks with `id`, `name`, `input`. Steps: run each tool; "keep the earlier messages and add the response's `content` unchanged as an `assistant` message"; "Add a `user` message with one `tool_result` block for each `tool_use` block in that content, even if the tool failed"; send with the same `tools`; repeat while `stop_reason` is `tool_use`. `tool_result`: `type`, `tool_use_id`, optional `content` (string or blocks), optional `is_error`. "Tool result blocks must immediately follow their corresponding tool use blocks"; in the user message "the `tool_result` blocks must come FIRST in the content array". Errors and invalid calls: send `tool_result` with `is_error: true`; "limit how many retries your loop allows". Tool results may carry untrusted content (indirect prompt injection). |
| Strict tool use | https://platform.claude.com/docs/en/agents-and-tools/tool-use/strict-tool-use.md | `strict: true` is a top-level property of the tool definition alongside `name`, `description`, `input_schema`; guarantees "Tool `input` strictly follows the `input_schema`" and "Tool `name` is always valid (from provided tools or server tools)"; schema subset per the structured-outputs limitations. |
| Structured outputs (limits) | https://platform.claude.com/docs/en/build-with-claude/structured-outputs.md | "Strict tools per request: 20"; "Optional parameters: 24" total across strict tool schemas and JSON output schemas; "Parameters with union types: 16". |
| Handling stop reasons | https://platform.claude.com/docs/en/build-with-claude/handling-stop-reasons.md | `tool_use`: run the tool and return the result; `pause_turn`: "Append the response's `content` unchanged as an `assistant` message, send the same `tools`, and add no user message after it"; `max_tokens` with an incomplete `tool_use` block: "the tool call is not usable"; `refusal`; `model_context_window_exceeded`: treat as truncated. |

## R1 Unknown tools

- Decision: stop the loop (`tool.unknown`), run nothing of that turn.
- Rationale: with `strict: true` the name is guaranteed valid (docs); an unknown name means spoofing or a
  protocol fault. Alternatives: `is_error` result and continue (rejected as default: lets an injected
  instruction probe for tools).

## R2 Invalid inputs

- Decision: validate against the tool schema even for strict tools; answer with `is_error` naming the path;
  at most 2 per loop. Rationale: documented `is_error` pattern; strictness is a provider guarantee the client
  does not rely on blindly (and local providers do not offer it).

## R3 Bounds

- Decision: 8 provider calls (1..32), 8 calls per turn, 16000 characters per result. Rationale: documented
  advice to limit retries; bounded spend before MG-176 budgets.

## R4 Correlation

- Decision: loop correlation id + provider `tool_use` id on every event; ids unique across the conversation.

## R5 Local providers

- Decision: OpenAI-compatible adapter maps the same turns to `tool_calls` / `tool` messages so the loop is
  provider-agnostic. (Format per the existing MG-062/167 adapter conventions; no external fact relied upon
  beyond those already recorded.)
