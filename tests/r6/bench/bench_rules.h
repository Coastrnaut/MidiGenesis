#pragma once
// MG-719 (R6-151): the mg.bench.v1 report rules shared by governance.r6_bench_report_schema and cli.r6_bench_smoke:
// the published JSON Schema (docs/lab/engineering/rounds/round6/bench/bench-report.schema.json, checked with the MCP
// schema-subset validator) plus the rules a schema cannot state: every ok timing has samples >= 2 and equal to the
// report's iterations, a non-Release build is labelled comparable=false with a warning, and no string holds a path.
#include <regex>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/mcp/schema_validator.h"

namespace mg::benchrules {

inline const std::vector<std::string>& stages() {
    static const std::vector<std::string> s = {"mgl_compile", "analyze_all", "critic", "export_smf", "export_musicxml", "pipeline"};
    return s;
}

inline void scanPaths(const Json& j, const std::string& at, std::vector<std::string>& out) {
    static const std::regex path(R"([A-Za-z]:[\\/]|\\|/Users/|/home/)");
    if (j.isString()) {
        if (std::regex_search(j.asString(), path)) out.push_back("path-like text at " + at);
    } else if (j.isArray()) {
        for (std::size_t i = 0; i < j.size(); ++i) scanPaths(j.asArray()[i], at + "/" + std::to_string(i), out);
    } else if (j.isObject()) {
        for (const auto& [k, v] : j.asObject()) {
            if (std::regex_search(k, path)) out.push_back("path-like key at " + at);
            scanPaths(v, at + "/" + k, out);
        }
    }
}

inline void checkTiming(const Json& t, std::int64_t iterations, const std::string& at, std::vector<std::string>& out) {
    if (!t["ok"].isBool() || !t["ok"].asBool()) return;
    const std::int64_t n = t["samples"].asInt();
    if (n < 2) out.push_back("single-iteration timing reported as a result at " + at);
    else if (n != iterations) out.push_back("samples differ from iterations at " + at);
}

// Every problem of `report` against `schema` and the extra rules; empty = valid.
inline std::vector<std::string> reportIssues(const Json& schema, const Json& report) {
    std::vector<std::string> out;
    for (const auto& i : mcp::validate(schema, report)) out.push_back("schema " + i.path + ": " + i.message);
    if (!report.isObject()) return out;
    const std::int64_t iterations = report["iterations"].asInt();
    if (report["cells"].isArray())
        for (std::size_t c = 0; c < report["cells"].size(); ++c) {
            const Json& cell = report["cells"].asArray()[c];
            for (const auto& s : stages()) {
                const std::string at = "/cells/" + std::to_string(c) + "/stages/" + s;
                if (!cell["stages"].contains(s)) out.push_back("missing stage at " + at);
                else checkTiming(cell["stages"][s], iterations, at, out);
            }
        }
    if (report["engines"].isArray())
        for (std::size_t e = 0; e < report["engines"].size(); ++e)
            checkTiming(report["engines"].asArray()[e], iterations, "/engines/" + std::to_string(e), out);
    // The outcome names every failed stage: ok only when none failed, stage_failed listing each "<bars>x<tracks>/<stage>".
    std::size_t failedCount = 0;
    if (report["cells"].isArray())
        for (const auto& cell : report["cells"].asArray())
            for (const auto& s : stages()) {
                const Json& t = cell["stages"][s];
                if (t["ok"].isBool() && !t["ok"].asBool()) {
                    ++failedCount;
                    const std::string name = std::to_string(cell["bars"].asInt()) + "x" + std::to_string(cell["tracks"].asInt()) + "/" + s;
                    bool listed = false;
                    if (report["failed_stages"].isArray())
                        for (const auto& f : report["failed_stages"].asArray()) listed = listed || f.asString() == name;
                    if (!listed) out.push_back("failed stage not named in failed_stages: " + name);
                    if (!t.contains("error")) out.push_back("failed stage without an error code: " + name);
                }
            }
    if (failedCount > 0 && report["outcome"].asString() != "stage_failed") out.push_back("outcome is not stage_failed although a stage failed");
    if (!report.contains("host") || !report["host"].isObject()) out.push_back("host metadata missing");
    if (report["build"]["build_type"].asString() != "Release") {
        if (!report["comparable"].isBool() || report["comparable"].asBool())
            out.push_back("a " + report["build"]["build_type"].asString() + " build is not labelled comparable=false");
        if (!report["warnings"].isArray() || report["warnings"].size() == 0) out.push_back("a non-Release build carries no warning");
    }
    scanPaths(report, "", out);
    return out;
}

}  // namespace mg::benchrules
