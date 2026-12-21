#pragma once
// MG-2609: replays the plans kept in a song's history and names the first version, part and event that differ. Contract:
// specs/2609-mg-2609-extends-mg-645-build-provenance-in-manifests-and-per-revisio/contracts/build-and-replay.md. Read
// only. Part of mg_core: no Qt, no network.
#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/build_provenance.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/mgl/replay.h"
#include "midigenesis/workspace/service.h"

namespace mg::ws {

inline constexpr std::size_t kMaxReplayedVersions = 10000;

struct ReplayedVersion {
    std::string revision;
    std::uint64_t sequence = 0;
    std::string operation, author, authorType;
    std::optional<std::string> model;  // the model recorded with this version
    std::size_t build = 0;             // index into HistoryReplay::builds
    std::string state;                 // reproduced | differs | failed | not_replayable
    std::string reason;                // not_replayable: initial | edited | no_plan; failed: the first message
    std::string musicSha256;           // SMF export version 3 of the kept music
    std::optional<std::string> replaySha256;
    std::optional<mgl::EventDifference> difference;  // differs only
};

struct HistoryReplay {
    std::string branch, head;
    std::vector<ReplayedVersion> versions;  // first to last, through first parents
    std::vector<Toolchain> builds;          // distinct, in order of first use
    std::optional<std::size_t> first;       // index of the first version that is differs or failed
    bool replayedAny = false;
};

// Errors: studio.replay.limit (more than `limit` versions), ws.service.metadata (a damaged record), ws.store.*, ws.service.*.
Result<HistoryReplay> replayHistory(WorkspaceService& service, std::string_view branch, std::size_t limit = kMaxReplayedVersions);
// The mg.studio.song_replay/1 object of the contract.
Json historyReplayJson(const HistoryReplay& h, const Toolchain& running);

// The model recorded with one version (the plan's writer, or the provider of an accepted proposal).
std::optional<std::string> recordedModel(const RevisionMetadata& m);
// The model that served the plan of `shown`: that of the earliest version of the unbroken first-parent run with this plan.
// Empty when none is recorded.
std::optional<std::string> servedModel(WorkspaceService& service, const Snapshot& shown);

}  // namespace mg::ws
