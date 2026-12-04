#pragma once
// Read models (MG-326). Contract: specs/326-mg-326-read-models/contracts/read-model.md; decision:
// docs/lab/engineering/rounds/round3/adr/0001-workspace.md ("Ownership of musical state": readers of immutable published snapshots).
// A ReadModel is an immutable view of exactly one committed version of one branch, tagged with its revision token. It
// is handed out as shared_ptr<const ReadModel>: publishing a newer model replaces the publisher's pointer and never
// alters a model a reader already holds, which stays valid as long as the reader keeps it. Publication only moves
// forward (higher sequence per branch). A render ticket records the token a render started from; if a newer model was
// published meanwhile the render is stale and must be discarded. Subscribers are called after publication, outside the
// publisher's lock, on the publishing thread. Part of mg_core: no Qt, no network.
#include <cstddef>
#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/workspace/service.h"

namespace mg::ws {

struct TrackSummary {
    StableId id = 0;
    std::string name;
    std::string role;
    int channel = 0;
    std::size_t notes = 0;
    bool locked = false;
    bool muted = false;
};

struct ReadModel {
    WorkspaceId workspace;
    BranchRecord branch;
    RevisionId revision;
    std::uint64_t sequence = 0;
    RevisionToken token;
    RevisionEnvelope envelope;
    std::vector<TrackSummary> tracks;
    std::size_t totalNotes = 0;
    UtcTime publishedAt;
};
using ReadModelPtr = std::shared_ptr<const ReadModel>;

// Builds an immutable model from one verified snapshot.
ReadModelPtr buildReadModel(const Snapshot& snapshot, UtcTime publishedAt = utcNow());

struct RenderTicket {
    std::string branch;  // branch name
    RevisionToken token;
};

class ReadModelPublisher {
public:
    using Subscriber = std::function<void(const ReadModelPtr&)>;

    // Accepts the model if it is newer (by sequence) than the current one of its branch; false otherwise (or null).
    bool publish(ReadModelPtr model);
    // Current model of a branch (by name); null when never published.
    ReadModelPtr current(std::string_view branch) const;
    RenderTicket beginRender(const ReadModelPtr& model) const;
    // True iff the ticket's token is still the branch's current token; false means stale: discard the render.
    bool isCurrent(const RenderTicket& ticket) const;
    std::uint64_t subscribe(Subscriber subscriber);
    void unsubscribe(std::uint64_t id);
    std::uint64_t publications() const;

private:
    mutable std::mutex mutex_;
    std::map<std::string, ReadModelPtr, std::less<>> current_;
    std::map<std::uint64_t, Subscriber> subscribers_;
    std::uint64_t nextSubscriber_ = 1;
    std::uint64_t publications_ = 0;
};

}  // namespace mg::ws
