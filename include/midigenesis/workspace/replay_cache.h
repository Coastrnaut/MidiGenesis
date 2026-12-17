#pragma once
// MG-3631 (F22): the immutable replay cache of the experiment controller (MG-3629). Part of mg_core: Qt-free.
// Spec: specs/3631-mg-3631-mgchart-replay-cache/spec.md.
//
// Results are deduplicated only at the layer whose inputs match:
//   comparison  keyed by the exact source, the reference MIDI, the plan, the effective settings, the protection policy,
//               the toolchain, the reader and the relevant host digests. Equal scores never merge distinct exports.
//   midi        a MIDI-only calculation keyed by the candidate MIDI, the reference MIDI, the analysis settings, the
//               toolchain and the reader, with no source field: two sources with identical credited MIDI may share it,
//               while their comparison entries (source, scope, credit, reader, protections, parent) stay separate.
// A key with any required field missing is refused (cache.incomplete_key: lost context never hits).
//
// Layout under the cache root:
//   entries/<key sha256>.json   mg.replay.entry/1: the full key, its digest, status (complete, failed, partial), the
//                               result or the error, and the entry's own digest. A hit needs the stored key to equal the
//                               requested key field by field and the entry digest to verify; the filename alone never
//                               decides.
//   failed/<key>.<n>.json       failed or partial records replaced by a later complete result (kept, never served)
//   quarantine/<key>.<n>.json   damaged or mismatching entries, with <key>.<n>.reason.txt; never promoted
#include <filesystem>
#include <functional>
#include <map>
#include <mutex>
#include <string>

#include "midigenesis/core/json.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/core/result.h"
#include "midigenesis/workspace/experiment_controller.h"

namespace mg::exper {

struct ReplayKey {
    std::string layer = "comparison";  // comparison or midi
    std::string sourceSha;             // comparison only
    std::string candidateMidiSha;      // midi only
    std::string referenceMidiSha, planSha, settingsSha, protectionSha, toolchainSha, reader;
    std::string parentSha;             // comparison only: the verified parent pair digest
    std::map<std::string, std::string> hostDigests;

    Json json() const;
    Result<std::string> digest() const;  // cache.incomplete_key when a required field of the layer is missing
};

struct Lookup {
    bool hit = false;
    std::string status;  // hit, miss, failed, partial, quarantined
    std::string reason;
    Json result;
    std::string error;   // the stored error of a failed or partial record
};

struct CacheOptions {
    platform::SaveStep failWriteAt = platform::SaveStep::None;  // test: a transient failed write
};

class ReplayCache {
public:
    explicit ReplayCache(std::filesystem::path root, CacheOptions options = {});
    Lookup lookup(const ReplayKey& key);
    // status complete, failed or partial. A complete entry is immutable: storing a different result under it is
    // refused (cache.conflict) and the original is kept. A failed or partial record is moved to failed/ when a
    // complete result replaces it. A failed write keeps the original and names the path and the step.
    Status store(const ReplayKey& key, const std::string& status, const Json& result, const std::string& error = "");
    int hits() const { return hits_; }
    int misses() const { return misses_; }
    int quarantined() const { return quarantined_; }
    void setOptions(CacheOptions o) { options_ = o; }

private:
    std::filesystem::path root_;
    CacheOptions options_;
    int hits_ = 0, misses_ = 0, quarantined_ = 0;
    std::mutex mu_;  // one cache object may serve several workers
    void quarantine(const std::filesystem::path& file, const std::string& key, const std::string& reason);
};

// Wraps an executor: a complete cached result is returned with cached = true; a miss evaluates and stores completed
// and refused observations as complete, failures as failed (kept, never served as a hit).
class CachingExecutor final : public Executor {
public:
    using KeyOf = std::function<ReplayKey(const Plan&, const Node&)>;
    CachingExecutor(Executor& inner, ReplayCache& cache, KeyOf keyOf) : inner_(inner), cache_(cache), keyOf_(std::move(keyOf)) {}
    Observation evaluate(const Plan& plan, const Node& node) override;

private:
    Executor& inner_;
    ReplayCache& cache_;
    KeyOf keyOf_;
};

}  // namespace mg::exper
