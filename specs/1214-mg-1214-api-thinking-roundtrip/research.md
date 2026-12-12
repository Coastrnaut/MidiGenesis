# Research: MG-1214

## R1 What the Messages API requires

- Decision: send every assistant turn of a tool conversation back with its thinking and redacted_thinking blocks
  unchanged (thinking text or empty display value, signature, data), in the order returned.
- Rationale: the claude-api skill (2026 facts) states that thinking blocks of the last assistant turn must be passed
  back during tool use and that the signature verifies them; Opus 5.5 preserves thinking across turns, and edited or
  missing blocks lose the reasoning or are refused.
- Alternatives: drop thinking (today's behaviour; the bug); send only the last turn's thinking (extra rule, no benefit).

## R2 Where to keep the blocks

- Decision: a `std::vector<Json> contentBlocks` on `StructuredResponse` and `ChatTurn`, empty unless thinking was present.
- Rationale: both structs are aggregates already copied by every decorator; an empty vector keeps all existing code paths
  and aggregate initialisers valid, and the builder can test "empty" to take the old path byte for byte.
- Alternatives: an opaque raw-JSON string (needs re-parsing, harder to compare); storing only thinking blocks with a
  position index (more rules, same result).

## R3 Consistency rule for sending back

- Decision: verbatim when the turn's text equals the concatenated text blocks and its tool calls equal the tool_use blocks
  (id, name, input dump); otherwise thinking and redacted_thinking first, then the old text and tool_use layout.
- Rationale: decorators (privacy restore, response isolation) may change text or tool calls; the fallback still keeps the
  thinking, and Opus answers start with thinking, so the order matches in practice.
- Alternatives: always verbatim (would undo a decorator's change); always rebuild (loses interleaved order).

## R4 Streaming

- Decision: thinking blocks open with `content_block_start` type thinking, gather `thinking_delta` text and the
  `signature_delta` signature; redacted_thinking carries `data` in its start event. Thinking text counts against the
  stream's text bound (`stream.too_large`) but never enters the user-visible text.
- Alternatives: a separate bound (no need; one bound keeps the limits simple).

## R5 Privacy

- Decision: no log, event note, failure message, audit record or record hash reads `contentBlocks`.
- Rationale: FR-008 and the MG-178 rule that reasoning text is never logged or stored.
