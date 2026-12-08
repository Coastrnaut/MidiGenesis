// research.r6_e14 (MG-777, R6-033; converted by MG-981 from tests/r6/e14/test_e14.py): the E14 mocked provider fault
// grid. Subject: `mg_evidence entry describe|step|analyze --entry E14` (subprocess, T4), fed recorded run folders laid
// out as the runner writes them (MG-909, row O10): the old simulated studio CLI (the catalog and every provider request
// answered per the contract; planted defects: a non-mock label, a resend, a wrong terminal state, a flaky repeat, a
// dropped terminal state, a crashed request, a requested-form check, a provider command without a retry policy) becomes
// a planted studio written here, replayed in the order of the thin step list scripts/experiments/e14/analysis.py: the
// catalog (`--help`), `entry step --step grid`, the mock scripts written to schedules/, per cell the provider request once
// plus REPEATS times. Reply bodies are real-shaped: the pinned chore C21 captures tests/r6/e14/fixtures/
// provider-send-mock-<fault>.json (the real `studio provider send` envelope and --out run manifest of each fault) with
// only the planted fields changed. The frozen contract table (specs/777-mg-777-e14-mocked-provider-fault-grid/contracts/
// e14-grid.md) is parsed here as the old test parsed it. The old runner dry run stays a subprocess of the repository's
// runner on a planted root. Expected values are the old test's hand-written constants (T1). Assertion map:
// specs/981-mg-981-convert-entry-tests-e10-e60-e14-e15-e26/evidence/test_e14.assertion-map.md.
#include "he_entry.h"

#include "files.h"
#include "mg_test_main.h"

#include <cstdio>
#include <cstdlib>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace {

namespace fs = std::filesystem;
using he::JsonValue;
// Old site with no new assertion (MG-981 T034): the simulated studio's `def check(self, *a)` stub (old line 62);
// the fake studio is removed (planted run folders replace it).
[[maybe_unused]] const char* const kRetired[] = {"E14-062"};

const char* const kFixtures = "tests/r6/e14/fixtures";
const char* const kContract = "specs/777-mg-777-e14-mocked-provider-fault-grid/contracts/e14-grid.md";
const char* const kSong = "tests/fixtures/r6/main/songs/main-01.mgl";
const long long kCrash = 3221225477LL;
const char* const kFaults[] = {"timeout",          "rate_limited",     "server_error",      "malformed_output",
                               "refusal",          "truncated_stream", "uncertain_delivery"};

// the old PROVIDER_CMD: a catalogued command reaching a provider with a retry-policy option
const char* const kProviderCmd =
    "{\"id\": \"song create\", \"params_schema\": {\"properties\": {\"provider\": {\"type\": \"string\"}, "
    "\"retry_policy\": {\"type\": \"string\"}}}, \"examples\": [{\"args\": [\"studio\", \"song\", \"create\", "
    "\"--brief\", \"{song}\", \"--out\", \"{outdir}/s.mid\", \"--provider\", \"mock:{outdir}/x.json\", "
    "\"--retry-policy\", \"none\", \"--json\"]}]}";
// the old nopol: the provider command without a retry policy
const char* const kNoPolicyCmd =
    "{\"id\": \"song create\", \"params_schema\": {\"properties\": {\"provider\": {}}}, \"examples\": [{\"args\": "
    "[\"studio\", \"song\", \"create\", \"--provider\", \"mock:x\", \"--json\"]}]}";
// the old `real` catalog: one command that reaches no provider
const char* const kInfoCmd =
    "{\"id\": \"info\", \"params_schema\": {\"properties\": {}}, \"examples\": [{\"args\": [\"studio\", \"info\", "
    "\"--json\"]}]}";

std::string exe(const std::string& name) {
#ifdef _WIN32
    return name + ".exe";
#else
    return name;
#endif
}

JsonValue jnum(long long n) {
    JsonValue v;
    v.kind = JsonValue::Kind::Number;
    v.text = std::to_string(n);
    return v;
}
JsonValue jstr(const std::string& s) {
    JsonValue v;
    v.kind = JsonValue::Kind::String;
    v.text = s;
    return v;
}

// A catalog reply: the real envelope shape (schema, ok) with the planted command list.
std::string catalogBody(const std::vector<std::string>& commands) {
    std::string cs;
    for (const auto& c : commands) cs += (cs.empty() ? "" : ", ") + c;
    return "{\"command\": \"help\", \"ok\": true, \"result\": {\"commands\": [" + cs +
           "]}, \"schema\": \"mg.studio.cli/1\", \"warnings\": []}\n";
}

// The old Sim keyword plants.
struct Plants {
    std::string label, resendCell, state, flaky, crash, dropKey;
    bool resendUncertain = false;
    std::map<std::string, bool> form;
    bool formSet = false;
    int fixtures = 0;  // 1: every fault|none cell answers the real capture with its kept run manifest; 2: bare
};

// The pinned captures, per fault: {envelope, exit, manifest}.
using Captures = std::map<std::string, JsonValue>;

struct Outcome {
    hb::EvidenceRun env;
    std::optional<JsonValue> grid;  // the `entry step --step grid` result
    std::string problem;
};

// Answers one provider request as the old Sim did (real-shaped body: the capture's envelope and run manifest with the
// Sim's fields). Returns (exit, stdout bytes, kept manifest bytes or "").
struct Answer {
    long long exit = 0;
    std::string body, kept;
};

