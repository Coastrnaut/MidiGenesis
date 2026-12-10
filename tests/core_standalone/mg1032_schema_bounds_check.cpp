// MG-1032 core.mg1032_schema_bounds (Qt-free, every preset): the bounds on the retained JSON-schema `pattern` regex
// (FR-007): pattern length, back-references, repeated groups without a required atom, value length and the cache cap;
// every pattern of the shipped MGL schema and of any JSON schema under resources/ is accepted. argv[1]: source root.
#include "mg_test_main.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <functional>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/mgl/schema.h"

namespace fs = std::filesystem;

namespace {

int failures = 0;
void check(bool ok, const std::string& what) {
    if (ok) return;
    ++failures;
    std::fprintf(stderr, "FAIL %s\n", what.c_str());
}

std::vector<mg::mgl::Diagnostic> run(const std::string& pattern, const std::string& value) {
    mg::JsonObject o;
    o["type"] = mg::Json("string");
    o["pattern"] = mg::Json(pattern);
    return mg::mgl::validateJsonSchema(mg::Json(std::move(o)), mg::Json(value));
}

std::string codes(const std::vector<mg::mgl::Diagnostic>& ds) {
    std::string s;
    for (const auto& d : ds) s += (s.empty() ? "" : ",") + d.code;
    return s;
}

void expectCodes(const std::string& name, const std::string& pattern, const std::string& value, const std::string& want) {
    const auto got = codes(run(pattern, value));
    check(got == want, name + ": got '" + got + "', want '" + want + "'");
}

void collectPatterns(const mg::Json& j, std::vector<std::string>& out) {
    if (j.isObject()) {
        for (const auto& [k, v] : j.asObject()) {
            if (k == "pattern" && v.isString()) out.push_back(v.asString());
            collectPatterns(v, out);
        }
    } else if (j.isArray()) {
        for (const auto& v : j.asArray()) collectPatterns(v, out);
    }
}

}  // namespace

MG_TEST_MAIN_ARGS(mg1032_schema_bounds_check, int argc, char** argv) {
    // Length: 256 accepted, 257 refused.
    expectCodes("256-byte pattern", std::string(256, 'a'), std::string(256, 'a'), "");
    expectCodes("257-byte pattern", std::string(257, 'a'), "a", "mgl.jsonschema.unsupported");
    {
        const auto d = run(std::string(257, 'a'), "a");
        check(!d.empty() && d[0].message.find("longer than 256") != std::string::npos, "length message");
    }
    // Back-references and repeated groups without a required atom: refused and never run.
    for (const std::string p : {"(a)\1", "(?<n>a)\k<n>", "(a+)+", "(a*)*b", "(a*b+)*", "(.*)*", "(a+){2,}", "x(?:[0-9]+)+y",
                                "((a+))*", "(a|b*)+", "^(a+|b)*$"}) {
        expectCodes("refused " + p, p, "aaaa", "mgl.jsonschema.unsupported");
        const auto d = run(p, "aaaa");
        check(!d.empty() && d[0].message == "pattern may take unbounded time", "risk message " + p);
    }
    // Accepted: a required atom in the group, bounded repetition, escapes and classes that only look like groups.
    struct Ok {
        std::string pattern, value, want;
    };
    const std::vector<Ok> accepted = {
        {"^[0-9]+(,[0-9]+)*$", "1,22,333", ""},
        {"^[0-9]+(,[0-9]+)*$", "1,,2", "mgl.jsonschema.pattern"},
        {"(ab?)+", "abab", ""},
        {"(a+){2}", "aa", ""},
        {"(a+){2,3}", "aaa", ""},
        {"(a+)?", "", ""},
        {"\(a+\)+", "(a)))", ""},
        {"[(+]+", "((", ""},
        {"(?:x[0-9]*)+", "x1x2", ""},
        {"a{2,}", "aaa", ""},
        {"\\1", "\1", ""},
        {"[\1]", "\x01", ""},
        {"(?=a)a+", "aa", ""},
    };
    for (const auto& a : accepted) expectCodes("accepted " + a.pattern, a.pattern, a.value, a.want);
    // Value bound: 4,096 bytes checked, 4,097 refused without running the pattern.
    expectCodes("4096-byte value", "^a+$", std::string(4096, 'a'), "");
    expectCodes("4096-byte value no match", "^b+$", std::string(4096, 'a'), "mgl.jsonschema.pattern");
    expectCodes("4097-byte value", "^a+$", std::string(4097, 'a'), "mgl.jsonschema.pattern_bound");
    // Cache cap: more than 64 distinct patterns in a row.
    for (int i = 0; i < 200; ++i) expectCodes("cache " + std::to_string(i), "^v" + std::to_string(i) + "$", "v" + std::to_string(i), "");
    check(mg::mgl::schemaPatternCacheSize() <= 64, "cache holds at most 64 patterns (" + std::to_string(mg::mgl::schemaPatternCacheSize()) + ")");
    check(mg::mgl::schemaPatternCacheSize() > 0, "cache in use");
    // Shipped schemas: the MGL schema and every JSON file under resources/ holding a pattern keyword.
    std::vector<std::string> shipped;
    collectPatterns(mg::mgl::mglJsonSchema(), shipped);
    const int mglPatterns = static_cast<int>(shipped.size());
    if (argc > 1) {
        const fs::path resources = fs::path(argv[1]) / "resources";
        std::error_code ec;
        for (fs::recursive_directory_iterator it(resources, ec), end; !ec && it != end; it.increment(ec)) {
            if (!it->is_regular_file() || it->path().extension() != ".json") continue;
            std::ifstream in(it->path(), std::ios::binary);
            std::stringstream ss;
            ss << in.rdbuf();
            const auto j = mg::Json::parse(ss.str());
            if (j.ok()) collectPatterns(j.value(), shipped);
        }
    } else {
        check(false, "source root argument");
    }
    check(mglPatterns >= 5, "MGL schema patterns found");
    for (const auto& p : shipped) {
        const auto d = run(p, "");
        for (const auto& x : d) check(x.code != "mgl.jsonschema.unsupported", "shipped pattern accepted: " + p + " (" + x.message + ")");
    }
    std::printf("mg1032_schema_bounds: %d shipped patterns checked (%d from the MGL schema)\n", static_cast<int>(shipped.size()), mglPatterns);
    if (failures) {
        std::fprintf(stderr, "mg1032_schema_bounds_check: %d failures\n", failures);
        return 1;
    }
    std::puts("mg1032_schema_bounds_check: OK");
    return 0;
}
