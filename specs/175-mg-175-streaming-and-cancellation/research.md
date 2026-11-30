# Research: MG-175 Streaming and cancellation

Official Anthropic documentation fetched on **2026-11-30** (living document; re-verify at MG-181/MG-298).

| Page | URL (accessed 2026-11-30) | Facts verified |
|---|---|---|
| Streaming messages | https://platform.claude.com/docs/en/build-with-claude/streaming.md | Set `"stream": true` to stream "using server-sent events (SSE)". "Each server-sent event includes a named event type and associated JSON data"; "Each event uses an SSE event name (for example, `event: message_stop`), and includes the matching event `type` in its data." Flow: `message_start` (Message with empty `content`); per block `content_block_start`, `content_block_delta`*, `content_block_stop` with an `index` matching the final `content` array; one or more `message_delta`; final `message_stop`. "The token counts shown in the `usage` field of the `message_delta` event are *cumulative*." "Event streams might also include any number of `ping` events." Error events, e.g. `event: error` with `{"type": "error", "error": {"type": "overloaded_error", "message": "Overloaded"}}` ("would normally correspond to an HTTP 529"). "new event types may be added, and your code should handle unknown event types gracefully." Delta types: `text_delta` (`text`), `input_json_delta` (`partial_json`; "accumulate the string deltas and parse the JSON once you receive a `content_block_stop` event"), `thinking_delta`, `signature_delta` (sent just before `content_block_stop`). Some blocks arrive whole without deltas (`redacted_thinking`, server tool results). Error recovery: capture partial response and continue (for Claude 4.6+ via a user message); "Tool use and thinking blocks cannot be partially recovered." |
| Handling stop reasons | https://platform.claude.com/docs/en/build-with-claude/handling-stop-reasons.md | Stop reasons are read once a stream completes; `refusal` and truncation handling as in MG-168/173. |

The SSE line format (LF, CRLF or CR line endings; `:` comments; `data` lines joined with LF; a blank line
dispatches) follows the HTML server-sent events format referenced by the streaming page.

## R1 Where parsing lives

- Decision: core (`mg_core`) decoder/accumulator; the Qt transport only delivers bytes. Rationale: testable
  without Qt or sockets; fragment handling proven exhaustively.

## R2 Partial output

- Decision: never a result; preview callback only; failure clears preview text. Alternatives: continuation
  requests (documented) - rejected for now (needs MG-176 budgets/MG-177 retries and spends tokens).

## R3 Timeouts and cancellation

- Decision: idle timeout 30 s default plus the overall request timeout; cancellation via the provider
  flag or an external check polled every 25 ms in the guarded transport. Stop reading after `message_stop`.

## R4 Studio

- Decision: job cancel flag -> provider; no offline fallback after cancellation; other stream failures
  fall back offline (complete, labelled). The existing job manager already applies a composition only for
  jobs that finish "done".
