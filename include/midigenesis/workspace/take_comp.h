#pragma once
// MG-1611 take comping (contract: specs/1611-mg-1611-song-workspace-musician-create-part-1-of-2-part-4/contracts/
// take-comp.md). A comp session starts from the head of a target branch and the heads of 2..8 draft takes (other branches
// of the same song, so tracks share stable ids). The person picks bar ranges of tracks from takes, edits the comp,
// auditions it through the shared transport (candidate audition; the content key names the exact comp) and accepts it.
// Accept is refused unless the comp's current content was auditioned; it then stores exactly ONE manual_edit version by
// the person on the target branch, prepared against the head the session started from, with every edit kept. Nothing
// before accept writes to the song; a refused accept keeps the comp. Session state only. Part of mg_core: no Qt.
#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/core/transport.h"
#include "midigenesis/workspace/document_bridge.h"

namespace mg::ws {

inline constexpr std::size_t kMinCompTakes = 2;
inline constexpr std::size_t kMaxCompTakes = 8;
inline constexpr int kMaxCompPickBars = 1024;

struct CompPick {
    std::size_t take = 0;  // index into takes()
    StableId track = 0;
    int startBar = 0;      // 0-based
    int bars = 1;          // 1..1024
};

struct CompTake {
    std::string branch;  // name
    Snapshot head;
};

class TakeComp {
public:
    // Reads only. Errors: ws.comp.takes (fewer than 2 or more than 8), ws.comp.take (unknown, archived, repeated or equal
    // to the target), ws.switch.unknown / ws.switch.archived (target), ws.blob.*, ws.envelope.*, ws.store.*.
    static Result<TakeComp> start(WorkspaceService& service, std::string_view target, const std::vector<std::string>& takes);

    // Replaces the comp's unlocked notes of `track` starting in the range by the take's notes starting there (new note
    // ids; locked comp notes stay). Errors: ws.comp.take, ws.comp.track, ws.comp.range; the comp is unchanged then.
    Status pick(std::size_t take, StableId track, int startBar, int bars);
    // The person's edit: the comp becomes `edited`.
    void edit(Composition edited);

    const Composition& comp() const { return comp_; }
    const std::vector<CompPick>& picks() const { return picks_; }
    const std::vector<CompTake>& takes() const { return takes_; }
    const Snapshot& start() const { return start_; }
    // contentHash(score, canonical JSON of the comp): the material key used for the audition.
    std::string contentKey() const;
    // True when the comp's current content was auditioned.
    bool auditioned() const { return auditioned_ && *auditioned_ == contentKey(); }

    // Loads the comp as the candidate audition ("comp", contentKey()) and plays it; records the key on success.
    // Errors: transport.* (nothing recorded).
    Status audition(transport::TransportState& transport, double seconds);

    // Errors: ws.comp.not_auditioned, ws.comp.noop (equal to the start head), ws.bridge.branch (the bridge is on another
    // branch), ws.service.* (stale, locked, read_only, ...), ws.envelope.*. Nothing is stored on an error.
    Result<CommitResult> accept(DocumentBridge& bridge, std::string label);

private:
    TakeComp(Snapshot start, std::vector<CompTake> takes) : start_(std::move(start)), takes_(std::move(takes)), comp_(start_.envelope.score) {}
    Snapshot start_;
    std::vector<CompTake> takes_;
    Composition comp_;
    std::vector<CompPick> picks_;
    std::optional<std::string> auditioned_;
};

}  // namespace mg::ws
