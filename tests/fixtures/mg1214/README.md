# MG-1214 fixtures (synthetic)

What this is: synthetic request and stream fixtures for the test that sends thinking blocks back unchanged.
How to run it: nothing to run here; the test `test_api_thinking_roundtrip` reads them (run with `ctest --preset
windows-msvc-release`).

Hand-written in the shapes documented by the Claude Messages API (thinking with signature, redacted_thinking, text,
tool_use; the streaming events content_block_start, thinking_delta, signature_delta). They are synthetic: no real
request was sent and no real model wrote them. The thinking text holds the planted marker `PLANTED-THINKING-7f3a` so the
privacy test can search for it.

- message_thinking_tool_use.json: thinking + text + tool_use, stop_reason tool_use
- message_redacted.json: redacted_thinking + tool_use, stop_reason tool_use
- message_end.json: thinking + text, stop_reason end_turn
- stream_thinking_tool_use.sse.txt: the same answer as message_thinking_tool_use.json, as SSE events
- body_no_thinking.json: the request body the pre-MG-1214 builder produced for the no-thinking conversation in the test
