// MG-3080 (review RR19-0014, CTest backlog.rr19_0014.ac01 and backlog.rr19_0014.ac01_host): the cost block of
// `studio audit export`. Unpriced charges only have an upper bound if there is a defensible reservation ceiling; zero
// approvals makes cost per approval undefined; no new call or observed saving.
//   ac1   five planted audits: every cost cell equals the hand-written answer key, the rule checker accepts each, and
//         four planted faults (a bound without a ceiling, a cost per approval at zero approvals, a known total that
//         counts an unknown call, a saving field) are each rejected.
//   host  the shipped Qt-free studio host: the cost block of a planted audit equals its key, no saving field, and bad
//         reservations (a seq not in the audit, a repeated seq, a negative ceiling) exit 2 with studio.usage.reservations.
// Offline: hand-built audits, no provider, 0 USD.
// Usage: mg_core_tests mg3080_audit_cost_check ac1 | host <midigenesis_studio_core> <work dir>
#include "mg_test_main.h"

#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <functional>
#include <map>
#include <optional>
#include <sstream>
#include <string>
#include <vector>
#ifndef _WIN32
#include <sys/wait.h>
#endif

#include "midigenesis/ai/audit.h"
#include "midigenesis/ai/audit_cost.h"
#include "midigenesis/ai/budget.h"
#include "midigenesis/core/json.h"

namespace {
using namespace mg;
using namespace mg::ai;
namespace fs = std::filesystem;

int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}

const char* kPriced = "m-priced";  // 3 USD per million input tokens, 15 per million output tokens
const char* kUnpriced = "m-unpriced";

PriceTable prices() {
    PriceTable t;
    ModelPrice p;
    p.model = kPriced;
    p.inputPerMTok = 3.0;
    p.outputPerMTok = 15.0;
    (void)t.set(p);
    return t;
}

AuditRecord call(int seq, const std::string& cls, const std::string& model, bool reported) {
    AuditRecord r;
    r.seq = seq;
    r.provider = cls == "mock" ? "scripted-mock" : "claude";
    r.providerKind = cls == "mock" ? "mock" : "claude";
    r.mock = cls == "mock";
    r.providerClass = cls;
    r.model = model;
    r.stopReason = reported ? "end_turn" : "unknown";
    if (!reported) {
        r.failureCode = "net.timeout";
        r.failureKind = "timeout";
    }
    r.usage.reported = reported;
    if (reported) {
        r.usage.inputTokens = 1000000;  // priced: 3.0 + 1.5 = 4.5 USD
        r.usage.outputTokens = 100000;
    }
    return r;
}

SessionAudit audit(std::vector<AuditRecord> records, bool accepted) {
    SessionAudit a;
    a.sessionId = "mg3080";
    a.appVersion = "fixture";
    a.createdUtc = "2026-01-01T00:00:00.000Z";
    a.records = std::move(records);
    if (accepted) a.acceptedScoreHash = std::string(64, 'a');
    return a;
}

// One expected cell: basis, usd (nullopt: null) and upper bound (nullopt: null).
struct Cell {
    int seq;
    const char* basis;
    std::optional<double> usd, bound;
};
struct Key {
    const char* name;
    SessionAudit audit;
    std::map<int, double> ceilings;
    double usdKnown;
    int known, upper, unbounded, used, unused;
    std::optional<double> bound;
    int approvals;
    std::optional<double> perApproval;
    const char* reason;
    std::optional<double> perApprovalBound;
    std::vector<Cell> cells;
};

