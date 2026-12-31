// midigenesis lifecycle: the experiment lifecycle controller (MG-3629, MG-3630), the replay cache (MG-3631) and the
// experiment report (MG-3633). Offline, Qt-free; never starts a DAW, never calls a provider, never resends.
// `run` replays supplied observations (one file per step input digest), so archived evidence and the comparison steps
// of scripts/experiments/review can be put through the same lifecycle. Exit codes (core/exit_codes.h): 0 completed or
// retained, 2 usage, 3 file problem, 5 invalid plan, 7 refused, paused or failed (the record says which).
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/core/exit_codes.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/option_number.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/core/project.h"
#include "midigenesis/workspace/experiment_controller.h"
#include "midigenesis/workspace/experiment_io.h"
#include "midigenesis/workspace/experiment_report.h"
#include "midigenesis/workspace/experiment_schedule.h"
#include "midigenesis/workspace/replay_cache.h"
#include "command_usage.h"
#include "option_table.h"

using namespace mg;
using namespace mg::exper;
namespace fs = std::filesystem;

void writeLifecycleUsage(std::ostream& os) {
    os << "usage:\n"
                 "  midigenesis lifecycle run PLAN.json --workspace DIR --observations DIR [--catalogue DIR] [--memory-root DIR]\n"
                 "      [--workers 1|2] [--token-held] [--tokens DIR] [--cache DIR] [--budget SECONDS] [--reserve SECONDS]\n"
                 "      (plan, run or resume an mg.experiment.controller/1 plan; each step's observation is read from\n"
                 "       DIR/<input_sha256>.json; a missing one leaves the step failed and its dependants unresolved)\n"
                 "  midigenesis lifecycle status|cancel|inspect WORKSPACE\n"
                 "  midigenesis lifecycle credit WORKSPACE VERDICT.json [--rules-stamp STAMP]   (mg.accept.verdict/1 from accept.py)\n"
                 "      (the verdict's rules_stamp must contain every '+' part of STAMP, else MG_RULES_STAMP, else 128-142+RG7)\n"
                 "  midigenesis lifecycle report WORKSPACE... [--engineer-hours H] [--elapsed-hours H] [--qa-hours H]\n"
                 "      [--starting-strict ID,ID,...]\n"
                 "  The controller only proposes; credit needs a strict pass verdict and never moves a pointer.\n";
}

