# Contract: audit and replay

```cpp
// include/midigenesis/ai/audit.h (core)
namespace mg::ai {
inline constexpr const char* kNondeterminismNote = "...";  // see audit.h
inline constexpr int kAuditFormatVersion = 1;
inline constexpr std::size_t kMaxAuditRecords = 1000;
std::string requestSchemaHash(const StructuredRequest& r);
std::string requestHash(const StructuredRequest& r);
std::string responseHash(const StructuredResponse& r);
struct AuditTranscript { std::string request; std::string responseText; std::vector<ToolCall> toolCalls; std::string stopReason; bool redactionAltered = false; };
struct AuditRecord { int seq; std::string provider, providerKind, model; bool mock; std::string schemaHash, requestHash, responseHash;
                     std::vector<std::string> tools; std::string stopReason, failureCode, requestId; TokenUsage usage; std::optional<AuditTranscript> transcript; };
struct SessionAudit { int version = 1; std::string sessionId, appVersion, createdUtc, nondeterminism; bool transcriptIncluded = false;
                      std::vector<AuditRecord> records; int overflow = 0; std::string acceptedScoreHash; };
Json auditToJson(const SessionAudit& a);
Result<SessionAudit> auditFromJson(const Json& j);   // audit.format | audit.version
class RecordingProvider : public ModelProvider { public:
  RecordingProvider(ModelProvider& inner, SessionAudit& audit, bool recordTranscript, PrivacyPolicy policy); /* forwards; records */ };
void markAccepted(SessionAudit& a, const std::string& scoreHash);
class ReplayProvider : public ModelProvider { public:
  explicit ReplayProvider(const SessionAudit& a);   // isMock() == true; name "replay:<provider>"
  int served() const; bool redactionAltered() const; };
}
// include/midigenesis/qt/auditstore.h
namespace mg::qt {
QString defaultAuditDirectory();
Result<QByteArray> encodeAuditFile(const mg::ai::SessionAudit& a, bool encrypt);  // audit.encrypt_failed
Result<mg::ai::SessionAudit> decodeAuditFile(const QByteArray& bytes);           // audit.format | audit.integrity | audit.decrypt_failed | audit.version
class AuditStore { public: AuditStore(QString dir, int retentionDays);
  Result<bool> save(const mg::ai::SessionAudit& a, bool encrypt); Result<mg::ai::SessionAudit> load(const QString& id) const;
  int purgeExpired(const QDateTime& now); bool deleteSession(const QString& id); int deleteAll(); QStringList sessions() const; };
}
```

Replay failure codes (kind `invalid_request` unless noted): `replay.no_transcript`, `replay.truncated_audit`,
`replay.diverged` (message names the record), `replay.exhausted`; a recorded failure is replayed as that failure.
