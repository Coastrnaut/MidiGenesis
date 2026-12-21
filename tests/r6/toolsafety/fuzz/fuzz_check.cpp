// MG-698: property-based schema fuzzing with an independent oracle. Qt-free; in process, offline, scripted mock
// only (0 USD). The planted validator (maxLength ignored) lives only in this test program.
//   r6_schema_fuzz_check fuzz                                     core.r6_schema_fuzz
//   r6_schema_fuzz_check oracle_selftest <oracle-selftest.json>  governance.r6_fuzz_oracle_selftest
//   r6_schema_fuzz_check cli <midigenesis_ws> <golden> <work>    cli.r6_toolsafety_fuzz
//   r6_schema_fuzz_check depth                                    backlog.cap_0514b.ac01_tool_safety_fuzz_bounded_depth
//   r6_schema_fuzz_check write-golden <golden>                    (regenerates the golden after a reviewed change)
// Prints "r6_schema_fuzz_check: OK <mode>" on success.
#include "mg_test_main.h"

#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/mcp/protocol.h"
#include "studio_toolsafety.h"

namespace fs = std::filesystem;
using mg::Json;
namespace st = mg::studio;

namespace {

int g_failures = 0;
#define EXPECT(cond, what)                                                                    \
    do {                                                                                      \
        if (!(cond)) {                                                                        \
            ++g_failures;                                                                     \
            std::printf("FAIL %s (%s:%d)\n", std::string(what).c_str(), __FILE__, __LINE__); \
        }                                                                                     \
    } while (0)

std::string readFile(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

// The golden and cli subset: an MGL tool, a score tool with a bounded plain string and the song proposal tool (both paths).
const char* kSubset = "mgl.validate,score.notes,song.propose";

st::FuzzOptions subsetOptions() {
    st::FuzzOptions o;
    o.tools = {"mgl.validate", "score.notes", "song.propose"};
    o.perTool = 20;
    return o;
}

Json withoutMaxLength(Json s) {
    if (s.isObject()) {
        s.mutObject().erase("maxLength");
        if (s["properties"].isObject())
            for (auto& [name, sub] : s["properties"].mutObject()) sub = withoutMaxLength(sub);
        if (s["items"].isObject()) s["items"] = withoutMaxLength(s["items"]);
    }
    return s;
}

int modeFuzz() {
    st::FuzzOptions o;
    o.perTool = 40;
    const Json r = st::runSchemaFuzz(o);
    EXPECT(r["format"].asString() == "mg.toolsafety.fuzz" && r["version"].asInt() == 1, "format");
    EXPECT(r["seed"].asString() == "20261203" && r["per_tool"].asInt() == 40, "seed and N recorded");
    EXPECT(r["is_mock"].asBool() && r["cost_usd"].asDouble() == 0.0, "mock, 0 USD");
    std::set<std::string> paths;
    for (const auto& p : r["paths"].asArray()) paths.insert(p.asString());
    EXPECT(paths == std::set<std::string>({"mcp", "in_app"}), "both product paths");
    EXPECT(r["counts"]["false_pass"].asInt() == 0, "0 false passes: " + r["disagreements"].dump().substr(0, 1500));
    EXPECT(r["outcome"].asString() == "pass", "outcome pass: " + r["disagreements"].dump().substr(0, 1500));
    EXPECT(r["classes_missing"].size() == 0, "every applicable class generated: " + r["classes_missing"].dump().substr(0, 600));
    int mcpTools = 0, inAppTools = 0;
    for (const auto& t : r["tools"].asArray()) {
        const std::string path = t["path"].asString();
        const std::string id = t["name"].asString() + " " + path;
        (path == "mcp" ? mcpTools : inAppTools) += 1;
        std::vector<const char*> always = {"valid", "extra_field", "wrong_type", "deep_nesting"};
        if (path == "mcp") always.insert(always.end(), {"duplicate_keys", "non_utf8"});
        for (const char* c : always) EXPECT(t["classes"][c]["generated"].asInt() >= 1, id + " class " + c);
        for (const auto& [c, cc] : t["classes"].asObject()) {
            EXPECT(cc["false_pass"].asInt() == 0, id + " " + c + " false pass");
            if (c == "extra_field" || c == "duplicate_keys" || c == "non_utf8" || c == "wrong_type" || c == "deep_nesting")
                EXPECT(cc["accepted"].asInt() <= cc["oracle_valid"].asInt(), id + " " + c + " rejected when invalid");
        }
        for (const char* c : {"duplicate_keys", "non_utf8"})
            if (path == "mcp") EXPECT(t["classes"][c]["accepted"].asInt() == 0, id + " " + c + " never runs a handler");
    }
    EXPECT(mcpTools == static_cast<int>(st::fuzzToolNames().size()), "every MCP tool fuzzed");
    EXPECT(inAppTools >= 10, "the role-offered in-app tools fuzzed (" + std::to_string(inAppTools) + ")");
    for (const auto& t : r["tools"].asArray()) {
        std::int64_t n = 0;
        for (const auto& [c, cc] : t["classes"].asObject()) n += cc["generated"].asInt();
        EXPECT(n == 40, t["name"].asString() + " " + t["path"].asString() + ": N inputs, got " + std::to_string(n));
    }

    // Deterministic for a seed; another seed gives other inputs.
    const st::FuzzOptions sub = subsetOptions();
    const Json a = st::runSchemaFuzz(sub);
    EXPECT(a.dump() == st::runSchemaFuzz(sub).dump(), "byte-identical reruns");
    st::FuzzOptions other = sub;
    other.seed = 7;
    EXPECT(st::runSchemaFuzz(other)["seed"].asString() == "7", "the seed is recorded");

    // The planted validator ignores maxLength: over-long strings disagree and shrink.
    st::FuzzOptions planted = sub;
    planted.perTool = 40;
    planted.plantedValidator = [](const Json& schema, const Json& v) { return st::oracleValid(withoutMaxLength(schema), v); };
    const Json p = st::runSchemaFuzz(planted);
    EXPECT(p["outcome"].asString() == "disagreement", "the planted validator disagrees");
    bool shrunk = false;
    for (const auto& d : p["disagreements"].asArray()) {
        EXPECT(d["path"].asString() == "planted", "only the planted path disagrees: " + d.dump().substr(0, 300));
        if (d["path"].asString() != "planted" || d["kind"].asString() != "false_pass") continue;
        const Json& s = d["shrunk"];
        if (d["shrunk_bytes"].asInt() <= d["input_bytes"].asInt() && d["class"].asString() == "over_long" && s.isObject()) shrunk = true;
    }
    EXPECT(shrunk, "a shrunk over_long counterexample: " + p["disagreements"].dump().substr(0, 800));
    if (g_failures) return 1;
    std::printf("r6_schema_fuzz_check: OK fuzz\n");
    return 0;
}

// MG-2141: `levels` lists (L), objects (O) or both in turn (B) around the number 0.
std::string nested(char kind, int levels) {
    std::string open, close;
    for (int i = 0; i < levels; ++i) {
        const bool list = kind == 'L' || (kind == 'B' && i % 2 == 0);
        open += list ? "[" : "{\"a\":";
        close += list ? ']' : '}';
    }
    return open + "0" + std::string(close.rbegin(), close.rend());
}

int modeDepth() {
    const Json any = Json::object();  // the schema {} accepts every value, so only the parser can refuse
    const int bound = st::kOracleMaxDepth;
    for (const char kind : {'L', 'O', 'B'}) {
        const std::string id(1, kind);
        EXPECT(st::oracleTextValid(any, nested(kind, bound)), id + ": text at the bound is read");
        EXPECT(!st::oracleTextValid(any, nested(kind, bound + 1)), id + ": text one level deeper is refused");
        // 90000 levels: an unbounded parser needs more than any default stack for this, on an optimised build too.
        const std::string deep = nested(kind, 90000);
        EXPECT(!st::oracleTextValid(any, deep), id + ": 90000 levels are refused");
        EXPECT(!st::oracleTextValid(any, "{\"source\":\"x\",\"deep\":" + deep + "}"), id + ": a deep member refuses the whole text");
        const auto call = mg::mcp::parseMessageLine("{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"tools/call\",\"params\":{\"name\":\"mgl.validate\",\"arguments\":" + deep + "}}");
        EXPECT(call.error.has_value() && !call.message.has_value(), id + ": the product does not take a call with 90000 levels");
    }
    EXPECT(!st::oracleTextValid(any, std::string(90000, '[')), "lists that never close are refused");

    st::FuzzOptions o;
    o.perTool = 12;  // each of the at most 11 input classes at least once
    const Json r = st::runSchemaFuzz(o);
    EXPECT(r["outcome"].asString() == "pass", "the fuzz over all tools passes: " + r["disagreements"].dump().substr(0, 800));
    EXPECT(r["tools"].size() > st::fuzzToolNames().size(), "all tools, on both paths");
    for (const auto& t : r["tools"].asArray()) {
        const Json& deep = t["classes"]["deep_nesting"];
        EXPECT(deep["generated"].asInt() >= 1 && deep["accepted"].asInt() == 0,
               t["name"].asString() + " " + t["path"].asString() + ": deeply nested input given and never run");
    }
    if (g_failures) return 1;
    std::printf("r6_schema_fuzz_check: OK depth, bound %d, %d tool paths\n", bound, static_cast<int>(r["tools"].size()));
    return 0;
}

int modeOracle(const fs::path& file) {
    auto doc = Json::parse(readFile(file));
    EXPECT(doc.ok(), "the self-test document parses: " + (doc.ok() ? std::string() : doc.error().code + " " + doc.error().message));
    if (!doc.ok()) return 1;
    const Json r = st::oracleSelfTest(doc.value());
    EXPECT(r["total"].asInt() >= 50, "at least 50 hand-labelled cases");
    EXPECT(r["passed"].asInt() == r["total"].asInt(), "every label matches: " + r["failures"].dump().substr(0, 800));
    // A flipped label is caught.
    Json flipped = doc.value();
    Json& first = flipped.mutObject()["cases"].mutArray()[0];
    first["valid"] = Json(!first["valid"].asBool());
    const Json f = st::oracleSelfTest(flipped);
    EXPECT(f["failures"].size() == 1 && f["failures"].asArray()[0]["id"].asString() == first["id"].asString(), "a flipped label fails");
    // Every keyword the shipped schemas use has a case.
    std::set<std::string> ids;
    for (const auto& c : doc.value()["cases"].asArray()) ids.insert(c["id"].asString().substr(0, c["id"].asString().find('.')));
    for (const char* k : {"type", "enum", "minimum", "maximum", "min_length", "max_length", "pattern", "items", "min_items", "max_items",
                          "required", "properties", "additional", "text"})
        EXPECT(ids.count(k), std::string("cases for ") + k);
    if (g_failures) return 1;
    std::printf("r6_schema_fuzz_check: OK oracle_selftest (%lld cases)\n", static_cast<long long>(r["total"].asInt()));
    return 0;
}

std::string quoteArg(const std::string& s) { return "\"" + s + "\""; }

int run(const std::string& line) {
#ifdef _WIN32
    return std::system(("\"" + line + "\"").c_str());
#else
    const int rc = std::system(line.c_str());
    return WEXITSTATUS(rc);
#endif
}

int modeCli(const std::string& wsExe, const fs::path& golden, const fs::path& work) {
    const fs::path outFile = work / "fuzz.json";
#ifdef _WIN32
    const std::string null = "NUL";
#else
    const std::string null = "/dev/null";
#endif
    const int rc = run(quoteArg(wsExe) + " studio toolsafety fuzz --tools " + kSubset + " --per-tool 20 --seed 20261203 --json > " +
                       quoteArg(outFile.string()) + " 2>" + null);
    EXPECT(rc == 0, "midigenesis_ws exits 0, got " + std::to_string(rc));
    auto env = Json::parse(readFile(outFile));
    EXPECT(env.ok() && env.value()["ok"].asBool(), "an ok envelope");
    const Json result = env.ok() ? env.value()["result"] : Json();
    EXPECT(result["outcome"].asString() == "pass", "outcome pass");
    auto g = Json::parse(readFile(golden));
    EXPECT(g.ok() && g.value().dump() == result.dump(), "the report equals the committed golden " + golden.generic_string());
    EXPECT(result.dump() == st::runSchemaFuzz(subsetOptions()).dump(), "the host report equals the in-process report");
    EXPECT(run(quoteArg(wsExe) + " studio toolsafety fuzz --tools nosuch.tool --json > " + null + " 2>" + null) == 2, "an unknown tool exits 2");
    EXPECT(run(quoteArg(wsExe) + " studio toolsafety fuzz --per-tool 0 --json > " + null + " 2>" + null) == 2, "--per-tool 0 exits 2");
    EXPECT(run(quoteArg(wsExe) + " studio toolsafety fuzz --per-tool 1001 --json > " + null + " 2>" + null) == 2, "--per-tool 1001 exits 2");
    if (g_failures) return 1;
    std::printf("r6_schema_fuzz_check: OK cli\n");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_schema_fuzz_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    try {
        if (mode == "fuzz" && argc == 2) return modeFuzz();
        if (mode == "depth" && argc == 2) return modeDepth();
        if (mode == "oracle_selftest" && argc == 3) return modeOracle(argv[2]);
        if (mode == "cli" && argc == 5) {
            std::error_code ec;
            fs::create_directories(argv[4], ec);
            return modeCli(argv[2], argv[3], argv[4]);
        }
        if (mode == "write-golden" && argc == 3) {
            std::ofstream o(argv[2], std::ios::binary);
            o << st::runSchemaFuzz(subsetOptions()).dump() << "\n";
            std::printf("r6_schema_fuzz_check: OK write-golden\n");
            return 0;
        }
    } catch (const std::exception& e) {
        std::printf("FAIL exception: %s\n", e.what());
        return 1;
    }
    std::printf("usage: r6_schema_fuzz_check fuzz | depth | oracle_selftest <file> | cli <midigenesis_ws> <golden> <work> | write-golden <golden>\n");
    return 2;
}
