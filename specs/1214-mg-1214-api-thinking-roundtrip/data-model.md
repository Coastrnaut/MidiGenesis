# Data model: MG-1214

## StructuredResponse.contentBlocks (new)

- Type: ordered list of JSON objects.
- Filled only by the Claude adapter, only when the answer contains at least one block of type `thinking` or
  `redacted_thinking`; otherwise empty.
- Allowed entries: `thinking` {type, thinking, signature, other fields as returned}; `redacted_thinking` {type, data};
  `text` {type, text, ...}; `tool_use` {type, id, name, input}. Other block types are not kept.
- Cleared on refusal and on any parse failure (with text and tool calls).

## ChatTurn.contentBlocks (new)

- Same type; set by the tool loop on assistant turns from the answer it came from (tool_use, pause_turn, end_turn and the
  MG-1101 final turn). Always empty on user turns.
- Consistent with the turn when concat(text blocks) == text and the tool_use blocks equal toolCalls in order (id, name,
  input dump).

## Lifecycle

answer parsed → (loop) assistant turn appended → next request built (verbatim or thinking-first) → loop ends; nothing is
written to disk.
