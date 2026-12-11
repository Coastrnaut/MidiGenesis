// MG-1146 G3 read-only context and G4 refusals of the GEN route (see include/midigenesis/ai/gen_readonly.h). No Qt.
#include "midigenesis/ai/gen_readonly.h"

#include <algorithm>

#include "midigenesis/analysis/metric_registry.h"
#include "midigenesis/core/call_guard.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "midigenesis/generators/edit.h"

namespace mg::ai {

namespace {
bool validConstraintId(const std::string& id) {
    if (id.empty()) return false;
    return std::all_of(id.begin(), id.end(), [](char c) { return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_' || c == '.'; });
}
bool isLowerHex64(std::string_view s) {
    return s.size() == 64 && std::all_of(s.begin(), s.end(), [](char c) { return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'); });
}
std::string prefix(const std::string& s) { return s.substr(0, std::min<std::size_t>(12, s.size())); }
}  // namespace

std::string snapshotFactsHash(const ValidatedSnapshot& s) {
    Json j = Json::object();
    j["cell_id"] = s.cellId;
    j["window_index"] = s.windowIndex;
    j["revision_hash"] = s.revisionHash;
    j["score_events"] = s.score ? edit::canonicalEventHash(*s.score) : std::string();
    j["shared_facts"] = s.sharedFacts;
    return sha256Hex(j.dump());
}

ValidationRecord validationRecordOf(const ValidatedSnapshot& s) { return {s.cellId, s.windowIndex, s.revisionHash, snapshotFactsHash(s)}; }

std::optional<std::pair<std::string, std::string>> checkGenContext(const GenContext& ctx) {
    if (!ctx.snapshot) return std::make_pair(std::string("gen.context_hidden_state"), std::string("no validated snapshot is bound to this tool"));
    const ValidatedSnapshot& s = *ctx.snapshot;
    if (s.cellId != ctx.record.cellId || s.windowIndex != ctx.record.windowIndex)
        return std::make_pair(std::string("gen.context_other_cell"),
                              "the snapshot belongs to cell " + s.cellId + " window " + std::to_string(s.windowIndex) + ", not cell " + ctx.record.cellId +
                                  " window " + std::to_string(ctx.record.windowIndex));
    if (s.revisionHash != ctx.record.revisionHash)
        return std::make_pair(std::string("gen.context_stale"),
                              "the snapshot is revision " + prefix(s.revisionHash) + ", the window was validated on " + prefix(ctx.record.revisionHash));
    const std::string facts = snapshotFactsHash(s);
    if (facts != ctx.record.factsHash)
        return std::make_pair(std::string("gen.context_hidden_state"),
                              "the snapshot content hash " + prefix(facts) + " differs from the validated " + prefix(ctx.record.factsHash));
    return std::nullopt;
}

Result<std::set<std::string>> parseGuardFamilyList(std::string_view bytes, std::string_view expectedSha256, const std::set<std::string>& known) {
    using R = Result<std::set<std::string>>;
    auto bad = [](const std::string& why) { return R::fail("gen.guard_list_invalid", "the guard-family list is invalid: " + why); };
    if (!isLowerHex64(expectedSha256)) return bad("the pinned sha256 is not 64 lowercase hex");
    if (sha256Hex(std::string(bytes)) != expectedSha256) return bad("sha256 mismatch");
    auto j = Json::parse(bytes);
    if (!j.ok() || !j.value().isObject()) return bad("not a JSON object");
    const Json& d = j.value();
    if (!d["version"].isInt() || d["version"].asInt() != 1) return bad("version must be 1");
    if (!d["families"].isArray()) return bad("families must be an array");
    std::set<std::string> out;
    std::string last;
    bool first = true;
    for (const auto& f : d["families"].asArray()) {
        if (!f.isString() || f.asString().empty()) return bad("every family must be a non-empty string");
        const std::string name = f.asString();
        if (!first && name == last) return bad("duplicate family " + name);
        if (!first && name < last) return bad("families are not sorted at " + name);
        if (!known.count(name)) return bad("unknown family " + name);
        out.insert(name);
        last = name;
        first = false;
    }
    return out;
}

std::set<std::string> registeredMetricFamilies() {
    std::set<std::string> f;
    for (const auto& s : analysis::metricRegistry()) f.insert(s.family);
    return f;
}

std::string genNotOfferableReason(const ClientTool& t) {
    const std::string& n = t.definition.name;
    if (n == "metrics_catalog" || n.rfind("evaluate_", 0) == 0) return "metric_leak";
    const ToolIdentity& id = t.identity;
    if (id.sideEffect != "read" && id.sideEffect != "analyze") return "not_read_only";
    if (id.snapshotRead != "validated_snapshot" && id.snapshotRead != "stateless") return "snapshot_read: " + id.snapshotRead;
    if (!id.metricFamilies.empty()) return "metric_families";
    std::set<std::string> ids;
    for (const auto& [cid, text] : id.constraints) {
        (void)text;
        if (!validConstraintId(cid) || !ids.insert(cid).second) return "constraints";
    }
    return {};
}

ClientTool guardedGenTool(ClientTool tool, std::shared_ptr<const GenContext> ctx, std::set<std::string> deniedFamilies) {
    auto inner = tool.handler;
    const std::string name = tool.definition.name;
    const std::string side = tool.identity.sideEffect;
    tool.handler = [inner, name, side, ctx, deniedFamilies](const Json& input) -> ToolOutcome {
        if (ctx)
            if (auto bad = checkGenContext(*ctx)) return {false, bad->first + ": " + name + ": " + bad->second};
        if (side != "read" && side != "analyze") return {false, "gen.not_read_only: " + name + " is declared " + (side.empty() ? "without a side effect" : side)};
        core::CallGuardScope scope(name, deniedFamilies);
        if (!scope.ok()) return {false, "gen.guard_nested: " + name + ": a guard scope is already open"};
        ToolOutcome out = inner(input);
        const auto v = scope.violations();
        if (v.empty()) return out;
        const auto& first = v.front();  // the first recorded violation gives the code; no partial handler output is kept
        if (first.code == "gen.metric_leak")
            return {false, "gen.metric_leak: " + name + " reached the guard family " + first.family + "; no metric value is returned"};
        return {false, first.code + ": " + name + " reached " + first.entry + "; nothing was changed"};
    };
    return tool;
}

std::map<std::string, std::string> sharedFactConstraints(std::string_view facts) {
    std::map<std::string, std::string> out;
    bool in = false;
    std::size_t pos = 0;
    while (pos <= facts.size()) {
        std::size_t end = facts.find('\n', pos);
        if (end == std::string_view::npos) end = facts.size();
        std::string line(facts.substr(pos, end - pos));
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (!in) {
            if (line == "constraints:") in = true;
        } else {
            if (line.empty()) break;
            const auto colon = line.find(": ");
            if (colon != std::string::npos && validConstraintId(line.substr(0, colon))) out[line.substr(0, colon)] = line.substr(colon + 2);
        }
        if (end == facts.size()) break;
        pos = end + 1;
    }
    return out;
}

std::vector<std::pair<std::string, std::string>> hiddenConstraints(const std::vector<ClientTool>& tools, std::string_view sharedFacts) {
    const auto facts = sharedFactConstraints(sharedFacts);
    std::vector<std::pair<std::string, std::string>> out;
    for (const auto& t : tools)
        for (const auto& [id, text] : t.identity.constraints) {
            const auto it = facts.find(id);
            if (it == facts.end() || it->second != text) out.emplace_back(t.definition.name, id);
        }
    return out;
}

}  // namespace mg::ai
