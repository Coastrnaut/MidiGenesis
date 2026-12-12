#pragma once
// MG-1147 (Round 8, GEN adapter c, G5): GEN tool dispatch with no output cache, the per-run snapshot store and the
// replay of logged calls. A call is identified by (tool, canonical arguments, seed, snapshot sha256, handler digest);
// replay loads the snapshot by its hash, checks the handler digest of the current build, reruns the handler and compares
// the output sha256 (codes gen.replay_mismatch, gen.replay_digest_mismatch, gen.replay_snapshot_missing, with the
// receipt's order number). Pure C++20, no Qt.
#include <cstdint>
#include <filesystem>
#include <functional>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/ai/toolloop.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/orchestration/gen_receipts.h"

namespace mg::orch {

// <run>/gen-snapshots/<sha256>.json: the exact bytes of each validated snapshot, written once per hash.
class GenSnapshotStore {
public:
    explicit GenSnapshotStore(std::filesystem::path runDir);
    Result<std::string> put(const std::string& bytes);  // returns the sha256 (the file name)
    // gen.replay_snapshot_missing when absent or when the bytes' sha256 differs from the name.
    Result<std::string> get(const std::string& sha256) const;

private:
    std::filesystem::path dir_;
};

// A replayable GEN tool: a pure function of the snapshot bytes, the arguments and the seed.
struct GenReplayTool {
    ai::ToolDefinition definition;
    std::string handlerDigest;  // MG-1145 rule: ai::handlerDigest(source, entry, behaviour version)
    std::function<ai::ToolOutcome(const std::string& snapshot, const Json& args, std::uint64_t seed)> run;
};

// Test-only dispatch seam (unset = no effect): returns an outcome in place of the handler, e.g. a planted cache hit.
struct GenDispatchHooks {
    std::function<std::optional<ai::ToolOutcome>(const GenReceipt& pending)> beforeHandler;
};

// Where a call is made: filled by the caller before each provider call.
struct GenCallSite {
    std::string cell, window;
    int attempt = 0, requestIndex = 0;
    std::string callId;  // the provider's tool-use id of the call being answered ("" = call-<order>)
    std::uint64_t seed = 0;
    std::string snapshotSha256, snapshot;
};

// Runs GEN tool calls and writes one receipt per call. There is no memo table of any scope: the handler runs on every
// call (FR-002).
class GenDispatcher {
public:
    GenDispatcher(std::filesystem::path log, std::size_t resultBoundBytes, GenDispatchHooks hooks = {});
    // The tool as the loop sees it; `site` is read at call time.
    ai::ClientTool clientTool(const GenReplayTool& tool, const GenCallSite* site);
    const std::vector<GenReceipt>& receipts() const { return receipts_; }
    // Test only: the next call of `window` writes no receipt row (a dropped receipt).
    void dropNextReceipt(const std::string& window) { drop_ = window; }

private:
    std::filesystem::path log_;
    std::size_t bound_;
    GenDispatchHooks hooks_;
    std::vector<GenReceipt> receipts_;
    std::string drop_;
    int order_ = 0;
};

// The outcome of one dispatch, as receipts record it: delivered, or refused with the gen.* code.
GenReceipt dispatchOutcome(GenReceipt pending, const ai::ToolOutcome& out, std::size_t resultBoundBytes);

struct GenReplayRecord {
    int receipts = 0, equal = 0, refusedSkipped = 0;
    std::vector<std::pair<int, std::string>> mismatches;  // {order, code}
    bool ok() const { return mismatches.empty(); }
    Json toJson() const;
};
GenReplayRecord replayReceipts(const std::vector<GenReceipt>& rows, const std::vector<GenReplayTool>& tools, const GenSnapshotStore& store,
                               std::size_t resultBoundBytes);

}  // namespace mg::orch
