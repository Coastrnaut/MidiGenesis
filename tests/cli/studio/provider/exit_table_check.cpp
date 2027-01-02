// MG-3304 (full-review residual near MG-685): the whole exit-code table of the studio provider, consent and budget
// commands, Qt-free and in process. Offline: only the in-process mock provider; 0 USD; consent only with --i-agree.
//   studio_provider_exit_table_check contract                                  core.studio_provider_exit_table_contract
//   studio_provider_exit_table_check runs <fixtures dir> <scratch dir>         core.studio_provider_exit_table_runs
//   studio_provider_exit_table_check census <src/cli/studio/studio_provider.cpp> core.studio_provider_exit_table_census
// Prints "studio_provider_exit_table_check: OK <mode>" on success.
#include "mg_test_main.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <functional>
#include <map>
#include <memory>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"
#include "studio_core.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CHECK_MSG(x, msg) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s [%s] (%s:%d)\n", #x, std::string(msg).c_str(), __FILE__, __LINE__); return 1; } } while (0)

namespace fs = std::filesystem;
using mg::Json;
namespace st = mg::studio;

namespace {

// The error codes of specs/685-mg-685-provider-consent-and-budget-commands-offline-def/contracts/studio-provider.md
// (gated, read only) with the exits it gives them.
struct ContractRow {
    const char* code;
    int exit;
};
const std::vector<ContractRow>& contractRows() {
    static const std::vector<ContractRow> rows = {
        {"studio.usage.provider_class", 2}, {"studio.usage.provider", 2}, {"studio.usage.params", 2},
        {"studio.usage.scope", 2}, {"studio.usage.limits", 2},
        {"studio.io.provider_file", 3}, {"studio.io.audit_encrypted", 3},
        {"studio.parse.provider_file", 4},
        {"studio.provider.unavailable_in_cli", 7}, {"studio.output.exists", 7}, {"studio.host.no_persistent_store", 7},
        {"ws.service.exists", 7},
        {"studio.consent.required", 8},
        {"studio.budget.no_session", 9}, {"studio.budget.exhausted", 9},
        {"studio.provider.timeout", 10}, {"studio.provider.refusal", 10}, {"studio.provider.malformed_reply", 10},
        {"studio.provider.uncertain_delivery", 10}, {"studio.provider.rate_limited", 10}, {"studio.provider.server_error", 10},
        {"studio.provider.overloaded", 10}, {"studio.provider.malformed_response", 10}, {"studio.provider.replay_diverged", 10},
        {"studio.provider.replay_exhausted", 10}, {"studio.provider.replay_no_transcript", 10},
        {"studio.provider.replay_truncated_audit", 10},
    };
    return rows;
}

// The oracle: every contract row whose mapped exit differs.
std::vector<std::string> contractDefects(const std::function<int(std::string_view)>& map) {
    std::vector<std::string> out;
    for (const auto& r : contractRows()) {
        const int got = map(r.code);
        if (got != r.exit) out.push_back(std::string(r.code) + " " + std::to_string(r.exit) + " -> " + std::to_string(got));
    }
    return out;
}

int modeContract() {
    const auto real = contractDefects([](std::string_view c) { return st::exitCodeFor(c); });
    for (const auto& d : real) std::fprintf(stderr, "defect: %s\n", d.c_str());
    CHECK(real.empty());
    for (const auto& r : contractRows()) CHECK_MSG(st::inExitTable(r.exit), r.code);
    const auto planted = contractDefects([](std::string_view c) { return c == "studio.consent.required" ? 7 : st::exitCodeFor(c); });
    CHECK(planted.size() == 1 && planted[0] == "studio.consent.required 8 -> 7");
    std::printf("planted caught: %s\n", planted[0].c_str());
    return 0;
}

// ---------------- runs ----------------
struct RunOut {
    int code = -1;
    std::string out, err;
    Json env;
    std::string errCode() const { return env["error"]["code"].isString() ? env["error"]["code"].asString() : std::string(); }
};

struct Projects {
    std::map<std::string, std::shared_ptr<mg::ws::MemoryWorkspaceStore>> stores;
};

st::Host testHost(const std::shared_ptr<Projects>& projects) {
    st::Host h;
    h.program = "studio_provider_exit_table_check";
    h.openProject = [projects](const std::string& dir, bool, bool) -> mg::Result<st::ProjectAccess> {
        auto& s = projects->stores[dir];
        if (!s) {
            s = std::make_shared<mg::ws::MemoryWorkspaceStore>();
            auto created = mg::ws::WorkspaceService::create(*s, "exit table check");
            if (!created.ok()) return created.error();
        }
        st::ProjectAccess a;
        a.store = s;
        return a;
    };
    return h;
}

RunOut runStudio(std::vector<std::string> args, const st::Host& host) {
    std::ostringstream out, err;
    std::istringstream in;
    RunOut r;
    args.insert(args.begin(), "studio");
    args.push_back("--json");
    r.code = st::run(args, host, out, err, in);
    r.out = out.str();
    r.err = err.str();
    auto j = Json::parse(r.out);
    if (j.ok()) r.env = j.value();
    return r;
}

int modeRuns(const fs::path& fx, const fs::path& work) {
    std::error_code ec;
    fs::remove_all(work, ec);
    fs::create_directories(work);
    {
        std::ofstream o(work / "not_a_script.mock.json", std::ios::binary);
        o << R"({"not":"a mock script"})";
    }
    st::Registry reg;
    st::addProviderCommands(reg);
    auto projects = std::make_shared<Projects>();
    const st::Host host = testHost(projects);
    const std::string ok = "mock:" + (fx / "ok.mock.json").generic_string();
    const std::string timeout = "mock:" + (fx / "timeout.mock.json").generic_string();
    std::set<int> reached;

    struct Case {
        std::string name, command;
        std::vector<std::string> args;
        int exit;
        std::string code;
    };
    // Setup steps (not counted as cases) run between cases through `step`.
    const auto step = [&](std::vector<std::string> a) { return runStudio(std::move(a), host); };
    const auto check = [&](const Case& c) -> int {
        const RunOut r = runStudio(c.args, host);
        const std::string code = r.errCode();
        std::printf("run %s: exit %d code %s\n", c.name.c_str(), r.code, code.empty() ? "-" : code.c_str());
        CHECK_MSG(r.code == c.exit, c.name + ": " + r.out.substr(0, 400) + r.err.substr(0, 200));
        CHECK_MSG(code == c.code, c.name + ": code " + code);
        CHECK_MSG(r.code == (code.empty() ? 0 : st::exitCodeFor(code)), c.name + ": exit differs from the mapping");
        CHECK_MSG(r.code != 5 && r.code != 6, c.name);
        const st::CommandRow* row = reg.find(c.command);
        CHECK_MSG(row != nullptr, c.command);
        bool declared = false;
        for (int e : row->exitCodes) declared = declared || e == r.code;
        CHECK_MSG(declared, c.name + ": exit not declared by " + c.command);
        reached.insert(r.code);
        return 0;
    };

    int rc = 0;
    rc |= check({"list", "provider list", {"provider", "list"}, 0, ""});
    rc |= check({"show_unknown_class", "provider show", {"provider", "show", "nosuch"}, 2, "studio.usage.provider_class"});
    rc |= check({"select_missing_file", "provider select",
                 {"provider", "select", "--project", "p1", "--provider", "mock:" + (work / "none.mock.json").generic_string()}, 3,
                 "studio.io.provider_file"});
    rc |= check({"select_not_a_script", "provider select",
                 {"provider", "select", "--project", "p1", "--provider", "mock:" + (work / "not_a_script.mock.json").generic_string()}, 4,
                 "studio.parse.provider_file"});
    rc |= check({"select_cloud", "provider select", {"provider", "select", "--project", "p1", "--provider", "claude:fake-model"}, 7,
                 "studio.provider.unavailable_in_cli"});
    if (rc) return rc;
    {   // MG-4870: the file of --provider is read, so the run file never replaces it
        const fs::path calls = work / "calls.mock.json";
        fs::copy_file(fx / "ok.mock.json", calls, ec);
        CHECK(!ec);
        const auto size = fs::file_size(calls, ec);
        rc |= check({"send_over_its_provider_file", "provider send",
                     {"provider", "send", "--project", "p1", "--prompt", "hi", "--provider", "mock:" + calls.generic_string(), "--out", calls.generic_string(), "--overwrite"}, 2,
                     "studio.usage.output_is_input"});
        CHECK(fs::file_size(calls, ec) == size && !ec);
        if (rc) return rc;
    }
    // No consent was recorded by anything above (consent only with --i-agree).
    {
        auto show = step({"consent", "show", "--project", "p1"});
        CHECK(show.code == 0);
        for (const auto& c : show.env["result"]["consents"].asArray()) CHECK(!c["recorded"].asBool());
    }
    rc |= check({"send_without_consent", "provider send", {"provider", "send", "--project", "p1", "--prompt", "hi", "--provider", ok}, 8,
                 "studio.consent.required"});
    CHECK(step({"consent", "record", "--project", "p1", "--scope", "mock", "--i-agree"}).code == 0);
    rc |= check({"send_without_budget", "provider send", {"provider", "send", "--project", "p1", "--prompt", "hi", "--provider", ok}, 9,
                 "studio.budget.no_session"});
    CHECK(step({"budget", "set", "--project", "p1", "--session", "studio", "--max-requests", "1"}).code == 0);
    rc |= check({"budget_set_again", "budget set", {"budget", "set", "--project", "p1", "--session", "studio", "--max-requests", "5"}, 7,
                 "ws.service.exists"});
    rc |= check({"send_ok", "provider send", {"provider", "send", "--project", "p1", "--prompt", "hi", "--provider", ok}, 0, ""});
    rc |= check({"send_exhausted", "provider send", {"provider", "send", "--project", "p1", "--prompt", "hi", "--provider", ok}, 9,
                 "studio.budget.exhausted"});
    if (rc) return rc;
    // A second project for the provider failure (its own consent and budget session).
    CHECK(step({"consent", "record", "--project", "p2", "--scope", "mock", "--i-agree"}).code == 0);
    CHECK(step({"budget", "set", "--project", "p2", "--session", "studio", "--max-requests", "5"}).code == 0);
    rc |= check({"send_timeout", "provider send", {"provider", "send", "--project", "p2", "--prompt", "hi", "--provider", timeout}, 10,
                 "studio.provider.timeout"});
    if (rc) return rc;
    std::string line;
    for (int e : reached) line += " " + std::to_string(e);
    std::printf("exits reached:%s\n", line.c_str());
    CHECK((reached == std::set<int>{0, 2, 3, 4, 7, 8, 9, 10}));
    fs::remove_all(work, ec);
    return 0;
}

// ---------------- census ----------------
int modeCensus(const fs::path& source) {
    std::ifstream in(source, std::ios::binary);
    CHECK_MSG(in.good(), source.generic_string());
    std::stringstream ss;
    ss << in.rdbuf();
    const std::string text = ss.str();
    std::map<std::string, int> exact;
    std::vector<std::pair<std::string, int>> families;  // "studio.provider." for "studio.provider.*"
    for (const auto& r : st::studioErrorCodes()) {
        std::string c(r.code);
        if (c.size() > 2 && c.compare(c.size() - 2, 2, ".*") == 0) families.push_back({c.substr(0, c.size() - 1), r.exit});
        else exact[c] = r.exit;
    }
    const auto covered = [&](const std::string& lit) {
        for (const auto& [prefix, exit] : families)
            if (lit.compare(0, prefix.size(), prefix) == 0) return true;
        return false;
    };
    int found = 0;
    std::vector<std::string> defects;
    std::size_t pos = 0;
    while ((pos = text.find('"', pos)) != std::string::npos) {
        const std::size_t end = text.find('"', pos + 1);
        if (end == std::string::npos) break;
        const std::string lit = text.substr(pos + 1, end - pos - 1);
        pos = end + 1;
        bool ours = false;
        for (const char* p : {"studio.consent.", "studio.budget.", "studio.provider."}) ours = ours || lit.rfind(p, 0) == 0;
        if (!ours || lit.find(' ') != std::string::npos) continue;
        ++found;
        const bool prefix = lit.back() == '.' || lit.back() == '_';
        if (prefix ? covered(lit) : (exact.count(lit) || covered(lit))) continue;
        defects.push_back(lit);
    }
    for (const auto& d : defects) std::fprintf(stderr, "defect: undocumented %s\n", d.c_str());
    std::printf("census: %d literals, %zu undocumented\n", found, defects.size());
    CHECK(found >= 5);
    CHECK(defects.empty());
    // The same oracle reports a planted undocumented code outside every family.
    CHECK(!exact.count("studio.consentx.planted") && !covered("studio.consentx.planted"));
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(studio_provider_exit_table_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    int rc = 2;
    if (mode == "contract") rc = modeContract();
    else if (mode == "runs" && argc > 3) rc = modeRuns(argv[2], argv[3]);
    else if (mode == "census" && argc > 2) rc = modeCensus(argv[2]);
    else std::fprintf(stderr, "usage: studio_provider_exit_table_check contract | runs <fixtures> <scratch> | census <source>\n");
    if (rc == 0) std::printf("studio_provider_exit_table_check: OK %s\n", mode.c_str());
    return rc;
}
