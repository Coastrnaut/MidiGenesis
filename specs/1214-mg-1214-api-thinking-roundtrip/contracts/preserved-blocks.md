# Contract: preserved content blocks (MG-1214)

1. Parse (non-streamed and streamed): `contentBlocks` is non-empty iff the answer has a thinking or redacted_thinking
   block; its entries are the answer's thinking, redacted_thinking, text and tool_use blocks in order.
2. Build: for an assistant turn with empty `contentBlocks` the body is byte identical to the pre-MG-1214 builder.
3. Build: for a consistent turn the assistant `content` array equals `contentBlocks` (each block's values unchanged).
4. Build: for an inconsistent turn the content is the thinking and redacted_thinking entries in order, then the
   pre-MG-1214 text and tool_use blocks.
5. Loop: assistant turns appended by `runToolLoop` carry the answer's `contentBlocks`.
6. Privacy: no log line, event note, failure message, audit or record hash contains a thinking value or signature.
