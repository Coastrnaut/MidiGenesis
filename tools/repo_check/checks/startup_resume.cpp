// startup-resume (CTest perf.startup_resume_checker, perf.startup_resume_record; perf.startup_resume_smoke calls it with
// --smoke): MG-550 startup/resume reports (schema mg.startup.resume.v1), ported from scripts/startup_resume_check.py
// with the same rules, order and messages (MG-852, R6-276).
//   mg_repo_check startup-resume REPORT [--record | --smoke]
//   mg_repo_check startup-resume --selftest FIXTURE_DIR
//     --record  song160, notes100k, notes1m x 5 operations, 5 runs, Release build
//     --smoke   any subset of cases (default)
// The report states measured times only: no row may carry a target or pass/fail speed label. An operation that failed
// is a row with status "failed" and its error (a finding, kept in the record), never a measured success.
// Exit 0 valid ("startup_resume_check: OK rows=<n>"), 1 violations (one "ERROR ..." line each), 2 unreadable.
#include <set>

#include "perf_report.h"

namespace mg::repo_check {
namespace {

using namespace perf;

constexpr const char* kSchema = "mg.startup.resume.v1";
const std::vector<std::string> kCases = {"song160", "notes100k", "notes1m"};
const std::vector<std::string> kOps = {"open", "open_after_unclean", "import_mgproj", "import_smf", "import_archive"};
const std::vector<std::string> kOpens = {"open", "open_after_unclean"};
const std::set<std::string> kPhases = {"lock", "database", "head", "recovery_scan", "recovery", "session_start", "services"};
const std::vector<std::string> kMetaStr = {"cpu", "os", "compiler", "qt", "build_config", "timestamp_utc"};
const std::vector<std::string> kForbidden = {"target_ms", "meets", "pass", "promised"};

// _rank(vals, q): nearest rank (1-based ceil(q * n), clamped to 1..n) of the sorted values.
Value rank(const std::vector<Value>& vals, double q) {
    std::vector<Value> s = vals;
    std::stable_sort(s.begin(), s.end(), [](const Value& a, const Value& b) { return a.real() < b.real(); });
    const long long n = static_cast<long long>(s.size());
    const long long k = std::min(std::max(1LL, static_cast<long long>(std::ceil(q * static_cast<double>(n)))), n);
    return s[static_cast<std::size_t>(k - 1)];
}

std::vector<std::string> checkReport(const Value& data, bool record) {
    std::vector<std::string> errs;
    if (!data.isObj() || !py::eq(get(data, "schema"), S(kSchema))) return {std::string("schema must be ") + kSchema};
    const Value& meta = dictOrEmpty(get(data, "metadata"));
    for (const auto& k : kMetaStr)
        if (!nonEmptyStr(get(meta, k))) errs.push_back("metadata." + k + " missing");
    if (!get(meta, "loaded_host").isBool()) errs.push_back("metadata.loaded_host must be a boolean");
    const Value& runsV = get(meta, "runs");
    std::optional<Value> runs = runsV;
    if (!isPyInt(runsV) || runsV.real() < 1) {
        errs.push_back("metadata.runs must be >= 1");
        runs.reset();
    }
    if (record && (!runs || !py::eq(*runs, I(5)) || !py::eq(get(meta, "build_config"), S("Release"))))
        errs.push_back("a recorded report needs 5 runs from a Release build");
    std::vector<Value> rows;
    if (get(data, "rows").isArr())
        for (const auto& r : data["rows"].items())
            if (r.isObj()) rows.push_back(r);
    std::vector<std::pair<Value, Value>> keys;
    for (const auto& r : rows) keys.emplace_back(get(r, "case"), get(r, "operation"));
    std::vector<std::string> cases;
    if (record) {
        cases = kCases;
    } else {
        std::set<std::string> seen;
        for (const auto& k : keys)
            if (inStrs(k.first, kCases)) seen.insert(k.first.str());
        cases.assign(seen.begin(), seen.end());
    }
    if (cases.empty()) errs.push_back("no rows");
    for (const auto& c : cases)
        for (const auto& op : kOps) {
            const auto n = std::count_if(keys.begin(), keys.end(),
                                         [&](const auto& k) { return py::eq(k.first, S(c)) && py::eq(k.second, S(op)); });
            if (n != 1) errs.push_back("row " + c + "/" + op + " must appear exactly once");
        }
    for (const auto& r : rows) {
        const std::string name = py::str(get(r, "case")) + "/" + py::str(get(r, "operation"));
        if (!inStrs(get(r, "case"), kCases) || !inStrs(get(r, "operation"), kOps)) {
            errs.push_back("unknown row " + name);
            continue;
        }
        for (const auto& k : r.keys())
            if (std::any_of(kForbidden.begin(), kForbidden.end(), [&](const std::string& f) { return k.find(f) != std::string::npos; }))
                errs.push_back(name + ": '" + k + "' - the report states measured times only");
        const Value& ms = get(r, "runs_ms");
        const bool msOk = ms.isArr() && !ms.items().empty() &&
                          std::all_of(ms.items().begin(), ms.items().end(), [](const Value& x) { return isNum(x) && x.real() >= 0; }) &&
                          !(runs && !py::eq(I(static_cast<long long>(ms.size())), *runs));
        if (!msOk) {
            errs.push_back(name + ": runs_ms needs one non-negative time per run");
            continue;
        }
        for (const auto& [key, q] : std::vector<std::pair<std::string, double>>{{"p50_ms", 0.5}, {"p95_ms", 0.95}}) {
            const Value want = rank(ms.items(), q);
            if (!isNum(get(r, key)) || std::fabs(r[key].real() - want.real()) > 0.002)
                errs.push_back(name + ": " + key + " must be the nearest-rank value of runs_ms (" + py::str(want) + ")");
        }
        double mx = ms.items().front().real();
        for (const auto& x : ms.items()) mx = std::max(mx, x.real());
        if (!isNum(get(r, "max_ms")) || std::fabs(r["max_ms"].real() - mx) > 0.002) errs.push_back(name + ": max_ms must be the largest run");
        const Value& status = get(r, "status");
        const Value lenMs = I(static_cast<long long>(ms.size()));
        if (!inStrs(status, {"ok", "failed"})) {
            errs.push_back(name + ": status must be ok or failed");
        } else if (status.str() == "ok" && !py::eq(get(r, "effects_verified"), lenMs)) {
            errs.push_back(name + ": status ok requires every run to pass its effect check");
        } else if (status.str() == "failed" &&
                   (!nonEmptyStr(get(r, "error")) || py::eq(get(r, "effects_verified"), lenMs))) {
            errs.push_back(name + ": a failed row names its error and has failed effect checks");
        }
        const Value& ph = get(r, "phases_median_ms");
        if (inStrs(get(r, "operation"), kOpens)) {
            bool phOk = ph.isObj() && ph.size() > 0;
            if (phOk)
                for (std::size_t i = 0; i < ph.keys().size(); ++i)
                    if (!kPhases.count(ph.keys()[i]) || !isNum(ph.values()[i]) || ph.values()[i].real() < 0) phOk = false;
            if (!phOk) {
                errs.push_back(name + ": phases_median_ms needs non-negative times for known phases");
            } else if (py::eq(get(r, "operation"), S("open_after_unclean")) && !ph.contains("recovery")) {
                errs.push_back(name + ": an open after an unclean session must include the recovery phase");
            }
        } else if (!ph.isNull()) {
            errs.push_back(name + ": phases are reported for opens only");
        }
    }
    if (anyPersonal(data)) errs.push_back("report contains a personal path or e-mail address");
    return errs;
}

const ReportSpec& spec() {
    static const ReportSpec s{"startup_resume_check", "--record", "record", false, &checkReport,
                              {{"startup_resume_valid.json", true, true},
                               {"startup_resume_missing_row.json", false, false},
                               {"startup_resume_bad_p95.json", false, false},
                               {"startup_resume_promised.json", false, false},
                               {"startup_resume_no_recovery.json", false, false}},
                              [](const std::vector<Value>& r) { return "startup_resume_check: OK rows=" + lenOf(r.front(), "rows"); },
                              nullptr, 0};
    return s;
}

int run(const Context& ctx) { return runReport(spec(), ctx); }

Value& row(Value& v, const char* c, const char* op) {
    for (auto& r : v["rows"].items())
        if (py::eq(get(r, "case"), S(c)) && py::eq(get(r, "operation"), S(op))) return r;
    py::raise(py::ErrorKind::Key, std::string(c) + "/" + op);
}

void selfTest(Cases& c, const Context& ctx) {
    reportSelfTest(c, ctx, spec(), "startup_resume_valid.json",
                   {{"speed-label", [](Value& v) { row(v, "song160", "open").set("meets_target", B(true)); }, false,
                     "the report states measured times only"},
                    {"p95-understated",
                     [](Value& v) {
                         Value& r = row(v, "notes1m", "open");
                         r.set("p95_ms", F(r["p95_ms"].real() / 2.0));
                     },
                     false, "p95_ms must be the nearest-rank value"},
                    {"failure-hidden-as-ok",
                     [](Value& v) {
                         Value& r = row(v, "song160", "import_smf");
                         r.set("effects_verified", I(r["effects_verified"].integer() - 1));
                     },
                     false, "status ok requires every run to pass"},
                    {"record-three-runs", [](Value& v) { v["metadata"].set("runs", I(3)); }, true,
                     "a recorded report needs 5 runs from a Release build"}});
}

}  // namespace

MG_REPO_CHECK(startup_resume, "startup-resume", "MG-550 startup/resume reports (schema mg.startup.resume.v1)", run, selfTest);

}  // namespace mg::repo_check