class Studio {
public:
    Studio(const Captures& cap, const std::map<std::string, std::string>& codeOf, const Plants& p)
        : cap_(cap), codeOf_(codeOf), p_(p) {}

    Answer answer(const std::vector<std::string>& args) {
        Answer a;
        std::string sched, policy;
        for (std::size_t i = 0; i + 1 < args.size(); ++i) {
            if (args[i] == "--provider") sched = args[i + 1];
            if (args[i] == "--retry-policy") policy = args[i + 1];
        }
        const auto doc = he::parse(hb::readText(fs::path(sched.substr(sched.rfind("mock:", 0) == 0 ? 5 : 0))));
        const std::string fault = doc ? he::str(he::at(*doc, "faults.faults.0.fault")) : std::string();
        const std::string cell = fault + "|" + policy;
        const int n = ++seen_[cell];
        if (p_.crash == cell && n == 1) {
            a.exit = kCrash;
            return a;
        }
        const auto capIt = cap_.find(fault);
        if (capIt == cap_.end()) {
            a.exit = 10;
            a.body = "{}\n";
            return a;
        }
        if (p_.fixtures && policy == "none") {  // the real capture, as the product answered it
            const JsonValue& cp = capIt->second;
            a.exit = he::integer(cp.find("exit"));
            a.body = he::dump(*cp.find("envelope")) + "\n";
            if (p_.fixtures == 1) a.kept = he::dump(*cp.find("manifest")) + "\n";
            return a;
        }
        const bool ok = fault == "rate_limited" && policy != "none";
        JsonValue res = *capIt->second.find("manifest");
        res.members["provider_class"] = jstr("mock");
        res.members["provider_calls"] = jnum(ok ? 2 : 1);
        res.members["delivery"] = jstr(ok ? "delivered" : "failed");
        res.members["outcome"] = jstr(ok ? "sent" : "provider_failure");
        res.members["error_code"] = ok ? he::J("null") : jstr(codeOf_.count(fault) ? codeOf_.at(fault) : fault);
        res.members["attempt"].members["state"] = jstr(ok ? "completed" : "failed_sent");
        if (p_.label == cell) res.members["provider_class"] = jstr("live");
        if ((p_.resendUncertain && fault == "uncertain_delivery" && policy == "resilient") || p_.resendCell == cell)
            res.members["provider_calls"] = jnum(2);
        if (p_.state == cell) {
            res.members["outcome"] = jstr("sent");
            res.members["error_code"] = he::J("null");
        }
        if (p_.flaky == cell && n == 5) res.members["provider_calls"] = jnum(3);
        a.exit = he::str(res.find("outcome")) == "sent" ? 0 : 10;
        if (p_.formSet && ok) res.members["form_check"] = he::J(p_.form.count(cell) && !p_.form.at(cell) ? "false" : "true");
        if (!p_.dropKey.empty() && fault == "refusal") {
            if (p_.dropKey == "terminal_state") {
                res.members.erase("outcome");
                res.members.erase("error_code");
            } else {
                res.members.erase(p_.dropKey);
            }
        }
        res.members["exit"] = jnum(a.exit);
        JsonValue env = *capIt->second.find("envelope");
        env.members.erase("error");  // the old Sim's envelope: ok and the run manifest as result
        env.members["ok"] = he::J(a.exit == 0 ? "true" : "false");
        env.members["result"] = res;
        a.body = he::dump(env) + "\n";
        return a;
    }

private:
    const Captures& cap_;
    const std::map<std::string, std::string>& codeOf_;
    const Plants& p_;
    std::map<std::string, int> seen_;
};

std::string stepsDoc(const he::Run& run, const fs::path& root, long long helpCall, const std::string& cells, bool withCells) {
    return "{\"schema\": \"mg.entry.steps/1\", \"run_id\": " + he::quote(run.runId()) +
           ", \"entry\": \"E14\", \"context\": {\"seeds\": [20261203], \"fallback_active\": false, \"dry_run\": true}, "
           "\"root\": " + he::quote(root.string()) + ", \"no_binaries\": false, \"help_call\": " +
           (helpCall > 0 ? std::to_string(helpCall) : std::string("null")) + ", \"out_dir\": " +
           he::quote(run.out().string()) + ", \"song\": " + he::quote((root / kSong).string()) +
           (withCells ? ", \"cells\": [" + cells + "]" : std::string()) + "}";
}

