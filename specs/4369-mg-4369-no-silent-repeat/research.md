# Research: MG-4369

## R1. What Claude Code repeats and how it says so

- Decision: count `system/api_retry` lines (fields attempt, max_retries, retry_delay_ms, error, error_status).
- Rationale: research's desk note (safe-repeat-note.md, pages 9-11 of Claude Code's documentation) and the three real lines
  of 2026-12-20 (f200 cells 038, 060, 076; attempt 1 of 10, error "unknown", error_status null). Only these fields are read.
- Alternatives: counting assistant message ids (does not show a repeat before any answer); rejected.

## R2. How the number is limited

- Decision: CLAUDE_CODE_MAX_RETRIES=0 in every child environment, from one function; a reserved name, so neither the parent
  nor a caller's variables can set another value; not in the isolation list (research's ruling, four names stay).
- Rationale: the environment page names the variable; 0 follows the owner's rule. What 0 does is not described:
  `limit_confirmed` stays false until one start that rides along with an already approved real send shows it.
- Alternatives: a higher number (fewer lost songs in long runs) needs the owner; a command-line flag does not exist.

## R3. How a network fault is recognised

- Decision: by structure only (spec FR-009 A and B); words only as a supporting note.
- Rationale: no page and no recorded stream shows Claude Code's words for a break without a repeat. Claude Code marks its
  own API errors with `error` on its `<synthetic>` message and `terminal_reason` "api_error" on the result, and adds
  `api_error_status` when the server answered (weekly_limit_shape.jsonl is in the shape of a real limit of 2026-12-22). No
  status means no HTTP answer.
- Alternatives: matching words such as "Connection error"; rejected (lead's point 2).
- Narrowed while coding (2026-12-23): the error mark counts only with the class `unknown`. The recorded output-limit shape
  (tests/fixtures/claude_cli/factory_limit_error_thinking.jsonl) carries `"error":"max_output_tokens"` and
  `terminal_reason` "api_error" without a status, and must stay the output-limit ending (MG-3912 FR-019).

## R4. What "came back" means

- Decision: "text" when any model text (not thinking, not `<synthetic>`) came before the break; else "usage" when usage
  figures of the model came; else "nothing".
- Rationale: Music's wish; it tells whether a part of the answer exists. Whether the request was processed stays unknown.

## R5. Old records and readers

- Decision: new fields only; nothing removed or renamed. unknown_events counts fewer lines in new records; the record's
  description (contracts/records.md) says so.

## R6. Reaching round2/factory-2

- Decision: acd7 cherry-picks commit groups 1 and 2 (plan) onto round2/factory-2; this branch is not merged there, because it
  stands on integ/round3-small (1324 commits after their merge base c5a5429958).
