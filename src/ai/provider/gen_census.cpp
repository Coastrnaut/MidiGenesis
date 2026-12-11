// MG-1145 G1 census digests and G2 caps on the serialized request (see include/midigenesis/ai/gen_census.h). No Qt.
#include "midigenesis/ai/gen_census.h"

#include "midigenesis/ai/structured.h"
#include "midigenesis/ai/toolloop.h"
#include "midigenesis/core/project.h"

namespace mg::ai {

static_assert(kMaxOptionalParameters == 24 && kMaxUnionParameters == 16 && kMaxStrictTools == 20,
              "the GEN caps follow the provider's documented limits");

GenRequestCounts countGenRequest(const Json& body, std::int64_t serializedBytes) {
    GenRequestCounts c;
    c.requestBytes = serializedBytes;
    if (body["tools"].isArray())
        for (const auto& t : body["tools"].asArray()) {
            ++c.tools;
            if (!t["strict"].asBool(false)) continue;
            ++c.strictTools;
            const auto rep = checkProviderSchema(t["input_schema"]);
            c.optionalParameters += rep.optionalParameters;
            c.unionParameters += rep.unionParameters;
        }
    const Json& out = body["output_config"]["format"]["schema"];
    if (out.isObject()) {  // the output schema counts like a strict schema (as runToolLoop counts it)
        const auto rep = checkProviderSchema(out);
        c.optionalParameters += rep.optionalParameters;
        c.unionParameters += rep.unionParameters;
    }
    return c;
}

std::vector<GenLimitFailure> genCapFailures(const GenRequestCounts& c, const GenCaps& caps) {
    std::vector<GenLimitFailure> f;
    auto over = [&](const char* code, const char* limit, std::int64_t count, std::int64_t cap) {
        if (count > cap) f.push_back({code, limit, count, cap});
    };
    over("gen.cap_exceeded", "tools_per_role", c.tools, caps.toolsPerRole);
    over("gen.cap_exceeded", "strict_tools", c.strictTools, caps.strictTools);
    over("gen.cap_exceeded", "optional_parameters", c.optionalParameters, caps.optionalParameters);
    over("gen.cap_exceeded", "union_parameters", c.unionParameters, caps.unionParameters);
    over("gen.request_bytes", "request_bytes", c.requestBytes, caps.requestBytes);
    return f;
}

std::optional<ProviderFailure> checkGenRequest(const Json& body, std::int64_t serializedBytes, const GenCaps& caps, const std::string& role,
                                               const std::string& stage, int requestIndex) {
    const std::string where = " (role " + role + ", stage " + stage + ")";
    if (requestIndex > caps.turnBound)
        return makeFailure(FailureKind::LimitExceeded, "gen.turn_bound",
                           "gen.turn_bound: request " + std::to_string(requestIndex) + " of this attempt is over the turn bound " +
                               std::to_string(caps.turnBound) + where + "; nothing was sent");
    const auto failures = genCapFailures(countGenRequest(body, serializedBytes), caps);
    if (failures.empty()) return std::nullopt;
    const auto& x = failures.front();
    return makeFailure(FailureKind::LimitExceeded, x.code,
                       x.code + ": " + x.limit + " " + std::to_string(x.count) + " > cap " + std::to_string(x.cap) + where + "; nothing was sent");
}

std::string handlerDigest(const std::string& source, const std::string& handlerEntry, int behaviourVersion) {
    return sha256Hex(source + "\t" + handlerEntry + "\t" + std::to_string(behaviourVersion) + "\n");
}

std::string canonicalCensus(const Json& doc) {
    Json copy = Json::object();  // a fresh object: Json copies share their storage
    if (doc.isObject())
        for (const auto& [k, v] : doc.asObject())
            if (k != "census_sha256") copy[k] = v;
    return copy.dump() + "\n";
}

std::string censusSha256(const Json& doc) { return sha256Hex(canonicalCensus(doc)); }

}  // namespace mg::ai