namespace {

int lifecycleUsage() {
    writeLifecycleUsage(std::cout);
    return exitcode::kUsage;
}

int fail(int code, const std::string& msg) {
    std::cerr << "error: " << msg << "\n";
    return code;
}
int fail(const Error& e) {
    const bool io = e.code.rfind("io.", 0) == 0 || e.code.rfind("json.", 0) == 0;
    const bool plan = e.code == "experiment.plan" || e.code == "experiment.cycle" || e.code == "experiment.dangling" ||
                      e.code == "experiment.predicate" || e.code == "experiment.duplicate";
    return fail(io ? exitcode::kIo : plan ? exitcode::kValidation : exitcode::kRefused, "[" + e.code + "] " + e.message);
}

// MG-4870: the numbers of `report` and `run`, each read whole. Empty, or why they are refused.
std::string hoursFrom(const std::map<std::string, std::string>& opt, ReportInput& in) {
    const auto read = [&](const char* name, auto& field) {
        const auto it = opt.find(name);
        if (it == opt.end()) return std::string();
        const auto v = readNumberFromZero(std::string("--") + name, it->second);
        if (!v.ok()) return v.error().message;
        field = v.value();
        return std::string();
    };
    std::string why = read("engineer-hours", in.engineerHours);
    if (why.empty()) why = read("elapsed-hours", in.elapsedHours);
    if (why.empty()) why = read("qa-hours", in.qaHours);
    return why;
}

std::string limitsFrom(const std::map<std::string, std::string>& opt, RunOptions& o) {
    if (const auto it = opt.find("workers"); it != opt.end()) {
        const auto n = readWhole("--workers", it->second, 1, 2);
        if (!n.ok()) return n.error().message;
        o.limits.maxWorkers = static_cast<int>(n.value());
    }
    if (const auto it = opt.find("budget"); it != opt.end()) {
        const auto v = readNumberFromZero("--budget", it->second);
        if (!v.ok()) return v.error().message;
        o.budgetSeconds = v.value();
    }
    if (const auto it = opt.find("reserve"); it != opt.end()) {
        const auto v = readNumberFromZero("--reserve", it->second);
        if (!v.ok()) return v.error().message;
        o.reserveSeconds = v.value();
    }
    return {};
}

// Reads supplied observations: DIR/<input_sha256>.json, mg.experiment.observation/1 with the step's input digest.
class SuppliedObservations final : public Executor {
public:
    explicit SuppliedObservations(fs::path dir) : dir_(std::move(dir)) {}
    Observation evaluate(const Plan&, const Node& n) override {
        Observation o;
        if (n.inputDigest.empty()) {
            o.state = "invalid";
            o.cause = "the step names no input digest";
            return o;
        }
        auto j = readJson(dir_ / (n.inputDigest + ".json"));
        if (!j.ok()) {
            o.state = "failed";
            o.cause = "no supplied observation: " + j.error().code;
            return o;
        }
        if (j.value()["schema"].asString() != "mg.experiment.observation/1" ||
            j.value()["input_sha256"].asString() != n.inputDigest) {
            o.state = "invalid";
            o.cause = "the observation file does not name this step's input";
            return o;
        }
        return observationFrom(j.value());
    }

private:
    fs::path dir_;
};

// MG-4144: the options of each verb; any other option is refused before anything is read or written.
const std::map<std::string, cli::OptionTable>& verbOptions() {
    static const std::map<std::string, cli::OptionTable> verbs = {
        {"run", {{"workspace", "observations", "catalogue", "memory-root", "workers", "tokens", "cache", "budget", "reserve", "rules-stamp"},
                 {"token-held"}}},
        {"status", {}},
        {"cancel", {}},
        {"inspect", {}},
        {"credit", {{"rules-stamp"}, {}}},
        {"report", {{"engineer-hours", "elapsed-hours", "qa-hours", "starting-strict"}, {}}},
    };
    return verbs;
}

int print(const Json& j, int code = exitcode::kOk) {
    std::cout << j.dump(1) << "\n";
    return code;
}

}  // namespace

