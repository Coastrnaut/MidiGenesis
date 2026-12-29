// MG-719 (R6-151): cli.r6_bench_smoke. Runs the shipped `midigenesis_ws studio bench run` on the smoke grid (1 warm-up,
// 3 measured iterations, to keep the suite short) three times: two invocations write their reports, the third merges
// them. Each report must carry every stage for every cell, every registered engine, host and build metadata and no
// path (bench_rules.h, the published schema); the third must report invocations = 3 and an invocation-level summary
// for every cell and stage. Refusals: iterations 1 and an unknown grid exit 2, an unreadable merge file exits 3, a merge
// report of another grid exits 5. No timing is asserted (the numbers are printed, not gated). Offline, 0 USD.
// Usage: r6_bench_smoke_check <midigenesis_ws> <bench-report.schema.json> <work folder>.
#include "mg_test_main.h"

#include <cstdio>
#ifndef _WIN32
#include <sys/wait.h>
#endif
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>

#include "bench_rules.h"

using namespace mg;
namespace fs = std::filesystem;

#define SM_CHECK(x) do { if (!(x)) { std::printf("r6_bench_smoke_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {

struct Run {
    int exit = -1;
    std::string out;
};

Run run(const std::string& command) {
    Run r;
#ifdef _WIN32
    FILE* p = _popen(("\"" + command + " 2>nul\"").c_str(), "r");
#else
    FILE* p = popen((command + " 2>/dev/null").c_str(), "r");
#endif
    if (!p) return r;
    char buf[4096];
    while (std::fgets(buf, sizeof buf, p)) r.out += buf;
#ifdef _WIN32
    r.exit = _pclose(p);
#else
    const int waitStatus = pclose(p);  // POSIX wait status: decode the exit code
    r.exit = WIFEXITED(waitStatus) ? WEXITSTATUS(waitStatus) : -1;
#endif
    return r;
}

