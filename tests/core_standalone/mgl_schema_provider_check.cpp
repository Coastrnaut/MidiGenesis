// MG-3438 core.mgl_schema_provider: the shipped MGL schema (docs/mgl/mgl-1.schema.json) run through the provider schema
// checker ai::checkProviderSchema (the documented subset for constrained decoding). The result is asserted, not only
// computed: the schema is refused, and the problems are counted by category against a pinned tally, so any change to the
// schema or the checker shows up here. A small schema inside the subset is accepted, and the same schema with one
// planted unsupported keyword (minimum, then oneOf) is refused naming it. Neither the schema nor the checker is changed
// (AC-2 needs an owner or research decision: specs/3438-mg-3438-mgl-schema-provider-check/research.md).
// Usage: mgl_schema_provider_check <source dir>.
#include "mg_test_main.h"

#include <cstdio>
#include <fstream>
#include <map>
#include <sstream>
#include <string>

#include "midigenesis/ai/structured.h"
#include "midigenesis/core/json.h"

#define CHECK(x)                                                                         \
    do {                                                                                 \
        if (!(x)) {                                                                      \
            std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); \
            return 1;                                                                    \
        }                                                                                \
    } while (0)

namespace {
using namespace mg;

std::string category(const std::string& problem) {
    const auto colon = problem.find(": ");
    const std::string why = colon == std::string::npos ? problem : problem.substr(colon + 2);
    if (why.rfind("'", 0) == 0) return "keyword:" + why.substr(1, why.find('\'', 1) - 1);
    if (why.find("additionalProperties") != std::string::npos) return "additionalProperties";
    if (why.find("optional parameters exceed") != std::string::npos) return "optional_limit";
    if (why.find("union-typed parameters exceed") != std::string::npos) return "union_limit";
    if (why.find("minItems above 1") != std::string::npos) return "keyword:minItems";
    return "other";
}

bool names(const ai::ProviderSchemaReport& r, const std::string& keyword) {
    for (const auto& p : r.problems)
        if (p.find("'" + keyword + "'") != std::string::npos) return true;
    return false;
}
}  // namespace

MG_TEST_MAIN_ARGS(mgl_schema_provider_check, int argc, char** argv) {
    CHECK(argc >= 2);
    const std::string path = std::string(argv[1]) + "/docs/mgl/mgl-1.schema.json";
    std::ifstream in(path, std::ios::binary);
    if (!in) {
        std::fprintf(stderr, "cannot read %s\n", path.c_str());
        return 1;
    }
    std::stringstream ss;
    ss << in.rdbuf();
    auto schema = Json::parse(ss.str());
    if (!schema.ok()) {
        std::fprintf(stderr, "%s is not JSON: %s\n", path.c_str(), schema.error().message.c_str());
        return 1;
    }
    const auto rep = ai::checkProviderSchema(schema.value());
    std::map<std::string, int> tally;
    for (const auto& p : rep.problems) ++tally[category(p)];
    std::printf("mgl_schema_provider_check: ok=%d problems=%zu optional=%d unions=%d\n", rep.ok ? 1 : 0, rep.problems.size(), rep.optionalParameters,
                rep.unionParameters);
    for (const auto& [k, n] : tally) std::printf("  %s %d\n", k.c_str(), n);

    // The asserted result: refused. Pinned tally of the shipped schema at this revision (update with any schema edit).
    CHECK(!rep.ok);
    const std::map<std::string, int> pinned = {
        {"additionalProperties", 2}, {"keyword:maxLength", 25}, {"keyword:maximum", 42}, {"keyword:minLength", 25},
        {"keyword:minimum", 42},     {"keyword:oneOf", 3},      {"optional_limit", 1},
    };
    CHECK(tally == pinned && rep.problems.size() == 140);
    CHECK(rep.optionalParameters == 98 && rep.unionParameters == 0);
    CHECK(rep.optionalParameters > ai::kMaxOptionalParameters && tally.count("optional_limit") == 1);
    CHECK(tally.count("other") == 0);

    // A schema inside the subset is accepted; one planted unsupported keyword is refused naming it.
    auto small = Json::parse(R"({"type": "object", "additionalProperties": false, "required": ["bar"],
        "properties": {"bar": {"type": "integer"}, "kind": {"type": "string", "enum": ["a", "b"]}}})");
    CHECK(small.ok());
    CHECK(ai::checkProviderSchema(small.value()).ok);
    Json withMinimum = small.value();
    withMinimum["properties"]["bar"]["minimum"] = 1;
    const auto r1 = ai::checkProviderSchema(withMinimum);
    CHECK(!r1.ok && names(r1, "minimum"));
    Json withOneOf = small.value();
    Json alt = Json::array();
    Json a1 = Json::object();
    a1["type"] = "string";
    alt.push(a1);
    withOneOf["properties"]["kind"] = Json::object();
    withOneOf["properties"]["kind"]["oneOf"] = alt;
    const auto r2 = ai::checkProviderSchema(withOneOf);
    CHECK(!r2.ok && names(r2, "oneOf"));

    std::printf("mgl_schema_provider_check: the shipped schema is refused (%zu problems); 2 planted keywords refused\n", rep.problems.size());
    std::printf("mgl_schema_provider_check: OK\n");
    return 0;
}
