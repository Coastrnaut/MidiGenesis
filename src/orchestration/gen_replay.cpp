// MG-1147 G5 dispatch with no output cache, snapshot store and replay (see include/midigenesis/orchestration/gen_replay.h).
// No Qt.
#include "midigenesis/orchestration/gen_replay.h"

#include <fstream>
#include <iterator>

#include "midigenesis/core/project.h"

namespace mg::orch {

namespace {
std::string readAll(const std::filesystem::path& p, bool& ok) {
    std::ifstream f(p, std::ios::binary);
    ok = static_cast<bool>(f);
    return ok ? std::string(std::istreambuf_iterator<char>(f), {}) : std::string();
}
std::string schemaDigest(const ai::ToolDefinition& d) { return sha256Hex(d.inputSchema.dump()); }
}  // namespace

GenSnapshotStore::GenSnapshotStore(std::filesystem::path runDir) : dir_(std::move(runDir) / "gen-snapshots") {}

Result<std::string> GenSnapshotStore::put(const std::string& bytes) {
    const std::string sha = sha256Hex(bytes);
    std::error_code ec;
    std::filesystem::create_directories(dir_, ec);
    const auto p = dir_ / (sha + ".json");
    if (std::filesystem::exists(p, ec)) return sha;  // written once per hash
    std::ofstream f(p, std::ios::binary);
    f << bytes;
    f.close();
    if (!f) {
        std::filesystem::remove(p, ec);  // a part of a snapshot must not count as the stored one
        return Result<std::string>::fail("gen.snapshot_store", "cannot write the snapshot store");
    }
    return sha;
}

Result<std::string> GenSnapshotStore::get(const std::string& sha256) const {
    bool ok = false;
    std::string bytes = readAll(dir_ / (sha256 + ".json"), ok);
    if (!ok) return Result<std::string>::fail("gen.replay_snapshot_missing", "snapshot " + sha256.substr(0, 12) + " is not in the store");
    if (sha256Hex(bytes) != sha256)
        return Result<std::string>::fail("gen.replay_snapshot_missing", "snapshot " + sha256.substr(0, 12) + " was altered");
    return bytes;
}

GenReceipt dispatchOutcome(GenReceipt r, const ai::ToolOutcome& out, std::size_t bound) {
    if (!out.ok && out.content.rfind("gen.", 0) == 0) {
        r.outcome = "refused";
        r.refusalCode = out.content.substr(0, out.content.find(':'));
        return r;
    }
    if (bound > 0 && out.content.size() > bound) {
        r.outcome = "refused";
        r.refusalCode = "gen.result_too_large";
        return r;
    }
    r.outcome = "delivered";
    r.outputSha256 = sha256Hex(out.content);
    r.outputBytes = static_cast<std::int64_t>(out.content.size());
    r.outputKept = out.content.substr(0, std::min(out.content.size(), kGenReceiptKeepBytes));
    return r;
}

GenDispatcher::GenDispatcher(std::filesystem::path log, std::size_t resultBoundBytes, GenDispatchHooks hooks)
    : log_(std::move(log)), bound_(resultBoundBytes), hooks_(std::move(hooks)) {}

ai::ClientTool GenDispatcher::clientTool(const GenReplayTool& tool, const GenCallSite* site) {
    ai::ClientTool c;
    c.definition = tool.definition;
    c.identity = {"core_song_tool", tool.definition.name, 1, "read", "validated_snapshot"};
    const std::string schema = schemaDigest(tool.definition);
    c.handler = [this, tool, site, schema](const Json& input) -> ai::ToolOutcome {
        GenReceipt r;
        r.order = ++order_;
        r.cell = site->cell;
        r.window = site->window;
        r.attempt = site->attempt;
        r.requestIndex = site->requestIndex;
        r.tool = tool.definition.name;
        r.callId = site->callId.empty() ? "call-" + std::to_string(r.order) : site->callId;
        r.schemaSha256 = schema;
        r.handlerDigest = tool.handlerDigest;
        r.seed = site->seed;
        r.snapshotSha256 = site->snapshotSha256;
        r.argsJson = input.dump();
        r.argsSha256 = sha256Hex(r.argsJson);
        std::optional<ai::ToolOutcome> planted;
        if (hooks_.beforeHandler) planted = hooks_.beforeHandler(r);
        // No memo table: without a planted outcome the handler runs on every call.
        ai::ToolOutcome out = planted ? *planted : tool.run(site->snapshot, input, site->seed);
        r = dispatchOutcome(std::move(r), out, bound_);
        receipts_.push_back(r);
        if (drop_ == r.window) drop_.clear();
        else (void)appendReceipt(log_, r);
        if (r.outcome == "refused") return {false, out.ok ? r.refusalCode + ": " + std::to_string(out.content.size()) + " bytes > bound " + std::to_string(bound_) : out.content};
        return out;
    };
    return c;
}

Json GenReplayRecord::toJson() const {
    Json j = Json::object();
    j["receipts"] = receipts;
    j["equal"] = equal;
    j["refused_skipped"] = refusedSkipped;
    Json m = Json::array();
    for (const auto& [order, code] : mismatches) {
        Json e = Json::object();
        e["order"] = order;
        e["code"] = code;
        m.push(e);
    }
    j["mismatches"] = m;
    j["verdict"] = ok() ? "equal" : "mismatch";
    return j;
}

GenReplayRecord replayReceipts(const std::vector<GenReceipt>& rows, const std::vector<GenReplayTool>& tools, const GenSnapshotStore& store,
                               std::size_t bound) {
    GenReplayRecord rec;
    for (const auto& row : rows) {
        const GenReplayTool* tool = nullptr;
        for (const auto& t : tools)
            if (t.definition.name == row.tool) tool = &t;
        if (row.outcome == "delivered") ++rec.receipts;
        else ++rec.refusedSkipped;
        if (!tool || tool->handlerDigest != row.handlerDigest || schemaDigest(tool->definition) != row.schemaSha256) {
            rec.mismatches.push_back({row.order, "gen.replay_digest_mismatch"});
            continue;
        }
        auto snap = store.get(row.snapshotSha256);
        if (!snap.ok()) {
            rec.mismatches.push_back({row.order, "gen.replay_snapshot_missing"});
            continue;
        }
        auto args = Json::parse(row.argsJson);
        if (!args.ok() || sha256Hex(row.argsJson) != row.argsSha256) {
            rec.mismatches.push_back({row.order, "gen.replay_mismatch"});
            continue;
        }
        GenReceipt again = dispatchOutcome(row, tool->run(snap.value(), args.value(), row.seed), bound);
        if (row.outcome == "refused") {
            if (again.outcome != "refused" || again.refusalCode != row.refusalCode) rec.mismatches.push_back({row.order, "gen.replay_mismatch"});
            continue;
        }
        if (again.outcome == "delivered" && again.outputSha256 == row.outputSha256) ++rec.equal;
        else rec.mismatches.push_back({row.order, "gen.replay_mismatch"});
    }
    return rec;
}

}  // namespace mg::orch
