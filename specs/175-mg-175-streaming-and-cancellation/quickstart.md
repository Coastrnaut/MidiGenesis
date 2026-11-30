# Quickstart: MG-175 Streaming and cancellation

```powershell
cmake --build --preset windows-msvc-debug --target test_stream test_streaming_claude test_streaming_studio
ctest --preset windows-msvc-debug -R "test_stream|test_streaming|test_claude_messages|test_llm_client|test_provider_panel|test_studio"
```

Expected:
- every fragmentation and line-ending variant yields the same text, stop reason and usage;
- stall -> `provider.stream_idle` within the idle limit + margin, no text; cancel -> cancelled within 1.5 s;
  early close -> `stream.incomplete`; error event -> typed failure;
- studio: cancelled streaming job -> state cancelled, score byte-identical; stalled -> offline fallback
  labelled algorithmic with the stream failure in the note; complete -> model plan applied.

No real network or key; real streaming is MG-181.
