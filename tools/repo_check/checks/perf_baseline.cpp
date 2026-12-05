// perf-baseline (CTest perf.studio_baseline_checker, perf.studio_baseline_record; perf.studio_baseline_smoke calls it
// with --smoke): MG-542 studio performance baseline reports (schema mg.studio.baseline.v1), ported from
// scripts/perf_baseline_check.py with the same rules, order and messages (MG-852, R6-276).
//   mg_repo_check perf-baseline REPORT [REPORT ...] [--baseline | --smoke]
//   mg_repo_check perf-baseline --selftest FIXTURE_DIR
//     --baseline  a recorded baseline: build_config must be Release and every journey needs reps >= 10
//     --smoke     a CTest smoke report: any configuration, reps >= 1 (default)
// Exit 0 valid ("perf_baseline_check: OK n=<reports>"), 1 violations (one "ERROR <file>: <reason>" line each),
// 2 unreadable file. Offline; reads only the given files.
#include "perf_report.h"

namespace mg::repo_check {
namespace {

using namespace perf;

const std::vector<std::string> kJourneys = {"paint", "edit", "save", "open", "generate", "playback"};
const std::vector<std::string> kMetaStr = {"cpu", "os", "compiler", "qt", "build_config", "platform", "revision",
                                           "timestamp_utc"};
constexpr const char* kSchema = "mg.studio.baseline.v1";

bool isHex64(const Value& v) {
    if (!v.isStr() || v.str().size() != 64) return false;
    return std::all_of(v.str().begin(), v.str().end(), [](char c) { return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'); });
}

// ^\d{4}-\d{2}-\d{2}T\d{2}:\d{2}:\d{2}Z$ (\d: any Unicode decimal digit in Python; ASCII digits here).
bool isTimestamp(const std::string& s) {
    const std::string shape = "dddd-dd-ddTdd:dd:ddZ";
    std::string t = s;
    if (!t.empty() && t.back() == '\n') t.pop_back();  // `$` also matches before a final newline
    if (t.size() != shape.size()) return false;
    for (std::size_t i = 0; i < shape.size(); ++i)
        if (shape[i] == 'd' ? !(t[i] >= '0' && t[i] <= '9') : t[i] != shape[i]) return false;
    return true;
}

std::vector<std::string> checkReport(const Value& data, bool baseline) {
    std::vector<std::string> errs;
    if (!data.isObj()) return {"report is not a JSON object"};
    if (!py::eq(get(data, "schema"), S(kSchema))) errs.push_back(std::string("schema must be ") + kSchema);
    Value meta = get(data, "metadata");
    if (!meta.isObj()) {
        errs.push_back("metadata missing");
        meta = Value::object();
    }
    for (const auto& key : kMetaStr)
        if (!nonEmptyStr(get(meta, key))) errs.push_back("metadata." + key + " missing or empty");
    if (get(meta, "revision").isStr() && get(meta, "revision").str().find(' ') != std::string::npos)
        errs.push_back("metadata.revision contains spaces");
    if (get(meta, "timestamp_utc").isStr() && !isTimestamp(get(meta, "timestamp_utc").str()))
        errs.push_back("metadata.timestamp_utc is not YYYY-MM-DDTHH:MM:SSZ");
    if (!isPyInt(get(meta, "logical_processors")) || getOr(meta, "logical_processors", I(0)).real() < 1)
        errs.push_back("metadata.logical_processors must be >= 1");
    if (!isPyInt(get(meta, "physical_memory_bytes")) || getOr(meta, "physical_memory_bytes", I(0)).real() <= 0)
        errs.push_back("metadata.physical_memory_bytes must be > 0");
    for (const char* key : {"load_before", "load_after"}) {
        const Value& v = get(meta, key);
        if (!isNum(v) || !(0.0 <= v.real() && v.real() <= 1.0))
            errs.push_back(std::string("metadata.") + key + " must be a number in 0..1");
    }
    if (!get(meta, "loaded_host").isBool()) {
        errs.push_back("metadata.loaded_host must be a boolean");
    } else if (isNum(get(meta, "load_before")) && isNum(get(meta, "load_after"))) {
        const bool expect = get(meta, "load_before").real() > 0.5 || get(meta, "load_after").real() > 0.5;
        if (get(meta, "loaded_host").boolean() != expect)
            errs.push_back("metadata.loaded_host disagrees with the load samples (threshold 0.5)");
    }
    if (baseline && !py::eq(get(meta, "build_config"), S("Release"))) errs.push_back("a baseline must come from a Release build");

    Value journeys = get(data, "journeys");
    if (!journeys.isArr()) {
        errs.push_back("journeys missing");
        journeys = Value::array();
    }
    std::vector<Value> names;
    for (const auto& j : journeys.items())
        if (j.isObj()) names.push_back(get(j, "name"));
    const auto count = [&](const Value& n) {
        return std::count_if(names.begin(), names.end(), [&](const Value& x) { return py::eq(x, n); });
    };
    for (const auto& name : kJourneys) {
        const auto c = count(S(name));
        if (c != 1) errs.push_back("journey " + name + " must appear exactly once (found " + std::to_string(c) + ")");
    }
    for (const auto& name : names)
        if (!inStrs(name, kJourneys)) errs.push_back("unknown journey " + py::repr(name));
    for (const auto& j : journeys.items()) {
        if (!j.isObj()) {
            errs.push_back("journey entry is not an object");
            continue;
        }
        const std::string n = py::str(getOr(j, "name", S("?")));
        if (!nonEmptyStr(get(j, "description"))) errs.push_back("journey " + n + ": description missing");
        if (!py::eq(get(j, "status"), S("ok"))) {
            errs.push_back("journey " + n + ": status " + py::repr(get(j, "status")) + ": " +
                           py::str(getOr(j, "error", S("no error text"))));
            continue;
        }
        const Value& reps = get(j, "reps");
        const int need = baseline ? 10 : 1;
        if (!isPyInt(reps) || reps.real() < need) errs.push_back("journey " + n + ": reps must be >= " + std::to_string(need));
        if (!isPyInt(get(j, "warmup")) || get(j, "warmup").real() < 0) errs.push_back("journey " + n + ": warmup must be >= 0");
        const Value p50 = get(j, "p50_ms"), p95 = get(j, "p95_ms"), mx = get(j, "max_ms"), mean = get(j, "mean_ms");
        if (!(isNum(p50) && isNum(p95) && isNum(mx) && isNum(mean))) {
            errs.push_back("journey " + n + ": p50_ms, p95_ms, max_ms, mean_ms must be numbers");
        } else {
            if (!(0 <= p50.real() && p50.real() <= p95.real() && p95.real() <= mx.real()))
                errs.push_back("journey " + n + ": requires 0 <= p50 <= p95 <= max (" + py::str(p50) + ", " + py::str(p95) +
                               ", " + py::str(mx) + ")");
            if (mean.real() > mx.real() || mean.real() < 0) errs.push_back("journey " + n + ": mean must lie in 0..max");
        }
        for (const char* k : {"peak_working_set_bytes", "peak_private_bytes"})
            if (!isPyInt(get(j, k)) || get(j, k).real() <= 0)
                errs.push_back("journey " + n + ": " + k + " must be a positive integer");
        if (!isHex64(get(j, "output_hash"))) errs.push_back("journey " + n + ": output_hash must be 64 lowercase hex characters");
    }
    if (anyPersonal(data)) errs.push_back("report contains a personal path or e-mail address");
    return errs;
}

// Built at run time from the valid fixture so no tracked file holds a profile-like path.
std::string personalCase() { return std::string("C") + ":" + "\\" + "Users" + "\\" + "someone" + "\\" + "cpu"; }

const ReportSpec& spec() {
    static const ReportSpec s{
        "perf_baseline_check", "--baseline", "baseline", true, &checkReport,
        {{"baseline_valid.json", true, true},
         {"baseline_debug.json", true, false},
         {"baseline_missing_journey.json", false, false},
         {"baseline_bad_stats.json", false, false},
         {"baseline_missing_metadata.json", false, false}},
        [](const std::vector<Value>& reports) { return "perf_baseline_check: OK n=" + std::to_string(reports.size()); },
        [](const fs::path& dir) {
            int bad = 0;
            std::string kind;
            auto personal = loadReport(dir / "baseline_valid.json", kind);
            if (!personal) py::raise(py::ErrorKind::Value, "baseline_valid.json unreadable");
            personal->operator[]("metadata").set("cpu", S(personalCase()));
            for (const bool baseline : {false, true})
                if (checkReport(*personal, baseline).empty()) {
                    ++bad;
                    std::cout << "ERROR selftest personal path accepted\n";
                }
            return bad;
        },
        2};
    return s;
}

int run(const Context& ctx) { return runReport(spec(), ctx); }

void selfTest(Cases& c, const Context& ctx) {
    const auto journey = [](Value& v, const char* name) -> Value& {
        for (auto& j : v["journeys"].items())
            if (py::eq(get(j, "name"), S(name))) return j;
        py::raise(py::ErrorKind::Key, name);
    };
    reportSelfTest(c, ctx, spec(), "baseline_valid.json",
                   {{"p95-above-max", [&](Value& v) { journey(v, "paint").set("p95_ms", F(9.5)); }, false,
                     "requires 0 <= p50 <= p95 <= max"},
                    {"debug-baseline", [](Value& v) { v["metadata"].set("build_config", S("Debug")); }, true,
                     "a baseline must come from a Release build"},
                    {"too-few-reps", [&](Value& v) { journey(v, "save").set("reps", I(3)); }, true, "reps must be >= 10"},
                    {"loaded-host-hidden", [](Value& v) { v["metadata"].set("load_after", F(0.9)); }, false,
                     "loaded_host disagrees"},
                    {"personal-path", [](Value& v) { v["metadata"].set("cpu", S(personalCase())); }, false,
                     "personal path"},
                    {"failed-journey", [&](Value& v) { journey(v, "open").set("status", S("failed")); }, false,
                     "status 'failed'"}});
}

}  // namespace

MG_REPO_CHECK(perf_baseline, "perf-baseline", "MG-542 studio performance baseline reports (schema mg.studio.baseline.v1)",
              run, selfTest);

}  // namespace mg::repo_check