std::vector<Key> answerKey() {
    const std::optional<double> none;
    std::vector<Key> k;
    k.push_back({"mock only, nothing accepted", audit({call(1, "mock", "mock-model", true), call(2, "mock", "mock-model", false)}, false), {},
                 0.0, 2, 0, 0, 0, 0, 0.0, 0, none, "no approvals", none,
                 {{1, "known", 0.0, 0.0}, {2, "known", 0.0, 0.0}}});
    k.push_back({"priced cloud and mock, accepted", audit({call(1, "cloud", kPriced, true), call(2, "mock", "mock-model", true)}, true), {},
                 4.5, 2, 0, 0, 0, 0, 4.5, 1, 4.5, "", 4.5,
                 {{1, "known", 4.5, 4.5}, {2, "known", 0.0, 0.0}}});
    const std::vector<AuditRecord> mixed = {call(1, "cloud", kPriced, true), call(2, "cloud", kUnpriced, true), call(3, "cloud", kPriced, false)};
    k.push_back({"unpriced and failed calls without ceilings, accepted", audit(mixed, true), {},
                 4.5, 1, 0, 2, 0, 0, none, 1, none, "cost unknown", none,
                 {{1, "known", 4.5, 4.5}, {2, "unbounded", none, none}, {3, "unbounded", none, none}}});
    k.push_back({"the same with reservation ceilings (one on a known call)", audit(mixed, true), {{1, 9.0}, {2, 0.5}, {3, 0.25}},
                 4.5, 1, 2, 0, 2, 1, 5.25, 1, none, "cost unknown", 5.25,
                 {{1, "known", 4.5, 4.5}, {2, "upper_bound", none, 0.5}, {3, "upper_bound", none, 0.25}}});
    // MG-5035: a call refused before it was sent costs 0, and the amount set aside for it is unused; one that may have gone out stays open.
    AuditRecord refused = call(1, "cloud", kPriced, false), doubtful = refused;
    refused.failureKind = "consent_required";
    refused.failureCode = "consent.required";
    k.push_back({"a refused call beside an answered one", audit({refused, call(2, "cloud", kPriced, true)}, true), {{1, 9.0}},
                 4.5, 2, 0, 0, 0, 1, 4.5, 1, 4.5, "", 4.5,
                 {{1, "known", 0.0, 0.0}, {2, "known", 4.5, 4.5}}});
    k.push_back({"a doubtful call beside an answered one", audit({doubtful, call(2, "cloud", kPriced, true)}, true), {},
                 4.5, 1, 0, 1, 0, 0, none, 1, none, "cost unknown", none,
                 {{1, "unbounded", none, none}, {2, "known", 4.5, 4.5}}});
    k.push_back({"empty audit", audit({}, false), {}, 0.0, 0, 0, 0, 0, 0, 0.0, 0, none, "no approvals", none, {}});
    return k;
}

bool same(const Json& v, const std::optional<double>& want) {
    if (!want) return v.isNull();
    return v.isNumber() && std::fabs(v.asDouble() - *want) <= 1e-9;
}
bool hasSaving(const Json& j) {
    if (j.isObject()) {
        for (const auto& [k, v] : j.asObject())
            if (k.find("saving") != std::string::npos || hasSaving(v)) return true;
    } else if (j.isArray()) {
        for (const auto& v : j.asArray())
            if (hasSaving(v)) return true;
    }
    return false;
}

// Cell by cell against the key.
std::vector<std::string> keyProblems(const Json& c, const Key& k) {
    std::vector<std::string> p;
    auto need = [&](bool ok, const std::string& what) { if (!ok) p.push_back(what); };
    need(same(c["usd_known"], k.usdKnown), "usd_known");
    need(c["calls_known"].asInt(-1) == k.known && c["calls_upper_bound"].asInt(-1) == k.upper && c["calls_unbounded"].asInt(-1) == k.unbounded, "basis counts");
    need(c["ceilings_used"].asInt(-1) == k.used && c["ceilings_unused"].asInt(-1) == k.unused, "ceiling counts");
    need(same(c["usd_upper_bound"], k.bound), "usd_upper_bound");
    need(c["approvals"].asInt(-1) == k.approvals, "approvals");
    need(same(c["usd_per_approval"], k.perApproval), "usd_per_approval");
    need(c["usd_per_approval_reason"].isString() && c["usd_per_approval_reason"].asString() == k.reason, "usd_per_approval_reason");
    need(same(c["usd_per_approval_upper_bound"], k.perApprovalBound), "usd_per_approval_upper_bound");
    const Json& cells = c["calls"];
    need(cells.isArray() && cells.size() == k.cells.size(), "number of call cells");
    for (std::size_t i = 0; cells.isArray() && i < cells.size() && i < k.cells.size(); ++i) {
        const Json& x = cells.asArray()[i];
        const Cell& w = k.cells[i];
        const std::string at = "call " + std::to_string(w.seq);
        need(x["seq"].asInt(-1) == w.seq, at + " seq");
        need(x["basis"].asString() == w.basis, at + " basis");
        need(same(x["usd"], w.usd), at + " usd");
        need(same(x["usd_upper_bound"], w.bound), at + " usd_upper_bound");
    }
    return p;
}

