# Contract: MG-1311

```cpp
// include/midigenesis/orchestration/continuation_marks.h (mg_core)
enum class PartOrigin { Kept, New, Unknown };
struct ContinuationMark { ws::CandidateId candidate; PartOrigin origin; std::string label; };
// Empty when the task was never continued offline. Errors: orch.session.not_found, ws.store.*.
Result<std::vector<ContinuationMark>> continuationMarks(ws::WorkspaceService& service, const ws::TaskId& task,
                                                        const ai::ProviderProfileRegistry* profiles = nullptr);

// include/midigenesis/composer/prompt_history.h
struct DraftHolder { ws::CheckpointId checkpoint; ws::UtcTime at; ws::CheckpointReason reason; };
struct EraseResult { std::string notice; std::vector<DraftHolder> drafts; };
Result<EraseResult> erasePromptListing(ws::WorkspaceService&, std::int64_t seq, const ws::Actor&);  // erasePrompt keeps its signature
Result<std::optional<std::vector<DraftHolder>>> erasedDraftHolders(ws::WorkspaceService&, std::int64_t seq); // nullopt: erased before MG-1311

// include/midigenesis/workspace/store.h, StoreReader
virtual Result<std::vector<CheckpointRecord>> checkpoints();  // all, oldest first
```

The notice keeps its MG-450 text. When the list is empty, it appends "No saved draft of this song holds the words."
