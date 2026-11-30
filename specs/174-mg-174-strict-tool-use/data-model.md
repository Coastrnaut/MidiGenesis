# Data model: MG-174 Strict tool use

## ChatTurn (extended)
`role`, `text`, `toolCalls` (assistant only), `toolResults` (user only). Rule: an assistant turn with calls
is followed immediately by a user turn with exactly one result per call id.

## ToolResult
`toolUseId` (correlates to the call), `content` (<= 16000 chars as sent by the loop), `isError`.

## ClientTool / ToolOutcome
definition (`name` [A-Za-z0-9_-]{1,64}, `description`, `inputSchema` object, `strict` default true) + handler
returning `{ok, content}`.

## ToolLoopOptions
`maxIterations` 8 (1..32), `maxToolCallsPerTurn` 8, `maxInvalidInputs` 2, `maxResultChars` 16000, `correlationId`.

## ToolLoopEvent
`iteration`, `correlationId`, `toolUseId`, `tool`, `executed`, `isError`, `note`.

## ToolLoopResult
`ok`, `text`, `stopReason`, `stopReasonRaw`, `iterations`, `toolCallsExecuted`, `correlationId`, `log`,
`transcript`, `usage` (summed; reported only if every response reported), `failure`.

## State machine
send -> failure | refusal | truncated | protocol -> FAIL
send -> end_turn/stop_sequence -> OK
send -> pause_turn -> append assistant -> send
send -> tool_use -> whole-turn checks (ids, unknown tool, count) -> per-call validate/run -> append assistant + results -> send
iterations > max -> FAIL (loop_limit)
