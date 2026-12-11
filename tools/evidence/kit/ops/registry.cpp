// MG-1043: the registry rows and the transport spy (see registry.h).
#include "registry.h"

#include "canonjson.h"
#include "files.h"

#include <algorithm>
#include <tuple>

namespace mgevidence::kit {

OpOutcome opGenerateStrategy(const OpContext& c);  // operations.cpp
OpOutcome opNullBase(const OpContext& c);
OpOutcome opCliExport(const OpContext& c);
OpOutcome opMockReply(const OpContext& c);
OpOutcome opRegenBasic(const OpContext& c);    // MG-1062, regen_arms.cpp
OpOutcome opRegenContext(const OpContext& c);
namespace prom {
OpOutcome opSectionSketch(const OpContext& ctx);  // MG-1046, promote/corpus.cpp
}
namespace scoped {  // MG-1109, ops/scoped/
PrepOutcome prepareS(const OpContext& c);
PrepOutcome prepareSNolock(const OpContext& c);
PrepOutcome prepareW(const OpContext& c);
OpOutcome opS(const OpContext& c);
OpOutcome opSNolock(const OpContext& c);
OpOutcome opW(const OpContext& c);
}  // namespace scoped

namespace {
std::vector<Operation>& table() {
    static std::vector<Operation> rows = [] {
        std::vector<Operation> r = {
            {"cli_export", 1, "none", "none", "studio command line (params.args)", "one exported file", false, 64 * 1024 * 1024, 300, &opCliExport},
            {"generate_strategy", 1, "none", "none", "strategy id, role, bars, integer parameters", "song.mid (SMF)", false, 1024 * 1024, std::nullopt, &opGenerateStrategy},
            {"mock_reply", 1, "none", "none", "the attempt id as the request", "reply.txt (canned mock response)", true, 4096, std::nullopt, &opMockReply},
            {"null_base", 1, "M4", "none", "the brief's base notes", "base.mid (SMF of the base song)", false, 1024 * 1024, std::nullopt, &opNullBase},
            {"regen_basic", 1, "none", "none", "the brief seed (fixture song), the definition seed", "song.mid (lead regenerated in bars 2-3, basic arm)", false, 1024 * 1024, std::nullopt, &opRegenBasic},
            {"regen_context", 1, "none", "none", "the brief seed (fixture song), the definition seed; params motif, register_low, register_high", "song.mid (lead regenerated in bars 2-3, context arm)", false, 1024 * 1024, std::nullopt, &opRegenContext},
            {"scoped_S", 1, "M1", "paid", "the brief's stored S request (base plan, scope, lock table L)", "song.mid (the revised plan applied with the locks L)", true, 1024 * 1024, std::nullopt, &scoped::opS, &scoped::prepareS, 2},
            {"scoped_S_nolock", 1, "M3", "paid", "the brief's stored S request bytes unchanged", "song.mid (the revised plan applied over the lock-free copy L0)", true, 1024 * 1024, std::nullopt, &scoped::opSNolock, &scoped::prepareSNolock, 2},
            {"scoped_W", 1, "M2", "paid", "the brief's stored W request (S without the scope member)", "song.mid (the revised plan applied over the lock-free copy L0)", true, 1024 * 1024, std::nullopt, &scoped::opW, &scoped::prepareW, 2},
            {"section_sketch", 1, "none", "none", "the corpus brief's key, mode, metre, tempo and section plan", "song.mid (melody and drums)", false, 1024 * 1024, std::nullopt, &prom::opSectionSketch},
        };
        std::sort(r.begin(), r.end(), [](const Operation& a, const Operation& b) { return std::tie(a.id, a.version) < std::tie(b.id, b.version); });
        return r;
    }();
    return rows;
}
}  // namespace

const std::vector<Operation>& operations() { return table(); }

void registerTestOperation(const Operation& op) {
    auto& t = table();
    t.push_back(op);
    std::sort(t.begin(), t.end(), [](const Operation& a, const Operation& b) { return std::tie(a.id, a.version) < std::tie(b.id, b.version); });
}

const Operation* findOperation(const std::string& id, std::int64_t version) {
    for (const auto& op : operations())
        if (op.id == id && op.version == version) return &op;
    return nullptr;
}

mg::Json operationRow(const Operation& op) {
    mg::Json r = mg::Json::object();
    r["id"] = op.id;
    r["version"] = op.version;
    r["mechanism"] = op.mechanism;
    r["route"] = op.route;
    r["input"] = op.input;
    r["output"] = op.output;
    r["uses_transport"] = op.usesTransport;
    r["max_output_bytes"] = op.maxOutputBytes;
    r["timeout_s"] = op.timeoutS ? mg::Json(*op.timeoutS) : mg::Json(nullptr);
    return r;
}

void Transport::beginAttempt(const std::string& id) {
    attemptId = id;
    seq = 0;
    recorded = mg::Json::array();
}

std::optional<std::string> Transport::send(const std::string& request) {
    ++mockCalls;
    const std::string key = attemptId + "-" + std::to_string(++seq);
    std::optional<std::string> reply;
    if (mode == "mock") reply = mockReplies.count(key) ? mockReplies.at(key) : "mock response to " + request + "\n";
    else if (mode == "replay" && replayResponses.count(key)) reply = replayResponses.at(key);
    if (reply && !recordDir.empty()) {
        mg::Json doc = mg::Json::object();
        doc["schema"] = "mg.kit.response/1";
        doc["attempt_id"] = attemptId;
        doc["seq"] = static_cast<std::int64_t>(seq);
        doc["mode"] = mode;
        doc["request_sha256"] = sha256(request);
        doc["response"] = *reply;
        const std::string bytes = dumps(doc, Form::PrettyUnicode) + "\n";
        std::error_code ec;
        std::filesystem::create_directories(recordDir, ec);
        const std::string name = key + ".json";
        if (!writeBytes(recordDir / name, bytes)) return std::nullopt;
        mg::Json r = mg::Json::object();
        r["seq"] = static_cast<std::int64_t>(seq);
        r["file"] = "responses/" + name;
        r["sha256"] = sha256(bytes);
        recorded.push(r);
    }
    return reply;
}

}  // namespace mgevidence::kit