std::string readFile(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::stringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

void writeFile(const fs::path& p, const std::string& text) {
    std::ofstream out(p, std::ios::binary | std::ios::trunc);
    out << text;
}

std::string ws;
fs::path work;

// Runs one request through `studio --request FILE --json`; returns the exit code and the envelope.
Run request(const std::string& name, const Json& params) {
    Json req = Json::object();
    req["command"] = "bench run";
    req["params"] = params;
    const fs::path file = work / (name + ".request.json");
    writeFile(file, req.dump(2));
    return run("\"" + ws + "\" studio --request \"" + file.string() + "\" --json");
}

Json smokeParams(const std::string& out) {
    Json p = Json::object();
    p["grid"] = "smoke";
    p["warmup"] = Json(static_cast<std::int64_t>(1));
    p["iterations"] = Json(static_cast<std::int64_t>(3));
    if (!out.empty()) {
        p["out"] = (work / out).generic_string();
        p["overwrite"] = true;
    }
    return p;
}

Json resultOf(const Run& r) {
    auto env = Json::parse(r.out);
    return env.ok() ? env.value()["result"] : Json();
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_bench_smoke_check, int argc, char** argv) {
    SM_CHECK(argc == 4);
    ws = argv[1];
    work = fs::path(argv[3]);
    std::error_code ec;
    fs::remove_all(work, ec);
    fs::create_directories(work, ec);
    auto schemaText = Json::parse(readFile(argv[2]));
    SM_CHECK(schemaText.ok());
    const Json schema = schemaText.value();

    // Two invocations writing their reports, then a third merging them.
    for (const char* name : {"inv1", "inv2"}) {
        const Run r = request(name, smokeParams(std::string(name) + ".json"));
        std::printf("%s: exit %d\n", name, r.exit);
        SM_CHECK(r.exit == 0);
        const Json res = resultOf(r);
        SM_CHECK(res["outcome"].asString() == "ok");
        SM_CHECK(res["output"]["written"].asBool());
        auto file = Json::parse(readFile(work / (std::string(name) + ".json")));
        SM_CHECK(file.ok());
        const auto issues = benchrules::reportIssues(schema, file.value());
        for (const auto& i : issues) std::printf("  %s issue: %s\n", name, i.c_str());
        SM_CHECK(issues.empty());
        SM_CHECK(file.value()["cells"].size() == 4);
        SM_CHECK(file.value()["engines"].size() > 0);
        SM_CHECK(file.value()["host"]["logical_processors"].asInt() >= 1);
        SM_CHECK(file.value()["invocation"].asInt() == 1);
    }
    Json p3 = smokeParams("inv3.json");
    Json merge = Json::array();
    merge.push((work / "inv1.json").generic_string());
    merge.push((work / "inv2.json").generic_string());
    p3["merge"] = merge;
    const Run r3 = request("inv3", p3);
    std::printf("inv3 (merge of inv1, inv2): exit %d\n", r3.exit);
    SM_CHECK(r3.exit == 0);
    auto f3 = Json::parse(readFile(work / "inv3.json"));
    SM_CHECK(f3.ok());
    const Json& rep = f3.value();
    const auto issues3 = benchrules::reportIssues(schema, rep);
    for (const auto& i : issues3) std::printf("  inv3 issue: %s\n", i.c_str());
    SM_CHECK(issues3.empty());
    SM_CHECK(rep["invocations"].asInt() == 3);
    SM_CHECK(rep["invocation"].asInt() == 3);
    SM_CHECK(rep["summary"]["cells"].size() == 4);
    SM_CHECK(rep["summary"]["engines"].size() == rep["engines"].size());
    for (const auto& cell : rep["summary"]["cells"].asArray()) {
        std::string line = "  " + std::to_string(cell["bars"].asInt()) + " bars x " + std::to_string(cell["tracks"].asInt()) + " tracks:";
        for (const auto& s : benchrules::stages()) {
            SM_CHECK(cell["stages"][s]["invocations"].asInt() == 3);
            char buf[64];
            std::snprintf(buf, sizeof buf, " %s %.2f ms", s.c_str(), cell["stages"][s]["median_ms"].asDouble());
            line += buf;
        }
        std::printf("%s\n", line.c_str());
    }
    std::printf("build %s (%s), comparable %s, peak working set %lld bytes, %zu engines\n", rep["build"]["build_type"].asString().c_str(),
                rep["build"]["preset"].asString().c_str(), rep["comparable"].asBool() ? "true" : "false",
                static_cast<long long>(rep["peak_working_set_bytes"].asInt()), rep["engines"].size());

    // Refusals before anything is timed.
    {
        Json p = smokeParams("");
        p["iterations"] = Json(static_cast<std::int64_t>(1));
        const Run r = request("one_iteration", p);
        std::printf("iterations 1: exit %d\n", r.exit);
        SM_CHECK(r.exit == 2);
    }
    {
        Json p = smokeParams("");
        p["grid"] = "huge";
        const Run r = request("unknown_grid", p);
        std::printf("unknown grid: exit %d\n", r.exit);
        SM_CHECK(r.exit == 2);
    }
    {
        Json p = smokeParams("");
        Json m = Json::array();
        m.push((work / "no-such-report.json").generic_string());
        p["merge"] = m;
        const Run r = request("missing_merge", p);
        std::printf("unreadable merge file: exit %d\n", r.exit);
        SM_CHECK(r.exit == 3);
    }
    {
        Json other = f3.value();
        other["grid"] = "full";
        writeFile(work / "other-grid.json", other.dump(2));
        Json p = smokeParams("");
        Json m = Json::array();
        m.push((work / "other-grid.json").generic_string());
        p["merge"] = m;
        const Run r = request("other_grid", p);
        std::printf("merge of another grid: exit %d\n", r.exit);
        SM_CHECK(r.exit == 5);
    }
    // FR-006: a report with other iteration counts or from another build is not merged, and the refusal names what differs.
    for (const std::string field : {"iterations", "warmup", "source_commit", "compiler"}) {
        Json other = Json::parse(f3.value().dump()).value();  // a copy of its own, so one case doesn't change the next
        const bool build = field == "source_commit" || field == "compiler";
        if (build) other["build"][field] = "planted";
        else other[field] = Json(static_cast<std::int64_t>(99));
        const std::string file = "other-" + field + ".json";
        writeFile(work / file, other.dump(2));
        Json p = smokeParams("");
        Json m = Json::array();
        m.push((work / file).generic_string());
        p["merge"] = m;
        const Run r = request("other_" + field, p);
        std::printf("merge with another %s: exit %d\n", field.c_str(), r.exit);
        SM_CHECK(r.exit == 5);
        auto env = Json::parse(r.out);
        SM_CHECK(env.ok() && env.value()["error"]["code"].asString() == "studio.validation.bench_merge");
        SM_CHECK(env.value()["error"]["message"].asString().find(build ? "different build (" + field + ")" : "different " + field) != std::string::npos);
    }
    std::printf("r6_bench_smoke_check: OK\n");
    return 0;
}
