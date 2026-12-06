// MG-719 (R6-151): governance.r6_bench_report_schema. The published mg.bench.v1 schema is inside the MCP schema subset,
// the committed smoke report (tests/r6/bench/smoke-report.json, a Release smoke run) validates against it and the extra
// rules (bench_rules.h), and each failure the feature must catch is caught on a doctored copy: a missing stage, missing
// host metadata, a single-iteration timing, a Debug build labelled comparable, a personal path. Deterministic, offline.
// Usage: r6_bench_report_schema_check <bench-report.schema.json> <smoke-report.json>.
#include "mg_test_main.h"

#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>

#include "bench_rules.h"

using namespace mg;

#define BS_CHECK(x) do { if (!(x)) { std::printf("r6_bench_report_schema_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {

Json readJson(const char* path) {
    std::ifstream in(path, std::ios::binary);
    std::stringstream ss;
    ss << in.rdbuf();
    auto j = Json::parse(ss.str());
    return j.ok() ? j.value() : Json();
}

bool caught(const char* what, const Json& schema, const Json& doctored) {
    const auto issues = benchrules::reportIssues(schema, doctored);
    std::printf("doctored %-22s -> %zu issue(s)%s%s\n", what, issues.size(), issues.empty() ? "" : ": ",
                issues.empty() ? "" : issues.front().c_str());
    return !issues.empty();
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_bench_report_schema_check, int argc, char** argv) {
    BS_CHECK(argc == 3);
    const Json schema = readJson(argv[1]);
    const Json report = readJson(argv[2]);
    BS_CHECK(schema.isObject());
    BS_CHECK(report.isObject());
    mcp::SchemaRules rules;
    rules.requireBounds = false;
    const auto schemaIssues = mcp::checkSchema(schema, rules);
    for (const auto& i : schemaIssues) std::printf("schema subset issue %s: %s\n", i.path.c_str(), i.message.c_str());
    BS_CHECK(schemaIssues.empty());

    const auto issues = benchrules::reportIssues(schema, report);
    for (const auto& i : issues) std::printf("committed report issue: %s\n", i.c_str());
    BS_CHECK(issues.empty());
    BS_CHECK(report["grid"].asString() == "smoke");
    BS_CHECK(report["cells"].size() == 4);
    BS_CHECK(report["engines"].size() > 0);
    std::printf("committed smoke report: %zu cells x %zu stages, %zu engines, build %s, comparable %s\n", report["cells"].size(),
                benchrules::stages().size(), report["engines"].size(), report["build"]["build_type"].asString().c_str(),
                report["comparable"].asBool() ? "true" : "false");

    {
        Json d = report;
        Json cell = d["cells"].asArray()[0];
        Json st = Json::object();
        for (const auto& [k, v] : cell["stages"].asObject())
            if (k != "critic") st[k] = v;
        cell["stages"] = st;
        Json cells = Json::array();
        cells.push(cell);
        for (std::size_t i = 1; i < d["cells"].size(); ++i) cells.push(d["cells"].asArray()[i]);
        d["cells"] = cells;
        BS_CHECK(caught("missing stage", schema, d));
    }
    {
        Json d = Json::object();
        for (const auto& [k, v] : report.asObject())
            if (k != "host") d[k] = v;
        BS_CHECK(caught("missing host metadata", schema, d));
    }
    {
        Json d = report;
        Json cell = d["cells"].asArray()[1];
        Json st = cell["stages"];
        Json t = st["export_smf"];
        t["samples"] = Json(static_cast<std::int64_t>(1));
        st["export_smf"] = t;
        cell["stages"] = st;
        Json cells = Json::array();
        for (std::size_t i = 0; i < d["cells"].size(); ++i) cells.push(i == 1 ? cell : d["cells"].asArray()[i]);
        d["cells"] = cells;
        BS_CHECK(caught("single iteration", schema, d));
    }
    {
        Json d = report;
        Json b = d["build"];
        b["build_type"] = "Debug";
        d["build"] = b;
        d["comparable"] = true;
        BS_CHECK(caught("Debug comparable", schema, d));
    }
    {
        Json d = report;
        Json h = d["host"];
        h["os"] = "C:\\Users\\someone\\bench";
        d["host"] = h;
        BS_CHECK(caught("personal path", schema, d));
    }
    // A failed stage (US1/AC2): reported with its error code, outcome stage_failed and the stage named, is valid; the
    // same failure under outcome ok is caught.
    {
        Json d = report;
        Json cell = d["cells"].asArray()[0];
        Json st = cell["stages"];
        Json t = st["critic"];
        t["ok"] = false;
        t["samples"] = Json(static_cast<std::int64_t>(0));
        t["error"] = "bench.stage.exception";
        st["critic"] = t;
        cell["stages"] = st;
        Json cells = Json::array();
        for (std::size_t i = 0; i < d["cells"].size(); ++i) cells.push(i == 0 ? cell : d["cells"].asArray()[i]);
        d["cells"] = cells;
        BS_CHECK(caught("failure under ok", schema, d));
        d["outcome"] = "stage_failed";
        Json failed = Json::array();
        failed.push(std::to_string(cell["bars"].asInt()) + "x" + std::to_string(cell["tracks"].asInt()) + "/critic");
        d["failed_stages"] = failed;
        const auto issues2 = benchrules::reportIssues(schema, d);
        for (const auto& i : issues2) std::printf("stage_failed report issue: %s\n", i.c_str());
        BS_CHECK(issues2.empty());
        std::printf("a reported stage failure (outcome stage_failed, stage named) is valid\n");
    }
    std::printf("r6_bench_report_schema_check: OK\n");
    return 0;
}