// The acceptance rules, independent of the key.
std::vector<std::string> ruleProblems(const Json& c, const std::map<int, double>& ceilings) {
    std::vector<std::string> p;
    double known = 0;
    bool anyUnbounded = false;
    for (const Json& x : c["calls"].isArray() ? c["calls"].asArray() : JsonArray{}) {
        const int seq = static_cast<int>(x["seq"].asInt());
        const std::string basis = x["basis"].asString();
        const auto ceiling = ceilings.find(seq);
        if (basis == "known") {
            if (!x["usd"].isNumber()) p.push_back("a known call without a cost");
            else known += x["usd"].asDouble();
        } else if (basis == "upper_bound") {
            if (ceiling == ceilings.end() || !same(x["usd_upper_bound"], ceiling->second))
                p.push_back("call " + std::to_string(seq) + " has an upper bound without its reservation ceiling");
            if (!x["usd"].isNull()) p.push_back("a bounded call with a cost");
        } else if (basis == "unbounded") {
            anyUnbounded = true;
            if (!x["usd"].isNull() || !x["usd_upper_bound"].isNull()) p.push_back("an unbounded call with a number");
        } else {
            p.push_back("unknown basis " + basis);
        }
    }
    if (!same(c["usd_known"], known)) p.push_back("usd_known is not the sum of the known calls");
    if (anyUnbounded && !c["usd_upper_bound"].isNull()) p.push_back("a session upper bound with an unbounded call");
    if (c["approvals"].asInt(-1) == 0 &&
        (!c["usd_per_approval"].isNull() || !c["usd_per_approval_upper_bound"].isNull() || c["usd_per_approval_reason"].asString() != "no approvals"))
        p.push_back("a cost per approval at zero approvals");
    if (hasSaving(c)) p.push_back("a saving is reported");
    return p;
}

Json copyOf(const Json& j) { return Json::parse(j.dump()).value(); }
Json withCell(const Json& c, int seq, const std::function<void(Json&)>& edit) {
    Json out = copyOf(c);
    Json cells = Json::array();
    for (const Json& x : c["calls"].asArray()) {
        Json y = copyOf(x);
        if (y["seq"].asInt() == seq) edit(y);
        cells.push(y);
    }
    out["calls"] = cells;
    return out;
}

int ac1() {
    const PriceTable table = prices();
    std::vector<Json> blocks;
    const auto key = answerKey();
    for (const Key& k : key) {
        const Json c = auditCostReview(k.audit, table, k.ceilings).toJson();
        blocks.push_back(c);
        for (const auto& p : keyProblems(c, k)) check(false, std::string(k.name) + ": cell differs from the key: " + p);
        for (const auto& p : ruleProblems(c, k.ceilings)) check(false, std::string(k.name) + ": " + p);
        check(auditCostReview(k.audit, table, k.ceilings).toJson().dump() == c.dump(), std::string(k.name) + ": deterministic");
    }
    // Planted faults, each on a real block, each must be rejected by the rules.
    const Json bounded = withCell(blocks[2], 2, [](Json& x) { x["basis"] = "upper_bound"; x["usd_upper_bound"] = Json(0.1); });
    check(!ruleProblems(bounded, key[2].ceilings).empty(), "planted: an unpriced call given a bound without a ceiling is rejected");
    Json perApproval = copyOf(blocks[0]);
    perApproval["usd_per_approval"] = Json(0.0);
    perApproval["usd_per_approval_reason"] = "";
    check(!ruleProblems(perApproval, key[0].ceilings).empty(), "planted: a cost per approval at zero approvals is rejected");
    Json counted = copyOf(blocks[3]);
    counted["usd_known"] = Json(4.75);  // the 0.25 ceiling counted as spent
    check(!ruleProblems(counted, key[3].ceilings).empty(), "planted: a known total that counts an unknown call is rejected");
    Json saving = copyOf(blocks[1]);
    saving["observed_saving_usd"] = Json(1.0);
    check(!ruleProblems(saving, key[1].ceilings).empty(), "planted: a saving field is rejected");
    return 0;
}

