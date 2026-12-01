# Contract: composer session service, panel and record

Core (mg_core):

```cpp
namespace mg::ws {
inline constexpr const char* kSessionRecordSchema = "mg.composer.session/1";
inline constexpr const char* kSessionDraftKey = "composer.session";
struct SessionTask { std::string role, status; };
struct SessionProposalRecord { std::string id, role, summary, status, baseToken; std::optional<RevisionId> candidateRevision;
                               std::string candidateHash, candidateBranch; };
struct SessionRecord { std::string origin, genre; int durationSeconds; std::uint64_t seed; int maxSteps, providerCalls;
                       std::string providerMode, status, baseToken; std::vector<SessionTask> tasks;
                       std::vector<SessionProposalRecord> proposals; std::string note; };
Json sessionRecordToJson(const SessionRecord&);
Result<SessionRecord> sessionRecordFromJson(const Json&);   // ws.session.{schema,field,limit}
Result<SessionRecord> parseSessionRecord(std::string_view);
SessionRecord markInterrupted(SessionRecord);
}
namespace mg::orch { SnapshotPtr CompositionState::pendingResult(const std::string& pendingId) const; }  // read only
```

Studio (Qt):

| Member | Behaviour |
|---|---|
| `ComposerSessionService(doc, parent)` | owns state, coordinator, run, provider chain, status |
| `startFromBrief/startFromPlan(StartParams)`, `cancel`, `approveRow`, `rejectRow`, `isRunning`, `waitForRun` | as the MG-221 panel actions |
| `proposalRows()` | live coordinator rows, or restored rows (approvable flag) |
| `persist()` | workspace mode: save staged candidates (agent `composer`) and the record; legacy: no-op |
| `restoreFromWorkspace()` | read the record, mark interrupted, list proposals; never contacts a provider |
| `updated()` signal | after run, decision, cancel, restore |
| `ComposerSessionPanel(doc, parent)` | panel with its own service (legacy construction) |
| `ComposerSessionPanel(service, parent)` | view over a service owned by the studio window |
| `StudioDocument::acceptStoredCandidate(revision, hash, baseToken, label, err)` | exact approval of a stored candidate |
