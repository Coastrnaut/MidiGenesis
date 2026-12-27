# Contract: MG-3053 compile recall (namespace mg::ws)

```text
inline constexpr std::size_t kMaxRecallSourceBytes = 128, kMaxRecallInputBytes = 1048576;
struct CompileRecall { std::string input, source; };
struct RecallRecord { std::string input, inputHash, source, eventDigest; };
Status validateCompileRecall(const CompileRecall&);           // ws.service.recall
std::string canonicalEventDigest(const Composition& score);   // 64 hex

ChangeRequest::recall          std::optional<CompileRecall>   // kind mgl_compile only, else ws.service.recall
RevisionMetadata::recall       std::optional<RecallRecord>
DocumentBridge::commitCompiled(..., const std::optional<CompileRecall>& recall = std::nullopt)
CompileRequest::sourceId       std::optional<std::string>
```

Payload (only when recall is set): `"recall": {"event_digest": ..., "input": <draft blob content hash>, "source": ...}`;
the input text is a `draft` blob written in the same transaction.
