// MG-834 (R6-258): cli.r6_compose_rounds_run (RP-178 F5-09). `midigenesis_ws compose --rounds N` runs its critique and
// revision rounds on the default song and never stops silently: `--rounds 2 --seed 7` gives a review stage with at least
// one evaluated round, a kept revision on its own draft branch and rounds_run >= 1; every run with rounds reports the
// stop, its detail and the rounds run in JSON and text; `--rounds 0` adds no review stage. Main stays unchanged and the
// exit codes are the existing ones. Runs the real CLI (offline variant, no provider) in fresh temporary workspaces.
// Usage: r6_compose_rounds_run_check <midigenesis_ws> <work dir>. Qt-free program, no network, 0 USD.
#include "mg_test_main.h"

#include <cstdio>
#ifndef _WIN32
#include <sys/wait.h>
#endif
#include <filesystem>
#include <string>

#include "midigenesis/core/json.h"

using namespace mg;
namespace fs = std::filesystem;

#define CR_CHECK(x) do { if (!(x)) { std::printf("r6_compose_rounds_run_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {

struct Run {
    int exit = -1;
    std::string out;
};

std::string quoted(const std::string& s) { return "\"" + s + "\""; }

Run run(const std::string& command) {
    Run r;
#ifdef _WIN32
    // cmd /c strips the outer quotes of a command line that starts with a quote; wrap the whole line once more.
    FILE* p = _popen(("\"" + command + " 2>&1\"").c_str(), "r");
#else
    FILE* p = popen((command + " 2>&1").c_str(), "r");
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

const Json* reviewStage(const Json& report) {
    const Json& stages = report["stages"];
    if (!stages.isArray()) return nullptr;
    for (const auto& s : stages.asArray())
        if (s["name"].asString() == "review") return &s;
    return nullptr;
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_compose_rounds_run_check, int argc, char** argv) {
    if (argc < 3) {
        std::printf("r6_compose_rounds_run_check: FAIL usage: <midigenesis_ws> <work dir>\n");
        return 2;
    }
    const std::string ws = argv[1];
    const fs::path work = argv[2];
    std::error_code ec;
    fs::remove_all(work, ec);
    fs::create_directories(work, ec);
    auto fresh = [&](const std::string& name) -> std::string {
        const std::string dir = (work / name).generic_string();
        const Run c = run(quoted(ws) + " create " + quoted(dir) + " --title R6-258");
        return c.exit == 0 ? dir : std::string();
    };

    // (1) the default song with --rounds 2 --seed 7: at least one round runs and a kept revision is a draft branch.
    {
        const std::string dir = fresh("seed7");
        CR_CHECK(!dir.empty());
        const Run r = run(quoted(ws) + " compose " + quoted(dir) + " --rounds 2 --seed 7 --json");
        std::printf("compose --rounds 2 --seed 7: exit %d\n", r.exit);
        CR_CHECK(r.exit == 0);
        auto j = Json::parse(r.out);
        CR_CHECK(j.ok());
        const Json& rep = j.value()["report"];
        const Json* rv = reviewStage(rep);
        CR_CHECK(rv);
        std::printf("  review jobs %lld merged %lld draft %s; stop %s; rounds_run %lld; detail %s\n", static_cast<long long>((*rv)["jobs"].asInt()),
                    static_cast<long long>((*rv)["merged"].asInt()), (*rv)["draft_branch"].asString().c_str(), rep["critique_stop"].asString().c_str(),
                    static_cast<long long>(rep["rounds_run"].asInt(-1)), rep["critique_detail"].asString().c_str());
        CR_CHECK((*rv)["jobs"].asInt() >= 1);
        CR_CHECK((*rv)["merged"].asInt() >= 1);
        CR_CHECK(!(*rv)["draft_branch"].asString().empty());
        CR_CHECK(rep.contains("rounds_run") && rep["rounds_run"].asInt(-1) >= 1);
        CR_CHECK(!rep["critique_stop"].asString().empty());
        CR_CHECK(rep.contains("critique_detail") && !rep["critique_detail"].asString().empty());
        CR_CHECK(j.value()["main_unchanged"].asBool());
        CR_CHECK(j.value()["proposal"]["branch"].asString() == (*rv)["draft_branch"].asString());
    }
    // (2) the same request in text: the stop, "<rounds run> of 2 rounds ran" and the detail are printed.
    {
        const std::string dir = fresh("seed7text");
        CR_CHECK(!dir.empty());
        const Run r = run(quoted(ws) + " compose " + quoted(dir) + " --rounds 2 --seed 7");
        CR_CHECK(r.exit == 0);
        CR_CHECK(r.out.find("critique stop: ") != std::string::npos);
        CR_CHECK(r.out.find(" of 2 rounds ran") != std::string::npos);
        CR_CHECK(r.out.find("0 of 2 rounds ran") == std::string::npos);
    }
    // (3) a preset whose rounds stop: the stop reason, detail and rounds run are reported, never silently.
    {
        const std::string dir = fresh("pop1");
        CR_CHECK(!dir.empty());
        const Run r = run(quoted(ws) + " compose " + quoted(dir) + " --rounds 3 --seed 1 --preset pop --json");
        std::printf("compose --rounds 3 --seed 1 --preset pop: exit %d\n", r.exit);
        CR_CHECK(r.exit == 0);
        auto j = Json::parse(r.out);
        CR_CHECK(j.ok());
        const Json& rep = j.value()["report"];
        const std::string stop = rep["critique_stop"].asString();
        const std::string detail = rep["critique_detail"].asString();
        std::printf("  stop %s; rounds_run %lld; detail %s\n", stop.c_str(), static_cast<long long>(rep["rounds_run"].asInt(-1)), detail.c_str());
        CR_CHECK(!stop.empty() && !detail.empty());
        CR_CHECK(rep.contains("rounds_run") && rep["rounds_run"].asInt(-1) >= 0);
        if (stop == "no_candidate") {
            CR_CHECK(detail.find("orch.revision.infeasible") != std::string::npos);
            CR_CHECK(detail.find("findings left") != std::string::npos);
        }
        const Run t = run(quoted(ws) + " compose " + quoted(fresh("pop1text")) + " --rounds 3 --seed 1 --preset pop");
        CR_CHECK(t.exit == 0);
        CR_CHECK(t.out.find(" of 3 rounds ran") != std::string::npos);
        CR_CHECK(t.out.find(detail.substr(0, 24)) != std::string::npos);
    }
    // (4) --rounds 0: no review stage, no critique stop (unchanged).
    {
        const std::string dir = fresh("zero");
        CR_CHECK(!dir.empty());
        const Run r = run(quoted(ws) + " compose " + quoted(dir) + " --rounds 0 --seed 7 --json");
        CR_CHECK(r.exit == 0);
        auto j = Json::parse(r.out);
        CR_CHECK(j.ok());
        CR_CHECK(reviewStage(j.value()["report"]) == nullptr);
        CR_CHECK(j.value()["report"]["critique_stop"].asString().empty());
        const Run t = run(quoted(ws) + " compose " + quoted(fresh("zerotext")) + " --rounds 0 --seed 7");
        CR_CHECK(t.exit == 0 && t.out.find("critique stop: none") != std::string::npos);
    }
    std::printf("r6_compose_rounds_run_check: OK\n");
    return 0;
}
