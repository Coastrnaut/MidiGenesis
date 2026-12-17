// MG-3631 (F22): the immutable replay cache (see include/midigenesis/workspace/replay_cache.h).
#include "midigenesis/workspace/replay_cache.h"

#include <optional>
#include <system_error>
#include <vector>

#include "midigenesis/core/fs.h"
#include "midigenesis/workspace/experiment_io.h"

namespace mg::exper {

namespace fs = std::filesystem;

Json ReplayKey::json() const {
    Json j = Json::object();
    j["layer"] = layer;
    j["reference_midi_sha256"] = referenceMidiSha;
    j["settings_sha256"] = settingsSha;
    j["toolchain_sha256"] = toolchainSha;
    j["reader"] = reader;
    Json h = Json::object();
    for (const auto& [k, v] : hostDigests) h[k] = v;
    j["host"] = h;
    if (layer == "comparison") {
        j["source_sha256"] = sourceSha;
        j["plan_sha256"] = planSha;
        j["protection_sha256"] = protectionSha;
        j["parent_sha256"] = parentSha;
    } else {
        j["candidate_midi_sha256"] = candidateMidiSha;
    }
    return j;
}

Result<std::string> ReplayKey::digest() const {
    auto need = [](const std::string& v, const char* name) -> std::optional<Error> {
        if (v.empty()) return Error{"cache.incomplete_key", std::string("the replay key lacks ") + name};
        return std::nullopt;
    };
    std::vector<std::pair<const std::string*, const char*>> req{{&referenceMidiSha, "reference_midi_sha256"},
                                                                {&settingsSha, "settings_sha256"},
                                                                {&toolchainSha, "toolchain_sha256"},
                                                                {&reader, "reader"}};
    if (layer == "comparison") {
        req.push_back({&sourceSha, "source_sha256"});
        req.push_back({&planSha, "plan_sha256"});
        req.push_back({&protectionSha, "protection_sha256"});
        req.push_back({&parentSha, "parent_sha256"});
        if (!candidateMidiSha.empty()) return Error{"cache.layer", "a comparison key names its source, not a MIDI-only candidate"};
    } else if (layer == "midi") {
        req.push_back({&candidateMidiSha, "candidate_midi_sha256"});
        if (!sourceSha.empty() || !planSha.empty() || !protectionSha.empty() || !parentSha.empty())
            return Error{"cache.layer", "a MIDI-only key carries no source, plan, protection or parent"};
    } else {
        return Error{"cache.layer", "unknown layer " + layer};
    }
    for (const auto& [v, name] : req)
        if (auto e = need(*v, name)) return *e;
    return digestOf(json());
}

ReplayCache::ReplayCache(fs::path root, CacheOptions options) : root_(std::move(root)), options_(options) {}

void ReplayCache::quarantine(const fs::path& file, const std::string& key, const std::string& reason) {
    std::error_code ec;
    fs::create_directories(root_ / "quarantine", ec);
    for (int n = 1; n < 100000; ++n) {
        const fs::path dest = root_ / "quarantine" / (key + "." + std::to_string(n) + ".json");
        if (fs::exists(dest, ec)) continue;
        fs::rename(file, dest, ec);
        (void)platform::saveAtomic(root_ / "quarantine" / (key + "." + std::to_string(n) + ".reason.txt"), reason + "\n");
        break;
    }
    ++quarantined_;
}

Lookup ReplayCache::lookup(const ReplayKey& key) {
    std::lock_guard<std::mutex> g(mu_);
    Lookup out;
    auto d = key.digest();
    if (!d.ok()) {
        out.status = "miss";
        out.reason = d.error().code + ": " + d.error().message;
        ++misses_;
        return out;
    }
    const fs::path file = root_ / "entries" / (d.value() + ".json");
    std::error_code ec;
    if (!fs::exists(file, ec)) {
        out.status = "miss";
        out.reason = "no entry";
        ++misses_;
        return out;
    }
    auto e = readJson(file);
    std::string bad;
    if (!e.ok()) bad = "unreadable entry: " + e.error().code;
    else if (e.value()["schema"].asString() != "mg.replay.entry/1") bad = "not a replay entry";
    else if (e.value()["entry_sha256"].asString() != digestOf(without(e.value(), "entry_sha256"))) bad = "entry digest does not verify";
    else if (e.value()["key"].dump() != key.json().dump() || e.value()["key_sha256"].asString() != d.value())
        bad = "stored key differs from the requested key";
    if (!bad.empty()) {
        quarantine(file, d.value(), bad);
        out.status = "quarantined";
        out.reason = bad;
        ++misses_;
        return out;
    }
    const std::string status = e.value()["status"].asString();
    if (status != "complete") {
        out.status = status == "partial" ? "partial" : "failed";
        out.reason = "a " + out.status + " record is never served";
        out.error = e.value()["error"].asString();
        ++misses_;
        return out;
    }
    out.hit = true;
    out.status = "hit";
    out.result = e.value()["result"];
    ++hits_;
    return out;
}

Status ReplayCache::store(const ReplayKey& key, const std::string& status, const Json& result, const std::string& error) {
    std::lock_guard<std::mutex> g(mu_);
    if (status != "complete" && status != "failed" && status != "partial")
        return Status::fail("cache.status", "status must be complete, failed or partial");
    auto d = key.digest();
    if (!d.ok()) return d.error();
    Json e = Json::object();
    e["schema"] = "mg.replay.entry/1";
    e["key"] = key.json();
    e["key_sha256"] = d.value();
    e["status"] = status;
    e["result"] = result;
    e["error"] = error;
    e["entry_sha256"] = digestOf(e);
    const fs::path file = root_ / "entries" / (d.value() + ".json");
    std::error_code ec;
    fs::create_directories(file.parent_path(), ec);
    if (fs::exists(file, ec)) {
        auto have = readJson(file);
        const bool verified = have.ok() && have.value()["entry_sha256"].asString() == digestOf(without(have.value(), "entry_sha256"));
        if (verified && have.value()["status"].asString() == "complete") {
            if (have.value()["result"].dump() == result.dump() && status == "complete") return okStatus();
            return Status::fail("cache.conflict", "a complete entry is immutable; the original is kept: " + pathToUtf8(file));
        }
        if (verified) {
            fs::create_directories(root_ / "failed", ec);
            for (int n = 1; n < 100000; ++n) {
                const fs::path dest = root_ / "failed" / (d.value() + "." + std::to_string(n) + ".json");
                if (fs::exists(dest, ec)) continue;
                fs::copy_file(file, dest, ec);
                break;
            }
        } else {
            quarantine(file, d.value(), "damaged entry found while storing");
        }
    }
    platform::SaveOptions so;
    so.failAt = options_.failWriteAt;
    auto w = platform::saveAtomic(file, e.dump() + "\n", so);
    if (!w.ok()) return Status::fail("cache.write", "cache entry not written (" + w.error().code + "): " + w.error().message);
    return okStatus();
}

Observation CachingExecutor::evaluate(const Plan& plan, const Node& node) {
    const ReplayKey key = keyOf_(plan, node);
    Lookup l = cache_.lookup(key);
    if (l.hit) {
        Observation o = observationFrom(l.result);
        o.cached = true;
        return o;
    }
    Observation o = inner_.evaluate(plan, node);
    const bool done = o.state == "completed" || o.state == "refused";
    Json r = observationJson(o);
    (void)cache_.store(key, done ? "complete" : "failed", r, done ? std::string() : o.cause);
    return o;
}

}  // namespace mg::exper