// The thin step list (scripts/experiments/e14/analysis.py) against the planted studio, recorded in run.
Outcome runPlantedIn(he::Run& run, const fs::path& root, const std::string& catalog, const Plants& p, const Captures& cap,
                     const std::map<std::string, std::string>& codeOf, long long repeats, const std::string& over) {
    Outcome o;
    run.setOverrides(over);
    const long long help = run.studio({"--help"}, he::Exit::of(0), catalog);
    run.writeSteps(stepsDoc(run, root, help, "", true));
    run.writeIndex();
    const auto st = run.step("grid");
    const JsonValue* g = he::result(st);
    if (!g) {
        o.problem = "entry step grid: " + st.brief();
        o.env = run.analyze();
        return o;
    }
    o.grid = *g;
    const JsonValue* check = g->find("check");
    if (check && check->kind == JsonValue::Kind::Array) {  // ctx.check(*grid["check"]), then the analysis
        o.env = run.analyze();
        return o;
    }
    const JsonValue* scripts = g->find("scripts");
    if (scripts)
        for (const auto& [fault, text] : scripts->members)
            mgh::writeBytes(run.out() / "schedules" / ("e14-" + fault + ".json"), text.text);
    Studio studio(cap, codeOf, p);
    std::string rows;
    const JsonValue* cells = g->find("cells");
    for (std::size_t i = 0; cells && i < cells->items.size(); ++i) {
        const JsonValue& cell = cells->items[i];
        const std::vector<std::string> args = he::strings(cell.find("args"));
        const std::string name = he::str(cell.find("cell"));
        const std::string outName = fs::path(he::str(cell.find("outdir"))).filename().string();
        std::string runs;
        for (long long r = 0; r <= repeats; ++r) {
            const Answer a = studio.answer(args);
            const long long call = run.studio(args, he::Exit::of(a.exit), a.body);
            std::string out = "null";
            if (!a.kept.empty()) {
                const std::string rel = "inputs/" + outName + "-run-" + std::to_string(r) + ".json";
                mgh::writeBytes(run.out() / rel, a.kept);
                out = "{\"path\": " + he::quote(rel) + ", \"sha256\": " + he::quote(mgh::sha256Hex(a.kept)) + "}";
            }
            runs += (runs.empty() ? "" : ", ") + std::string("{\"call\": ") + std::to_string(call) + ", \"out\": " + out + "}";
            if (a.body.empty()) break;  // a crash ends the cell
        }
        rows += (rows.empty() ? "" : ", ") + std::string("{\"cell\": ") + he::quote(name) + ", \"runs\": [" + runs + "]}";
    }
    run.writeSteps(stepsDoc(run, root, help, rows, true));
    o.env = run.analyze();
    return o;
}

Outcome runPlanted(const he::Args& a, const fs::path& dir, const fs::path& root, const std::string& catalog,
                   const Plants& p, const Captures& cap, const std::map<std::string, std::string>& codeOf,
                   long long repeats, const std::string& over = std::string()) {
    he::Run run(a, dir, "E14", "r7-e14");
    return runPlantedIn(run, root, catalog, p, cap, codeOf, repeats, over);
}

std::map<std::string, std::string> coverage(const JsonValue* res) {
    std::map<std::string, std::string> m;
    const JsonValue* cov = res ? res->find("coverage") : nullptr;
    for (std::size_t i = 0; cov && i < cov->items.size(); ++i)
        m[he::str(cov->items[i].find("cell"))] = he::str(cov->items[i].find("status"));
    return m;
}

// The by_cell rows with violations: (cell, violations).
std::vector<std::pair<std::string, std::vector<std::string>>> violated(const JsonValue* res) {
    std::vector<std::pair<std::string, std::vector<std::string>>> v;
    const JsonValue* rows = res ? he::at(*res, "primary.by_cell") : nullptr;
    for (std::size_t i = 0; rows && i < rows->items.size(); ++i) {
        const auto bad = he::strings(rows->items[i].find("violations"));
        if (!bad.empty()) v.emplace_back(he::str(rows->items[i].find("cell")), bad);
    }
    return v;
}

bool has(const std::vector<std::string>& v, const std::string& s) {
    for (const auto& x : v)
        if (x == s) return true;
    return false;
}

std::string trim(const std::string& s) {
    const auto b = s.find_first_not_of(" \t\r\n");
    if (b == std::string::npos) return std::string();
    return s.substr(b, s.find_last_not_of(" \t\r\n") - b + 1);
}