// ---- host ----
struct Run {
    int exit = -1;
    std::string out;
};
std::string q(const fs::path& p) { return "\"" + p.string() + "\""; }
Run run(const std::string& exe, const std::string& args, const fs::path& errFile) {
    Run r;
    const std::string cmd = "\"" + exe + "\" " + args + " 2>" + q(errFile);
#ifdef _WIN32
    FILE* p = _popen(("\"" + cmd + "\"").c_str(), "r");
#else
    FILE* p = popen(cmd.c_str(), "r");
#endif
    if (!p) return r;
    char buf[4096];
    while (std::fgets(buf, sizeof buf, p)) r.out += buf;
#ifdef _WIN32
    r.exit = _pclose(p);
#else
    const int status = pclose(p);
    r.exit = WIFEXITED(status) ? WEXITSTATUS(status) : -1;
#endif
    return r;
}
void writeFile(const fs::path& p, const std::string& text) {
    std::ofstream f(p, std::ios::binary | std::ios::trunc);
    f << text;
}

Json request(const fs::path& auditFile, const fs::path& out, const std::map<int, double>& ceilings, bool repeatFirst = false) {
    Json req = Json::object();
    req["command"] = "audit export";
    Json params = Json::object();
    params["audit"] = auditFile.string();
    params["out"] = out.string();
    Json p = Json::object();
    p["model"] = kPriced;
    p["input_per_mtok"] = Json(3.0);
    p["output_per_mtok"] = Json(15.0);
    params["prices"] = Json(JsonArray{p});
    Json list = Json::array();
    for (const auto& [seq, usd] : ceilings) {
        Json e = Json::object();
        e["seq"] = Json(seq);
        e["usd_ceiling"] = Json(usd);
        list.push(e);
        if (repeatFirst) {
            list.push(e);
            repeatFirst = false;
        }
    }
    params["reservations"] = list;
    req["params"] = params;
    return req;
}

int host(const std::string& exe, const fs::path& work) {
    std::error_code ec;
    fs::remove_all(work, ec);
    fs::create_directories(work / "out", ec);
    const fs::path errFile = work / "stderr.txt";
    const Key k = answerKey()[3];
    const fs::path auditFile = work / "audit.json";
    writeFile(auditFile, auditToJson(k.audit).dump());

    const fs::path good = work / "good.json";
    writeFile(good, request(auditFile, work / "out" / "a.jsonl", k.ceilings).dump());
    const Run r = run(exe, "studio audit export --request " + q(good) + " --json", errFile);
    auto env = Json::parse(r.out);
    check(r.exit == 0 && env.ok(), "export exits 0 with a JSON envelope (exit " + std::to_string(r.exit) + ")");
    if (env.ok()) {
        const Json& c = env.value()["result"]["cost"];
        for (const auto& p : keyProblems(c, k)) check(false, "host: cell differs from the key: " + p);
        for (const auto& p : ruleProblems(c, k.ceilings)) check(false, "host: " + p);
        check(!hasSaving(env.value()), "host: no saving anywhere in the result");
    }
    struct Bad {
        const char* name;
        std::map<int, double> ceilings;
        bool repeat;
    };
    for (const Bad& b : {Bad{"a seq not in the audit", {{99, 1.0}}, false}, Bad{"a repeated seq", {{2, 0.5}}, true},
                         Bad{"a negative ceiling", {{2, -0.5}}, false}}) {
        const fs::path out = work / "out" / "bad.jsonl";
        const fs::path file = work / "bad.json";
        writeFile(file, request(auditFile, out, b.ceilings, b.repeat).dump());
        const Run bad = run(exe, "studio audit export --request " + q(file) + " --json", errFile);
        auto e = Json::parse(bad.out);
        const std::string code = e.ok() ? e.value()["error"]["code"].asString() : "";
        check(bad.exit == 2 && (code == "studio.usage.reservations" || code == "studio.usage.params"),
              std::string("host: ") + b.name + " exits 2 (exit " + std::to_string(bad.exit) + ", code " + code + ")");
        check(!fs::exists(out), std::string("host: ") + b.name + ": nothing written");
    }
    return 0;
}
}  // namespace

MG_TEST_MAIN_ARGS(mg3080_audit_cost_check, int argc, char** argv) {
    const std::string which = argc > 1 ? argv[1] : "";
    int rc = 2;
    if (which == "ac1") rc = ac1();
    else if (which == "host" && argc > 3) rc = host(argv[2], argv[3]);
    else std::printf("usage: mg3080_audit_cost_check ac1 | host <midigenesis_studio_core> <work dir>\n");
    if (rc == 2) return 2;
    if (failures) {
        std::printf("mg3080_audit_cost_check %s: %d FAIL\n", which.c_str(), failures);
        return 1;
    }
    std::printf("mg3080_audit_cost_check %s: OK\n", which.c_str());
    return 0;
}
