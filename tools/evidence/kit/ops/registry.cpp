// MG-1043: the registry rows and the transport spy (see registry.h).
#include "registry.h"

#include <algorithm>
#include <tuple>

namespace mgevidence::kit {

OpOutcome opGenerateStrategy(const OpContext& c);  // operations.cpp
OpOutcome opNullBase(const OpContext& c);
OpOutcome opCliExport(const OpContext& c);
OpOutcome opMockReply(const OpContext& c);

const std::vector<Operation>& operations() {
    static const std::vector<Operation> rows = [] {
        std::vector<Operation> r = {
            {"cli_export", 1, "none", "none", "studio command line (params.args)", "one exported file", false, 64 * 1024 * 1024, 300, &opCliExport},
            {"generate_strategy", 1, "none", "none", "strategy id, role, bars, integer parameters", "song.mid (SMF)", false, 1024 * 1024, std::nullopt, &opGenerateStrategy},
            {"mock_reply", 1, "none", "none", "the attempt id as the request", "reply.txt (canned mock response)", true, 4096, std::nullopt, &opMockReply},
            {"null_base", 1, "M4", "none", "the brief's base notes", "base.mid (SMF of the base song)", false, 1024 * 1024, std::nullopt, &opNullBase},
        };
        std::sort(r.begin(), r.end(), [](const Operation& a, const Operation& b) { return std::tie(a.id, a.version) < std::tie(b.id, b.version); });
        return r;
    }();
    return rows;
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

std::optional<std::string> Transport::send(const std::string& request) {
    ++mockCalls;
    if (mode == "mock") return "mock response to " + request + "\n";
    return std::nullopt;
}

}  // namespace mgevidence::kit