int runLifecycleCommand(int argc, char** argv) {
    if (argc < 3) return lifecycleUsage();
    const std::string sub = argv[2];
    const auto verb = verbOptions().find(sub);
    if (verb == verbOptions().end()) return lifecycleUsage();
    const auto parsed = cli::parseOptions(std::vector<std::string>(argv, argv + argc), 3, verb->second, "lifecycle " + sub);
    if (!parsed.error.empty()) return fail(exitcode::kUsage, parsed.error + " (run midigenesis lifecycle for the usage)");
    const auto& pos = parsed.positional;
    const auto& flags = parsed.flags;
    auto opt = parsed.values;
    auto get = [&](const char* k) { return opt.count(k) ? opt[k] : std::string(); };
    if (sub == "status" || sub == "cancel" || sub == "inspect") {
        if (pos.size() != 1) return lifecycleUsage();
        const fs::path ws = pathFromUtf8(pos[0]);
        if (sub == "cancel") {
            auto c = cancel(ws);
            if (!c.ok()) return fail(c.error());
            Json j = Json::object();
            j["cancel_requested"] = true;
            return print(j);
        }
        auto r = sub == "status" ? exper::status(ws) : inspect(ws);
        if (!r.ok()) return fail(r.error());
        return print(r.value());
    }
    if (sub == "credit") {
        if (pos.size() != 2) return lifecycleUsage();
        auto vj = readJson(pathFromUtf8(pos[1]));
        if (!vj.ok()) return fail(vj.error());
        auto v = parseVerdict(vj.value());
        if (!v.ok()) return fail(v.error());
        // The required stamp is configuration: --rules-stamp, else MG_RULES_STAMP, else the built-in default.
        std::string need = get("rules-stamp");
        if (need.empty())
            if (auto e = platform::getEnv("MG_RULES_STAMP"); e && !e->empty()) need = *e;
        if (need.empty()) need = kRulesStamp;
        auto c = credit(pathFromUtf8(pos[0]), v.value(), need);
        if (!c.ok()) return fail(c.error());
        return print(c.value());
    }
    if (sub == "report") {
        if (pos.empty()) return lifecycleUsage();
        ReportInput in;
        for (const auto& p : pos) in.workspaces.push_back(pathFromUtf8(p));
        if (const std::string why = hoursFrom(opt, in); !why.empty()) return fail(exitcode::kUsage, why);
        std::string ids = get("starting-strict");
        for (std::size_t s = 0; !ids.empty() && s <= ids.size();) {
            const auto c = ids.find(',', s);
            const std::string id = ids.substr(s, c == std::string::npos ? std::string::npos : c - s);
            if (!id.empty()) in.startingStrict.insert(id);
            if (c == std::string::npos) break;
            s = c + 1;
        }
        auto r = buildReport(in);
        if (!r.ok()) return fail(r.error());
        return print(r.value());
    }
    if (sub == "run") {
        if (pos.size() != 1 || get("workspace").empty() || get("observations").empty()) return lifecycleUsage();
        RunOptions o;
        if (const std::string why = limitsFrom(opt, o); !why.empty()) return fail(exitcode::kUsage, why);  // before any file is read
        auto pj = readJson(pathFromUtf8(pos[0]));
        if (!pj.ok()) return fail(pj.error());
        auto plan = parsePlan(pj.value());
        if (!plan.ok()) return fail(plan.error());
        o.catalogueRoot = pathFromUtf8(get("catalogue"));
        o.memoryRoot = pathFromUtf8(get("memory-root"));
        o.rulesStamp = get("rules-stamp");
        if (o.rulesStamp.empty())
            if (auto e = platform::getEnv("MG_RULES_STAMP"); e && !e->empty()) o.rulesStamp = *e;
        const fs::path ws = pathFromUtf8(get("workspace"));
        auto probe = machineProbe(ws.has_parent_path() ? ws.parent_path() : fs::current_path(), pathFromUtf8(get("tokens")),
                                  flags.count("token-held") > 0);
        o.probe = probe.get();
        SuppliedObservations supplied(pathFromUtf8(get("observations")));
        std::unique_ptr<ReplayCache> cache;
        std::unique_ptr<CachingExecutor> caching;
        Executor* exec = &supplied;
        if (!get("cache").empty()) {
            cache = std::make_unique<ReplayCache>(pathFromUtf8(get("cache")));
            caching = std::make_unique<CachingExecutor>(supplied, *cache, [](const Plan& p, const Node& n) {
                // Supplied observations are keyed by their input; the plan, parent and reader of the replay bind them.
                ReplayKey k;
                k.sourceSha = n.inputDigest;
                k.referenceMidiSha = p.parent.midi;
                k.planSha = p.digest;
                k.settingsSha = n.inputDigest;
                k.protectionSha = p.digest;
                k.toolchainSha = sha256Hex(std::string("midigenesis ") + MIDIGENESIS_VERSION);
                k.reader = "supplied-observation/1";
                k.parentSha = p.parent.source;
                return k;
            });
            exec = caching.get();
        }
        Controller c(ws, *exec, o);
        auto r = c.run(plan.value());
        if (!r.ok()) return fail(r.error());
        const std::string st = r.value().state;
        const int code = st == "completed" || st == "retained" ? exitcode::kOk : exitcode::kRefused;
        if (r.value().result.isNull()) {
            auto rec = exper::status(ws);  // refused before running (9A): the run record says why
            return rec.ok() ? print(rec.value(), code) : fail(rec.error());
        }
        return print(r.value().result, code);
    }
    return lifecycleUsage();
}
