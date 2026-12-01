# Contract: offline fallback (MG-462)

Header: `include/midigenesis/orchestration/offline_fallback.h` (mg_core, namespace `mg::orch`). No Qt, no network.

```cpp
enum class FallbackSource { TaskFailed, TaskInterrupted, TaskUncertain, ProviderPaused };
std::string_view fallbackSourceName(FallbackSource s);  // task_failed | task_interrupted | task_uncertain | provider_paused

inline constexpr const char* kOfflineFallbackLabel = "Continue offline with native algorithms";

struct OfflineFallbackOffer {
    std::string key;
    std::optional<ws::TaskId> task;
    std::optional<ws::SessionId> session;
    std::string role, providerProfile;
    std::vector<FallbackSource> sources;
    std::vector<ws::ProviderAttemptId> pauses;
    std::string target() const;  // always kOfflineProfile
    std::string label, failure, consequence;
    bool blocked = false;
    std::string blockedReason;
};

// Read-only. Errors: ws.store.*, ws.toolloop.integrity.
Result<std::vector<OfflineFallbackOffer>> offlineFallbackOffers(ws::WorkspaceStore& store);

struct OfflineChoiceOutcome {
    std::optional<AssignmentRecord> assignment;
    std::vector<ws::ProviderAttemptId> resolvedPauses, skippedPauses;
};

class OfflineFallback {
public:
    using Clock = std::function<ws::UtcTime()>;
    explicit OfflineFallback(ws::WorkspaceStore& store, ws::IdGenerator& ids = ws::processIdGenerator(), Clock clock = {});
    // Errors: orch.fallback.not_permitted (agent or system), orch.fallback.missing (no current offer with this key),
    // orch.fallback.blocked (unknown outcome or uncertain task), MG-494/MG-360 errors (orch.resume.*, orch.assign.*,
    // orch.session.*), MG-493 errors (ws.pause.*), ws.store.* (including read_only).
    Result<OfflineChoiceOutcome> chooseOffline(std::string_view key, const ws::Actor& actor);
};
```

Rules:

1. Listing writes nothing and calls no provider.
2. A task is offered when its session is not completed or cancelled (active, paused or interrupted), its status is queued, ready, failed, interrupted or uncertain,
   its profile is not `offline`, and it is failed, interrupted, uncertain, or matched by a pending pause (same role and
   profile as the pause's ledger attempt).
3. The choice re-derives offers; the caller supplies only a key, never a target.
4. Task offers: reassignment first (one transaction), then each pause (one transaction each); an already resolved pause
   is skipped. A failed pause resolution after a successful reassignment returns the pause error; the pause then shows as
   a pause-only offer.
5. Candidates, proposals, decisions, revisions, heads and budgets are never touched.