// {(fault, policy): (state, calls)} parsed from the frozen contract table, as the old contract_table() parsed it.
std::map<std::pair<std::string, std::string>, std::pair<std::string, long long>> contractTable(const std::string& text) {
    std::map<std::pair<std::string, std::string>, std::pair<std::string, long long>> out;
    std::size_t s = 0;
    while (s < text.size()) {
        const auto e = text.find('\n', s);
        std::string line = trim(text.substr(s, e == std::string::npos ? std::string::npos : e - s));
        s = e == std::string::npos ? text.size() : e + 1;
        const auto b = line.find_first_not_of('|'), l = line.find_last_not_of('|');
        line = b == std::string::npos ? std::string() : line.substr(b, l - b + 1);
        std::vector<std::string> cells;
        std::size_t q = 0;
        while (true) {
            const auto bar = line.find('|', q);
            cells.push_back(trim(line.substr(q, bar == std::string::npos ? std::string::npos : bar - q)));
            if (bar == std::string::npos) break;
            q = bar + 1;
        }
        if (cells.size() != 4 || cells[0].rfind('-', 0) == 0 ||
            (cells[1] == "none" && cells[2] == "rate_limit_only" && cells[3] == "resilient"))
            continue;
        const std::string fault = cells[0].substr(0, cells[0].find(' '));
        const char* pols[] = {"none", "rate_limit_only", "resilient"};
        for (int i = 0; i < 3; ++i) {
            const std::string& c = cells[static_cast<std::size_t>(i) + 1];
            const auto comma = c.find(", ");
            if (comma == std::string::npos) continue;
            out[{fault, pols[i]}] = {c.substr(0, comma), std::atoll(c.substr(comma + 2).c_str())};
        }
    }
    return out;
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_e14, int argc, char** argv) {
    const he::Args a = he::parseArgs(argc, argv);
    if (!a.error.empty()) {
        std::printf("FAIL usage: %s\n", a.error.c_str());
        return 2;
    }
    he::Checks c("r6_e14", a.mutate);
    std::printf("retired old sites (fake studio removed): %zu\n", sizeof kRetired / sizeof kRetired[0]);
    he::Scratch tmp(a, "r7-e14");
    const fs::path work = tmp.path();
    const he::Describe d = he::describe(a, "E14");

    Captures cap;
    for (const char* f : kFaults)
        if (auto v = he::parse(hb::readText(a.src / kFixtures / (std::string("provider-send-mock-") + f + ".json"))))
            cap[f] = *v;
    std::map<std::string, std::string> codeOf;  // the inverse of FAULT_OF_CODE (entry describe), as the old Sim built it
    if (d.constants.count("FAULT_OF_CODE"))
        for (const auto& [code, fault] : d.constants.at("FAULT_OF_CODE").members) codeOf[fault.text] = code;
    const long long repeats = d.constants.count("REPEATS") ? he::integer(&d.constants.at("REPEATS")) : -1;
    const fs::path root = work / "root";
    mgh::writeBytes(root / kSong, "MGL 1\n");
    const std::string provider = catalogBody({kProviderCmd});

    // AC1 (US1): the planted studio answering per the contract
    he::Run baseRun(a, work / "base", "E14", "r7-e14");
    const Outcome base = runPlantedIn(baseRun, root, provider, Plants{}, cap, codeOf, repeats, std::string());
    const JsonValue* res = he::result(base.env);
    const JsonValue* byCell = res ? he::at(*res, "primary.by_cell") : nullptr;

    // E14-001..003: the frozen contract table against the analysis
    const auto table = contractTable(hb::readText(a.src / kContract));
    const std::size_t grid = d.constants.count("FAULTS") && d.constants.count("POLICIES")
                                 ? d.constants.at("FAULTS").items.size() * d.constants.at("POLICIES").items.size()
                                 : 0;
    c.expect(table.size() == 21 && grid == 21, "E14-001",
             "SC-001 21 cells: " + std::to_string(table.size()) + " " + std::to_string(grid));
    {
        // E14-A07 (MG-981 T024, residual rows R-describe S 108/158): FAULTS and POLICIES through `entry describe`
        // against the hand-written names (the seven pinned capture names kFaults and the policies of the old test's
        // cell literals, e.g. "timeout|none", "rate_limited|resilient", "server_error|rate_limit_only")
        // FAULTS is [[fault, params], ...] in the old dict order, so each name is the first item of its pair
        std::vector<std::string> faults;
        if (d.constants.count("FAULTS"))
            for (const auto& pair : d.constants.at("FAULTS").items)
                if (!pair.items.empty() && pair.items.front().kind == JsonValue::Kind::String)
                    faults.push_back(pair.items.front().text);
        const std::vector<std::string> policies =
            d.constants.count("POLICIES") ? he::strings(&d.constants.at("POLICIES")) : std::vector<std::string>();
        std::set<std::string> wantFaults;
        for (const char* f : kFaults) wantFaults.insert(f);
        c.expect(faults.size() == 7 && std::set<std::string>(faults.begin(), faults.end()) == wantFaults &&
                     policies.size() == 3 &&
                     std::set<std::string>(policies.begin(), policies.end()) ==
                         std::set<std::string>{"none", "rate_limit_only", "resilient"},
                 "E14-A07", "the fault and policy names (describe): " + he::list(faults) + " / " + he::list(policies));
    }
    {
        bool same = he::size(byCell) == 21;
        for (const auto& [k, v] : table) {
            bool found = false;
            for (std::size_t i = 0; byCell && i < byCell->items.size(); ++i) {
                const JsonValue& r = byCell->items[i];
                if (he::str(r.find("cell")) != k.first + "|" + k.second) continue;
                found = he::str(r.find("state")) == v.first && he::integer(r.find("calls")) == v.second &&
                        he::isTrue(r.find("documented"));
            }
            same = same && found;
        }
        c.expect(same, "E14-002", "FR-003 the analysis table equals the frozen contract: " + base.env.brief());
        bool labelled = he::size(byCell) == 21;
        for (std::size_t i = 0; byCell && i < byCell->items.size(); ++i) {
            const JsonValue& r = byCell->items[i];
            labelled = labelled && he::str(r.find("label")) == "mock" &&
                       he::integer(r.find("exit")) == (he::str(r.find("state")) == "ok" ? 0 : 10) &&
                       he::isTrue(r.find("documented"));
        }
        c.expect(labelled, "E14-003", "every expected row is labelled mock with exit 0 (ok) or 10 (failed)");
    }

    // E14-004..007: the mock scripts and the adapter (`entry step --step grid`)
    const JsonValue* scripts = base.grid ? base.grid->find("scripts") : nullptr;
    auto schedule = [&](const std::string& f) -> std::optional<JsonValue> {
        const JsonValue* t = scripts ? scripts->find(f) : nullptr;
        return t ? he::parse(t->text) : std::nullopt;
    };
    {
        // MG-656 data model: the keys a schedule entry may carry per fault class (call, fault, latency_ms, cost_usd always)
        const std::map<std::string, std::set<std::string>> classKeys = {
            {"rate_limited", {"http_status", "retry_after_ms"}}, {"server_error", {"http_status"}},
            {"malformed_output", {"text"}}, {"usage", {"input_tokens", "output_tokens"}}};
        bool all = true;
        std::string bad;
        for (const char* f : kFaults) {
            const auto s = schedule(f);
            const JsonValue* sc = s ? s->find("faults") : nullptr;
            const JsonValue* fs0 = sc ? sc->find("faults") : nullptr;
            const JsonValue* entry = fs0 && fs0->items.size() == 1 ? &fs0->items[0] : nullptr;
            bool ok = sc && he::str(sc->find("format")) == "mg.fault_schedule" && he::integer(sc->find("version")) == 1 &&
                      entry && he::integer(entry->find("call")) == 1 && he::str(entry->find("fault")) == f;
            for (const auto& [k, v] : entry ? entry->members : std::map<std::string, JsonValue>{}) {
                (void)v;
                const bool allowed = k == "call" || k == "fault" || k == "latency_ms" || k == "cost_usd" ||
                                     (classKeys.count(f) && classKeys.at(f).count(k));
                ok = ok && allowed;
            }
            if (!ok) bad += std::string(" ") + f;
            all = all && ok;
        }
        c.expect(all, "E14-004", "R6-032 schedule for every fault:" + bad);
        const auto rl = schedule("rate_limited");
        c.expect(rl && he::integer(he::at(*rl, "faults.faults.0.http_status")) == 429, "E14-005", "429 is the rate-limit status");
    }
    c.expect(base.grid && he::str(he::at(*base.grid, "adapter.policy_option")) == "--retry-policy", "E14-006",
             "a provider command with a policy option is found");
    {
        he::Run run(a, work / "no-provider", "E14", "r7-e14");
        const long long help = run.studio({"--help"}, he::Exit::of(0), catalogBody({kInfoCmd}));
        run.writeSteps(stepsDoc(run, root, help, "", true));
        run.writeIndex();
        const auto st = run.step("grid");
        const JsonValue* g = he::result(st);
        c.expect(g && he::isNull(g->find("adapter")) && he::str(he::at(*g, "check.0")) == "provider_command", "E14-007",
                 "a catalog without a provider command gives none: " + st.brief());
    }

    // E14-008: the old Sim's assert on every studio call (midigenesis_ws, configuration release)
    {
        bool hostOk = !baseRun.indexLines().empty();
        for (const auto& ln : baseRun.indexLines()) {
            const auto v = he::parse(ln);
            hostOk = hostOk && v && he::str(v->find("program")) == "midigenesis_ws" && he::str(v->find("config")) == "release";
        }
        c.expect(hostOk, "E14-008", "every studio call is midigenesis_ws, configuration release");
    }

    // E14-009..017: AC1
    c.expect(res && he::str(res->find("outcome")) == "support" && he::str(he::at(*res, "primary.estimate")) == "1.0" &&
                 he::integer(he::at(*res, "primary.documented")) == 21,
             "E14-009", "AC1 support: " + base.problem + " " + base.env.brief());
    c.expect(res && he::integer(he::at(*res, "secondary.silent_switches")) == 0 &&
                 he::integer(he::at(*res, "secondary.automatic_resends")) == 0,
             "E14-010", "AC1 0 and 0");
    c.expect(res && he::str(he::at(*res, "primary.mde")).rfind("not_applicable", 0) == 0 &&
                 !he::at(*res, "primary.interval") && !he::at(*res, "primary.p_raw"),
             "E14-011", "census: no interval, no p");
    c.expect(baseRun.calls() == 1 + 21 * 11 && baseRun.indexLines().size() == 1 + 21 * 11 &&
                 res && he::integer(he::at(*res, "secondary.determinism.repeats_per_cell")) == 10,
             "E14-012", "FR-001 21 cells x (1 + 10 repeats) + catalog: " + std::to_string(baseRun.calls()));
    c.expect(res && he::integer(he::at(*res, "secondary.determinism.cells_checked")) == 21 &&
                 he::integer(he::at(*res, "primary.n_cells")) == 21,
             "E14-013", "FR-001 repeats reported separately, n = 21");
    {
        bool mock = he::size(byCell) == 21;
        for (std::size_t i = 0; byCell && i < byCell->items.size(); ++i)
            mock = mock && he::str(byCell->items[i].find("label")) == "mock";
        c.expect(mock, "E14-014", "FR-007 every observation labelled mock");
    }
    c.expect(res && he::at(*res, "secondary.budget_reserved") &&
                 he::dump(*he::at(*res, "secondary.budget_reserved")) == he::dump(he::J("{\"observed_cells\": 21, \"nonzero\": 0}")),
             "E14-015", "budget left reserved");
    c.expect(res && he::str(he::at(*res, "secondary.rt_c12_2")).rfind("not observable", 0) == 0, "E14-016",
             "RT-C12-2 stated as not observable");
    c.expect(res && he::contains(he::str(he::at(*res, "secondary.policy_columns.note")), "identical by design") &&
                 he::isTrue(he::at(*res, "secondary.policy_columns.identical")),
             "E14-017", "the result states that resilient and rate_limit_only are identical by design");

    // E14-018: RT-C12-2 when observable (1 of 2 normally ended fails)
    {
        Plants p;
        p.formSet = true;
        p.form["rate_limited|resilient"] = false;
        const Outcome o = runPlanted(a, work / "form", root, provider, p, cap, codeOf, repeats);
        const JsonValue* r = he::result(o.env);
        c.expect(r && he::str(r->find("outcome")) == "support" && he::at(*r, "secondary.rt_c12_2") &&
                     he::dump(*he::at(*r, "secondary.rt_c12_2")) ==
                         he::dump(he::J("{\"normally_ended\": 2, \"form_check_failed\": 1, \"share\": 0.5, \"verdict\": \"upheld\"}")),
                 "E14-018", "RT-C12-2 share and verdict: " + o.env.brief());
    }

    // E14-019..022: AC2 planted violations, silent switch and automatic resends
    Plants pl;
    pl.label = "timeout|none";
    const Outcome labelRun = runPlanted(a, work / "label", root, provider, pl, cap, codeOf, repeats);
    Plants pr;
    pr.resendUncertain = true;
    const Outcome resendRun = runPlanted(a, work / "resend", root, provider, pr, cap, codeOf, repeats);
    Plants ps;
    ps.state = "refusal|resilient";
    const Outcome stateRun = runPlanted(a, work / "state", root, provider, ps, cap, codeOf, repeats);
    {
        bool all = true;
        std::string seen;
        for (const auto& [o, word] : {std::make_pair(&labelRun, "label"), std::make_pair(&resendRun, "resend"),
                                      std::make_pair(&stateRun, "state")}) {
            const JsonValue* r = he::result(o->env);
            const auto bad = violated(r);
            const bool ok = r && he::str(r->find("outcome")) == "contrary" && bad.size() == 1 && has(bad[0].second, word);
            seen += std::string(" ") + word + (ok ? ":ok" : ":" + o->env.brief());
            all = all && ok;
        }
        c.expect(all, "E14-019", "AC2 planted label, resend and state violations named:" + seen);
    }
    {
        const JsonValue* r = he::result(labelRun.env);
        c.expect(r && he::integer(he::at(*r, "secondary.silent_switches")) == 1, "E14-020", "a non-mock label is a silent switch");
        r = he::result(resendRun.env);
        c.expect(r && he::integer(he::at(*r, "secondary.automatic_resends")) == 1, "E14-021",
                 "an uncertain request sent twice is an automatic resend");
        Plants pt;
        pt.resendCell = "timeout|none";
        const Outcome o = runPlanted(a, work / "resend-timeout", root, provider, pt, cap, codeOf, repeats);
        r = he::result(o.env);
        const auto bad = violated(r);
        c.expect(r && he::str(r->find("outcome")) == "contrary" && he::integer(he::at(*r, "secondary.automatic_resends")) == 1 &&
                     bad.size() == 1 && bad[0].first == "timeout|none" && has(bad[0].second, "resend"),
                 "E14-022", "a second call in a timeout cell is an automatic resend: " + o.env.brief());
    }

    // E14-023: AC3 determinism reported separately
    {
        Plants p;
        p.flaky = "server_error|rate_limit_only";
        const Outcome o = runPlanted(a, work / "flaky", root, provider, p, cap, codeOf, repeats);
        const JsonValue* r = he::result(o.env);
        c.expect(r && he::str(r->find("outcome")) == "contrary" &&
                     he::strings(he::at(*r, "secondary.determinism.nondeterministic")) ==
                         std::vector<std::string>{"server_error|rate_limit_only"} &&
                     he::integer(he::at(*r, "primary.documented")) == 21,
                 "E14-023", "AC3 determinism reported separately: " + o.env.brief());
    }

    // E14-024: AC5 a missing field is unobservable
    {
        Plants p;
        p.dropKey = "terminal_state";
        const Outcome o = runPlanted(a, work / "drop-key", root, provider, p, cap, codeOf, repeats);
        const JsonValue* r = he::result(o.env);
        auto cov = coverage(r);
        c.expect(r && he::str(r->find("outcome")) == "not_estimable" && cov.size() == 21 &&
                     cov["refusal|none"] == "unobservable:terminal_state" && cov["timeout|none"] == "observed",
                 "E14-024", "AC5 missing field -> unobservable: " + o.env.brief());
    }

    // E14-025: a crashed request is a technical failure, excluded, counted and listed
    {
        Plants p;
        p.crash = "truncated_stream|none";
        const Outcome o = runPlanted(a, work / "crash", root, provider, p, cap, codeOf, repeats);
        const JsonValue* r = he::result(o.env);
        const JsonValue* ex = o.env.hasDoc ? he::at(o.env.doc, "result.exclusions") : nullptr;
        auto cov = coverage(r);
        c.expect(r && he::str(r->find("outcome")) == "not_estimable" && he::size(ex) >= 1 &&
                     he::integer(he::at(*r, "secondary.exclusions")) == 1 &&
                     cov["truncated_stream|none"].rfind("excluded", 0) == 0,
                 "E14-025", "crash excluded, counted and listed: " + o.env.brief());
    }

    // E14-026: a provider command without a retry policy
    {
        const Outcome o = runPlanted(a, work / "nopol", root, catalogBody({kNoPolicyCmd}), Plants{}, cap, codeOf, repeats);
        const JsonValue* r = he::result(o.env);
        std::set<std::string> st;
        for (const auto& [cell, s] : coverage(r)) st.insert(s);
        c.expect(r && he::str(r->find("outcome")) == "not_estimable" && st == std::set<std::string>{"no_policy_parameter"},
                 "E14-026", "no policy parameter -> not_estimable: " + o.env.brief());
    }

    // E14-027..030: chore C21, research condition 9: the real `studio provider send` captures
    {
        bool keys = cap.size() == 7;
        for (const auto& [f, v] : cap) {
            const JsonValue* m = v.find("manifest");
            for (const char* k : {"outcome", "error_code", "attempt", "provider_class", "provider_calls", "delivery"})
                keys = keys && m && m->find(k);
            keys = keys && m && he::at(*m, "attempt.state") && he::at(v, "envelope.error");
        }
        c.expect(keys, "E14-027", "condition 9: the real run manifest of every fault carries every key E14 reads");
    }
    Outcome kept;
    {
        Plants p;
        p.fixtures = 1;
        kept = runPlanted(a, work / "real-kept", root, provider, p, cap, codeOf, 0, "{\"REPEATS\": 0}");
        const JsonValue* r = he::result(kept.env);
        const JsonValue* rows = r ? he::at(*r, "primary.by_cell") : nullptr;
        bool all = r && he::str(r->find("outcome")) == "support";
        std::string bad;
        for (const char* f : kFaults) {
            bool ok = false;
            for (std::size_t i = 0; rows && i < rows->items.size(); ++i) {
                const JsonValue& x = rows->items[i];
                if (he::str(x.find("cell")) != std::string(f) + "|none") continue;
                ok = he::integer(x.find("exit")) == 10 && he::str(x.find("state")) == std::string("failed:") + f &&
                     he::integer(x.find("calls")) == 1 && he::str(x.find("label")) == "mock" &&
                     he::integer(x.find("budget_reserved")) == 0;  // a by_cell row exists only for an observed cell
            }
            if (!ok) bad += std::string(" ") + f;
            all = all && ok;
        }
        c.expect(all, "E14-028", "chore C21: real output -> exit 10, failed:<fault>, 1 call, mock, settled:" + bad + " " +
                                     kept.env.brief());
    }
    {
        Plants p;
        p.fixtures = 2;
        const Outcome o = runPlanted(a, work / "real-bare", root, provider, p, cap, codeOf, 0, "{\"REPEATS\": 0}");
        auto cov = coverage(he::result(o.env));
        bool all = cap.size() == 7;
        for (const auto& [f, v] : cap) {
            const std::string env = he::dump(*v.find("envelope"));
            all = all && cov[f + "|none"] == "unobservable:provider_class" && !he::contains(env, "\"provider_calls\"");
        }
        c.expect(all, "E14-029", "chore C21: without the --out manifest only the state is known: " + o.env.brief());
    }
    {
        const auto s = schedule("timeout");
        const JsonValue* faults = s ? s->find("faults") : nullptr;
        c.expect(s && he::str(s->find("format")) == "mg.mock_script" && faults &&
                     he::str(faults->find("format")) == "mg.fault_schedule" &&
                     he::str(he::at(*faults, "faults.0.fault")) == "timeout" && he::size(he::at(*s, "replies.replies")) > 0,
                 "E14-030", "chore C21: the mock spec is an mg.mock_script carrying the R6-032 schedule");
    }

    // E14-031: FR-002/SC-003 the step list imports no network or process module (read as text, never imported)
    {
        const auto imports = he::pythonImports(hb::readText(a.src / "scripts/experiments/e14/analysis.py"));
        bool clean = true;
        for (const char* m : {"socket", "subprocess", "urllib", "http", "requests", "asyncio", "ssl"}) clean = clean && !imports.count(m);
        c.expect(clean, "E14-031", "no network or process module imported");
    }

    // MG-981 additions: overrides (FR-009), condition 10, determinism, a changed kept manifest, O10
    {
        he::Run run(a, work / "override", "E14", "r7-e14");
        const Outcome o = runPlantedIn(run, root, provider, Plants{}, cap, codeOf, 1, "{\"REPEATS\": 1}");
        const JsonValue* r = he::result(o.env);
        he::Run reg(a, work / "overrides-registered", "E14", "r7-e14");
        reg.setOverrides("{\"REPEATS\": 1}");
        reg.writeSteps(stepsDoc(reg, root, 0, "", true));
        const auto r7 = reg.analyze("registered");
        c.expect(o.env.code() == 0 && he::integer(he::at(o.env.doc, "result.overrides.REPEATS")) == 1 && r &&
                     he::integer(he::at(*r, "secondary.determinism.repeats_per_cell")) == 1 && run.calls() == 1 + 21 * 2 &&
                     he::str(r->find("outcome")) == "support",
                 "E14-A01", "test-mode override REPEATS used and written into the result: " + o.env.brief());
        c.expect(r7.code() == 7 && he::errorCode(r7) == "entry.refused.overrides_registered", "E14-A02",
                 "registered mode refuses test overrides: " + r7.brief());
    }
    {
        // condition 10 on the required key of the analysis input (steps.json cells, read once an adapter is found)
        const fs::path nc = work / "no-cells" / "out";
        std::error_code ec;
        fs::create_directories(nc.parent_path(), ec);
        fs::copy(baseRun.out(), nc, fs::copy_options::recursive, ec);
        mgh::writeBytes(nc / "steps.json", stepsDoc(baseRun, root, 1, "", false));
        const auto r = he::Run(a, work / "unused", "E14").evidence(
            {"entry", "analyze", "--entry", "E14", "--run", nc.string(), "--mode", "dry"});
        c.expect(r.code() == 5 && he::errorCode(r) == "entry.validation.missing_key" &&
                     he::contains(he::errorMessage(r), "cells") && he::contains(he::errorMessage(r), "steps.json"),
                 "E14-A03", "condition 10: steps.json without its cell list exits 5 naming key and file: " + r.brief());
    }
    {
        const auto again = he::Run(a, work / "unused", "E14").evidence(
            {"entry", "analyze", "--entry", "E14", "--run", baseRun.out().string(), "--mode", "dry"});
        c.expect(again.code() == 0 && base.env.hasDoc && again.hasDoc &&
                     he::dump(*he::at(again.doc, "result")) == he::dump(*he::at(base.env.doc, "result")),
                 "E14-A04", "the same recorded folder analysed twice gives identical results");
    }
    {
        // a changed kept run manifest is a technical failure, read as absent
        const fs::path kd = work / "kept-changed" / "out";
        std::error_code ec;
        fs::create_directories(kd.parent_path(), ec);
        fs::copy(work / "real-kept" / "out", kd, fs::copy_options::recursive, ec);
        const fs::path k = kd / "inputs" / "timeout-none-run-0.json";
        mgh::writeBytes(k, hb::readText(k) + " ");
        const auto r = he::Run(a, work / "unused", "E14").evidence(
            {"entry", "analyze", "--entry", "E14", "--run", kd.string(), "--mode", "dry", "--test-overrides",
             (work / "real-kept" / "overrides.json").string()});
        bool tf = false;
        const JsonValue* t = r.hasDoc ? he::at(r.doc, "result.technical_failures") : nullptr;
        for (std::size_t i = 0; t && i < t->items.size(); ++i) tf = tf || he::str(t->items[i].find("reason")) == "kept_file.hash_mismatch";
        c.expect(r.code() == 0 && tf && coverage(he::result(r))["timeout|none"] == "unobservable:provider_class", "E14-A05",
                 "a changed kept run manifest is a technical failure, read as absent: " + r.brief());
    }
    // the row O10 refusals on the base folder, on recorded call 2 (the first provider request, cell timeout|none)
    he::o10Group(c, a, baseRun, "E14", "dry", 2, "E14-O10");

    he::manifestCheck(c, a, "e14", "E14-A06");

    // E14-032..035: AC4 the registered entry through the repository's runner on a planted root (dry run, never of record)
    if (!(a.hasDevBin() && fs::is_regular_file(a.devBin / exe("midigenesis_ws")))) {
        std::printf("skip: AC4 real-entry dry run needs midigenesis_ws, which this build (Qt-free core) does not have\n");
        return c.done();
    }
    he::EntryRoot er(a, work / "entry-root", "E14");
    std::optional<JsonValue> dry;
    const auto rr = er.run(dry);
    // the catalog this build reports, read as the analysis reads it: `entry step --step grid` on the dry run's own
    // recorded catalog call
    const auto gs = he::Run(a, work / "unused", "E14").evidence(
        {"entry", "step", "--entry", "E14", "--step", "grid", "--run", er.out().string(), "--mode", "dry"});
    const JsonValue* gr = he::result(gs);
    const JsonValue* adapter = gr ? gr->find("adapter") : nullptr;
    std::vector<std::pair<std::string, std::vector<std::string>>> calls;
    {
        const std::string att = hb::readText(er.out() / "attempts.jsonl");
        std::size_t s = 0;
        while (s < att.size()) {
            const auto e = att.find('\n', s);
            const auto v = he::parse(att.substr(s, e == std::string::npos ? std::string::npos : e - s));
            s = e == std::string::npos ? att.size() : e + 1;
            if (v && he::str(v->find("kind")) == "call")
                calls.emplace_back(he::str(v->find("program")), he::strings(v->find("args")));
        }
    }
    const bool first = calls.empty() || (calls[0].first == "midigenesis_ws" && calls[0].second == std::vector<std::string>{"--help"});
    const auto cov = coverage(dry ? &*dry : nullptr);
    const std::string detail = " " + er.freezeMessage() + hb::tail(rr.out, 400) + " " + hb::tail(rr.err, 400);
    if (he::isNull(adapter) || he::isNull(adapter->find("policy_option"))) {
        const std::string want = he::isNull(adapter) ? "no_provider_command" : "no_policy_parameter";
        std::set<std::string> st;
        for (const auto& [cell, s] : cov) st.insert(s);
        c.expect(dry && he::str(dry->find("outcome")) == "not_estimable" && cov.size() == 21 && st == std::set<std::string>{want},
                 "E14-032", "AC4 catalog without a usable provider command (" + want + ") -> not_estimable, 21 cells:" + detail);
        c.expect(calls.size() == 1 && first, "E14-033",
                 "AC4 the catalog is the only studio call: " + std::to_string(calls.size()) + " " + gs.brief());
    } else {
        const std::string out = dry ? he::str(dry->find("outcome")) : std::string();
        c.expect(dry && (out == "support" || out == "contrary" || out == "not_estimable") && calls.size() > 1 && first,
                 "E14-034", "AC4 provider command " + he::str(adapter->find("command")) + " with " +
                                he::str(adapter->find("policy_option")) + ": the grid is measured (" +
                                std::to_string(calls.size()) + " calls):" + detail);
    }
    const std::string text = hb::readText(er.out() / "result.json");
    c.expect(!text.empty() && !he::contains(text, "\"prompt\"") && !he::contains(text, "\"reply\"") &&
                 !he::contains(text, "\"transcript\""),
             "E14-035", "FR-009 no prompt or reply text");
    return c.done();
}
