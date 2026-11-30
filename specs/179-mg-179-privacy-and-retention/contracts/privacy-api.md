# Contract: privacy, preview and transcripts

```cpp
// include/midigenesis/ai/privacy.h (core)
namespace mg::ai {
struct PrivacyPolicy { bool shareTitle = false, shareTrackNames = false; std::size_t maxContextChars = 8000, maxTurnChars = 20000;
                       std::vector<std::string> secrets, personalTerms; };
struct RedactionReport { int paths = 0, emails = 0, secrets = 0, personal = 0; std::size_t charsBefore = 0, charsAfter = 0; bool truncated = false;
                         int total() const; RedactionReport& operator+=(const RedactionReport&); };
std::string redactText(std::string_view text, const PrivacyPolicy& p, RedactionReport* report = nullptr);
std::string minimalScoreContext(const Composition& c, const PrivacyPolicy& p, RedactionReport* report = nullptr);
StructuredRequest sanitizeRequest(StructuredRequest req, const PrivacyPolicy& p, RedactionReport* report = nullptr);
class PrivacyFilteredProvider : public ModelProvider { /* sanitises every request; lastReport() */ };
struct RetentionDisclosure { std::string provider; bool leavesComputer; std::string summary; std::vector<std::string> facts; std::string sourceUrl, checkedOn; };
RetentionDisclosure retentionDisclosure(ProviderKind kind, bool remote);
}
// include/midigenesis/qt/payload.h
namespace mg::qt {
mg::ai::PrivacyPolicy defaultPrivacyPolicy();   // + Windows user name and computer name as personal terms
struct PayloadPreview { QString destination; bool leavesComputer; QString provider, model; PolicyDecision decision;
                        std::vector<std::pair<QByteArray, QByteArray>> headers; QByteArray body; mg::ai::RedactionReport report;
                        mg::ai::RetentionDisclosure retention; };
PayloadPreview previewClaudePayload(const ClaudeConfig& c, const mg::ai::StructuredRequest& r, const mg::ai::PrivacyPolicy& p);
PayloadPreview previewCompatiblePayload(const LlmEndpointConfig& c, const mg::ai::StructuredRequest& r, const mg::ai::PrivacyPolicy& p);
}
// include/midigenesis/qt/transcripts.h
namespace mg::qt {
QString defaultTranscriptDirectory();
struct TranscriptEntry { QString sessionId; QDateTime at; QString provider, model, request, response; };
class TranscriptStore { public: TranscriptStore(QString dir, int retentionDays, mg::ai::PrivacyPolicy p);
  Result<bool> append(const TranscriptEntry& e);   // ok(false) = retention off, nothing written; transcript.bad_session | transcript.io
  int purgeExpired(const QDateTime& now); bool deleteSession(const QString& id); int deleteAll();
  QStringList sessions() const; std::vector<TranscriptEntry> load(const QString& id) const; };
}
```
