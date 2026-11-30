# Contract: streaming and cancellation

## Core (mg::ai, stream.h)
```cpp
struct SseEvent { std::string event; std::string data; };
class SseDecoder { bool feed(std::string_view chunk, std::vector<SseEvent>& out); bool failed() const; const std::string& error() const; };
struct StreamLimits { std::size_t maxTotalBytes, maxBlocks, maxTextBytes, maxToolInputBytes; };
class MessageStreamAccumulator {
  enum class State { Waiting, InMessage, Complete, Failed };
  bool onEvent(const SseEvent&); State state() const; bool complete() const;
  const std::string& partialText() const;   // preview only
  StructuredResponse result() const;        // ok only when Complete
};
```

## Transport (mg::qt, llm.h)
`GuardedHttpRequest::onChunk(const QByteArray&) -> bool` (false = stop reading), `idleTimeoutMs`,
`shouldCancel()`; result flags `idleTimedOut`, `stoppedByReader`; failure `provider.stream_idle`.

## Claude adapter (claude.h)
`ClaudeConfig::stream`, `streamIdleTimeoutMs` (30000), `onPartialText(const std::string&)`,
`cancelRequested()`; `buildMessagesBody(req, model, bool stream = false)` adds `"stream": true`; header
`accept: text/event-stream`. Codes: `stream.incomplete`, `stream.protocol`, `stream.malformed`,
`stream.too_large`, `provider.stream_idle`, `provider.cancelled`, error-event types.

## Settings and studio
`ProviderSettings::streaming` (`providers/claude/stream`), panel checkbox `providerStreaming` (accessible
name), `ModelManager::setStreaming(bool)`, `setStreamIdleTimeoutMs(int)`. Studio Claude jobs: provider
`cancelRequested` = job cancel flag; cancelled plan requests do not fall back.
