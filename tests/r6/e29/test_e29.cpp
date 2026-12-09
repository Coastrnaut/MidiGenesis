// MG-976 (Round 7 HD) research.r6_e29: the E29 loop vs best-of-N analysis, fixture-fed. Converted from test_e29.py
// (assertion map specs/976-mg-976-convert-entry-tests-e02-e06-e17-e29-e59-e43/evidence/test_e29.assertion-map.md).
// Each planted case of the old simulated studio host (L better, tie, O better, a seed-insensitive set, no `studio auto
// run`, a seam id read by the loop, identical L and R traces, a crash, the recorded-plan stratum) becomes a run folder
// built here with tests/harness/entry_run.h in the step list's call order (scripts/experiments/e29/analysis.py: per
// brief x seed a fresh workspace per run; `auto run`, `auto log`, the song export and `auto curve` for L, R, G, S, the
// O singles and L24; the rerun census; the recorded-plan stratum) and is fed to `mg_evidence entry analyze --entry E29
// --mode dry` as a subprocess. The planted traces follow the old host's rules; its per-(brief, seed) note outcomes
// (random.Random(f"{brief}|{seed}"), share 0.35 satisfied) are drawn from the first bytes of sha256("brief|seed")
// instead. Overrides: SONG_IDS (8 briefs) and CASES 6, as the old test set them. No studio process runs. Offline only,
// never of record.
//   mg_core_tests r6_e29 --mg-evidence EXE --repo DIR --work DIR [--mutate e29_<group>-inv-<n>]
#include "files.h"
#include "entry_run.h"
#include "mg_test_main.h"

#include <algorithm>
#include <cctype>
#include <map>
#include <cstdio>
#include <optional>
#include <set>
#include <sstream>
#include <string>
#include <vector>

namespace fs = std::filesystem;
using namespace mgh::entry;
using mgh::JsonValue;

namespace {

const std::vector<long long> kSeeds = {1, 2, 3};
const std::vector<std::string> kPlanChecks = {"brief.tempo", "brief.metre", "brief.length", "brief.sections"};
const char* const kStopD = "{\"patience\":2,\"margin\":0.01,\"max_iterations\":8}";
const char* const kStopTrace = "{\"patience\":8,\"margin\":0,\"max_iterations\":8}";
const char* const kOverrides =
    "{\"SONG_IDS\":[\"main-01\",\"main-02\",\"main-03\",\"main-04\",\"main-05\",\"main-06\",\"main-07\",\"main-08\"],\"CASES\":6}";

// Mutation run (MG-966 driver, evidence/mutants-e29.txt): `--mutate NAME` changes one planted input the way the old
// test's mutated copy changes its simulated host, so both must fail. Empty: the unmutated baseline.
std::string g_mutate;

std::vector<std::string> briefs() {
    std::vector<std::string> b;
    for (int n = 1; n <= 8; ++n) {
        char s[16];
        std::snprintf(s, sizeof s, "main-%02d", n);
        b.push_back(s);
    }
    return b;
}

struct Note {
    bool key = false, fit = false;
    bool all() const { return key && fit; }
};

// The planted note-level outcome (key, chord fit) of the realisation of `brief` at `seed` (old `single`).
Note single(const std::string& brief, long long seed, bool flat) {
    const std::string h = mgh::sha256Hex(flat ? brief : brief + "|" + std::to_string(seed));
    return {std::stoi(h.substr(0, 2), nullptr, 16) < 90, std::stoi(h.substr(2, 2), nullptr, 16) < 90};
}

struct Case {
    std::string name, mode = "L_better";
    bool seam = false, recorded = false;
    std::string crash;           // brief|seed|arm flag whose `auto run` crashes
    bool firstRunNoRun = false;  // condition 10: the first `auto run` result lacks `run`
};

struct Rec {
    int run = 0, log = 0;
    bool evals = false;
    std::string error;
    bool withImport = true;
    std::string json() const {
        std::vector<std::pair<std::string, std::string>> m = {{"run", std::to_string(run)},
                                                              {"log", log ? std::to_string(log) : "null"},
                                                              {"evals", evals ? "true" : "false"},
                                                              {"error", error.empty() ? "null" : q(error)}};
        if (withImport) m.push_back({"import", "0"});
        return obj(m);
    }
};

struct Trace {
    std::vector<std::string> evals;
    int lastFailed = 0;
};

// The old simulated host (Sim) over a planted run folder: every studio call is recorded in the step list's order.
class Host {
public:
    Host(RunFolder& run, const Case& cs) : run_(run), cs_(cs) {}

    std::string evaluation(const std::string& brief, long long seed, const Note& n, const std::string& idx, int& failed) const {
        std::vector<std::string> checks = {obj({{"id", q("brief.key")}, {"satisfied", n.key ? "true" : "false"}}),
                                           obj({{"id", q("chord_fit.bass")}, {"satisfied", n.fit ? "true" : "false"}})};
        for (const auto& c : kPlanChecks) checks.push_back(obj({{"id", q(c)}, {"satisfied", "true"}}));
        if (cs_.seam)
            checks.push_back(obj({{"id", q(g_mutate == "e29_guards-inv-1" ? "seam.other_jump" : "seam.energy_jump")}, {"satisfied", "true"}}));
        failed = (n.key ? 0 : 1) + (n.fit ? 0 : 1);
        const int total = static_cast<int>(checks.size());
        const std::string rev = brief + "|" + std::to_string(seed) + "|" + idx + "|" + (n.key ? "1" : "0") + (n.fit ? "1" : "0");
        return obj({{"revision", q(rev)}, {"checks", list(checks)}, {"satisfied_hard", std::to_string(total - failed)},
                    {"hard_total", std::to_string(total)}, {"failed_distance", std::to_string(failed)}, {"guard_flagged", "false"},
                    {"seams", obj({{"energy_jump", "0.25"}, {"density_jump", "0.5"}})}});
    }

    Trace trace(const std::string& brief, const std::string& arm, long long seed, int budget, bool stop) const {
        const bool flat = cs_.mode == "flat";
        Trace t;
        int failed = 0;
        if (arm == "single") {
            t.evals.push_back(evaluation(brief, seed, single(brief, seed, flat), "0", failed));
            t.lastFailed = failed;
            return t;
        }
        const int cap = stop ? std::min(budget, 8 + 1) : budget;
        bool resample = arm == "resample" || ((arm == "loop" || arm == "greedy") && cs_.mode == "tie");
        if (arm == "resample" && cs_.mode == "same_lr") resample = false;
        const bool repairs = cs_.mode != "O_better" && g_mutate != "e29_primary-inv-1";
        Note n = single(brief, seed, flat);
        for (int i = 0; i < cap; ++i) {
            if (i) {
                if (resample) n = single(brief, seed + i, flat);
                else if (repairs && !n.all()) (n.key ? n.fit : n.key) = true;
            }
            t.evals.push_back(evaluation(brief, seed, n, resample ? std::to_string(i) : "L" + std::to_string(i), failed));
            t.lastFailed = failed;
            if (n.all()) break;
        }
        return t;
    }

    // run_arm of the step list: auto run, auto log, the song export, auto curve.
    Rec runArm(const std::string& ws, const std::string& brief, const std::string& arm, long long seed, int budget,
               const char* stop, bool withImport) {
        static const std::map<std::string, std::string> flag = {{"L", "loop"}, {"R", "resample"}, {"G", "greedy"}, {"S", "single"}};
        const std::string f = flag.at(arm);
        std::vector<std::string> args = {"auto", "run", "--project", ws, "--provider", "offline", "--plan",
                                         "tests/fixtures/r6/main/songs/" + brief + ".mgl", "--brief",
                                         "tests/fixtures/r6/main/sidecars/" + brief + ".targets.json", "--budget",
                                         "{\"evaluations\": " + std::to_string(budget) + "}", "--arm", f, "--seed", std::to_string(seed)};
        if (arm != "S") {
            args.push_back("--stop");
            args.push_back(stop);
        }
        Rec rec;
        rec.withImport = withImport;
        if (cs_.mode == "no_command") {
            rec.run = run_.call({args, "2", envErr("studio.usage.unknown_command")});
            rec.error = "studio.usage.unknown_command";
            return rec;
        }
        if (cs_.crash == brief + "|" + std::to_string(seed) + "|" + f) {
            rec.run = run_.raw(args, "3221225477", "");
            return rec;
        }
        const int n = ++runs_[ws];
        const Trace t = trace(brief, f, seed, budget, arm != "S");
        std::vector<std::pair<std::string, std::string>> res = {{"run", std::to_string(n)},
                                                                {"branch", q("auto/run-" + std::to_string(n))},
                                                                {"outcome", q(t.lastFailed == 0 ? "satisfied" : "max_iterations")}};
        if (cs_.firstRunNoRun && !noRunPlanted_) {
            res.erase(res.begin());
            noRunPlanted_ = true;
        }
        rec.run = run_.ok(args, obj(res));
        std::vector<std::string> records;
        for (std::size_t i = 0; i < t.evals.size(); ++i) {
            records.push_back(obj({{"step", obj({{"kind", q("check")}, {"evaluation", t.evals[i]}})}}));
            if (i + 1 < t.evals.size() && f != "resample")
                records.push_back(obj({{"step", obj({{"kind", q("locate")}, {"fault", obj({{"code", q("auto.note.chord_fit")}})}})}}));
        }
        rec.log = run_.ok({"auto", "log", "--project", ws, "--run", std::to_string(n)}, obj({{"records", list(records)}}));
        rec.evals = !t.evals.empty();
        run_.ok({"export", "--project", ws, "--branch", "auto/run-" + std::to_string(n), "--format", "mid", "--out", ws + "-export",
                 "--overwrite"},
                obj({{"outcome", q("exported")}}));
        std::vector<std::string> points(t.evals.size(), "{}");
        run_.ok({"auto", "curve", "--project", ws, "--run", std::to_string(n)}, obj({{"points", list(points)}}));
        return rec;
    }

private:
    RunFolder& run_;
    const Case& cs_;
    std::map<std::string, int> runs_;
    bool noRunPlanted_ = false;
};

bool ok(const Rec& r) { return r.log != 0 && r.evals; }

// Builds the run folder the step list records for one case and returns it.
fs::path build(const fs::path& work, const Case& cs) {
    RunFolder run(work, "case-" + cs.name);
    Host host(run, cs);
    const std::string ctx = obj({{"seeds", "[1,2,3]"}, {"fallback_active", "false"}, {"dry_run", "true"}});
    auto head = [&]() {
        return std::vector<std::pair<std::string, std::string>>{
            {"schema", q("mg.entry.steps/1")}, {"run_id", q(run.runId())}, {"entry", q("E29")}, {"context", ctx}};
    };
    struct CellRec {
        std::string brief;
        long long seed;
        std::vector<std::pair<std::string, std::string>> arms;
    };
    std::vector<CellRec> cells;
    for (const auto& b : briefs()) {
        for (const long long s : kSeeds) {
            CellRec c{b, s, {}};
            auto cell = [&](const std::string& arm, int budget, const char* stop, const std::string& tag, long long seed) {
                const std::string ws = "ws-" + b + "-" + std::to_string(seed) + "-" + arm + "-" + tag;
                return host.runArm(ws, b, arm, seed, budget, stop, true);
            };
            Rec last;
            for (const char* arm : {"L", "R", "G", "S"}) {
                last = cell(arm, std::string(arm) == "S" ? 1 : 12, kStopD, "main", s);
                c.arms.push_back({arm, last.json()});
            }
            if (cs.mode == "no_command") {
                auto h = head();
                h.push_back({"early", obj({{"kind", q("no_command")}, {"brief", q(b)}, {"seed", std::to_string(s)},
                                           {"status", q("refused: studio.usage.unknown_command")}})});
                run.steps(obj(h));
                run.finish();
                return run.dir();
            }
            std::vector<std::string> o;
            Rec prev = last;
            for (int i = 1; i < 12; ++i) {
                if (!ok(prev)) break;
                prev = cell("S", 1, nullptr, "o" + std::to_string(i), s + i);
                o.push_back(prev.json());
            }
            c.arms.push_back({"O", list(o)});
            c.arms.push_back({"L24", cell("L", 24, kStopTrace, "trace", s).json()});
            cells.push_back(c);
        }
    }
    std::vector<std::string> census;
    for (std::size_t i = 0; i < cells.size(); i += 10) {
        const std::string ws = "ws-" + cells[i].brief + "-" + std::to_string(cells[i].seed) + "-L-rerun";
        census.push_back(host.runArm(ws, cells[i].brief, "L", cells[i].seed, 24, kStopD, true).json());
    }
    std::string recorded = obj({{"absent_reason", q("recorded sources absent from this checkout (1); no cell is synthesised")}});
    if (cs.recorded) {  // the old fake corpus: c1 bindable, c2 unbindable, c3 plan sha256 mismatch
        const std::string label = "opus 2026-12-01";
        std::vector<std::string> rows, excluded;
        Rec l = host.runArm("rec-ws-0", "main-01", "L", 7, 12, kStopD, false);
        std::vector<std::string> singles;
        for (int i = 0; i < 12; ++i) singles.push_back(host.runArm("rec-ws-0", "main-01", "S", 7 + i, 1, nullptr, false).json());
        rows.push_back(obj({{"provider", q("claude")}, {"label", q(label)}, {"status", q("bindable")}, {"import", "0"}, {"L", l.json()},
                            {"singles", list(singles)}}));
        rows.push_back(obj({{"provider", q("claude")}, {"label", q(label)}, {"status", q("not_accepted")}}));
        const bool mismatch = g_mutate != "e29_recorded-inv-1";
        rows.push_back(obj({{"provider", q("claude")}, {"label", q(label)}, {"status", q(mismatch ? "excluded" : "not_accepted")}}));
        if (mismatch) excluded.push_back(q("c3"));
        recorded = obj({{"absent_reason", "null"}, {"rows", list(rows)}, {"excluded", list(excluded)}});
    }
    std::vector<std::string> cellsJ;
    for (const auto& c : cells) cellsJ.push_back(obj({{"brief", q(c.brief)}, {"seed", std::to_string(c.seed)}, {"arms", obj(c.arms)}}));
    auto h = head();
    h.push_back({"cells", list(cellsJ)});
    h.push_back({"census", list(census)});
    h.push_back({"recorded", recorded});
    run.steps(obj(h));
    run.finish();
    return run.dir();
}

JsonValue readJson(const fs::path& p) {
    try {
        return mgh::parseJson(mgh::readBytes(p));
    } catch (const std::exception&) {
        return JsonValue();
    }
}

std::set<std::string> strSet(const JsonValue* v) {
    std::set<std::string> s;
    if (v)
        for (const auto& x : v->items) s.insert(x.text);
    return s;
}

// The modules a Python file imports (`import a, b` and `from a import ...`), top-level names.
std::set<std::string> imports(const std::string& py) {
    std::set<std::string> names;
    std::istringstream in(py);
    std::string l;
    while (std::getline(in, l)) {
        if (l.rfind("import ", 0) == 0) {
            std::string rest = l.substr(7);
            rest = rest.substr(0, rest.find('#'));
            std::istringstream parts(rest);
            std::string p;
            while (std::getline(parts, p, ',')) {
                const std::size_t a = p.find_first_not_of(" \t");
                if (a == std::string::npos) continue;
                p = p.substr(a);
                names.insert(p.substr(0, p.find_first_of(" .\t\r")));
            }
        } else if (l.rfind("from ", 0) == 0) {
            const std::string m = l.substr(5);
            names.insert(m.substr(0, m.find_first_of(" .\t")));
        }
    }
    return names;
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_e29, int argc, char** argv) {
    const fs::path exe = option(argc, argv, "--mg-evidence");
    const fs::path repo = option(argc, argv, "--repo");
    const fs::path work = option(argc, argv, "--work");
    g_mutate = option(argc, argv, "--mutate");
    if (exe.empty() || repo.empty() || work.empty()) {
        std::fprintf(stderr, "usage: r6_e29 --mg-evidence EXE --repo DIR --work DIR\n");
        return 2;
    }
    fs::remove_all(work);
    fs::create_directories(work);
    mgh::Report c("r6_e29");
    const std::string ov = overridesFile(work, "e29", kOverrides);
    try {
        // ---- block 1: registered constants through the single source (describe)
        const Evidence dsc = describe(exe, "E29");
        const JsonValue* k = at(dsc.doc, "result.constants");
        c.check(dsc.code() == 0 && size(at(k, "SONG_IDS.value")) == 24 && same(at(k, "BUDGET.value"), "12") &&
                    same(at(k, "TRACE_BUDGET.value"), "24") && same(at(k, "N_O.value"), "12") && same(at(k, "CASES.value"), "48") &&
                    same(at(k, "CENSUS_MIN.value"), "5"),
                "E29-01", "registered design: 24 briefs, budget 12/24, best-of-12, 48 cases: " + dsc.brief());

        // ---- block 2: L better (US1 AS1)
        const fs::path lb = build(work, {"L_better"});
        Evidence e = analyze(exe, "E29", lb, ov);
        const JsonValue* res = e.result();
        const JsonValue* p = at(res, "primary");
        c.check(str(at(res, "outcome")) == "support" && number(at(p, "estimate")) > 0 && number(at(p, "p_raw")) < 0.05 &&
                    same(at(p, "n_units"), "8") && number(at(p, "census_k")) >= 5,
                "E29-02", "US1-1 L reaches satisfaction earlier: support: " + e.brief());
        c.check(str(at(p, "method")) == "wilcoxon_signed_rank_exact" && size(at(p, "interval")) == 2 && p && p->find("mde"),
                "E29-03", "primary carries method, 95% interval and MDE");
        c.check([&] {
            const JsonValue* w = at(e.record(), "written");
            std::set<std::string> names;
            if (w)
                for (const auto& [n, v] : w->members) names.insert(n);
            return names == std::set<std::string>{"anytime-curves.json", "stop-rules.json", "repair-vs-resample.json",
                                                  "objective-seam-ids.json", "raw.json", "traces.jsonl"};
        }(), "E29-04", "result tables and traces written");
        const JsonValue curves = readJson(lb / "anytime-curves.json");
        bool mono = size(at(curves, "L")) == 12 && size(at(curves, "O")) == 12 &&
                    number(&at(curves, "L")->items.back()) >= number(&at(curves, "O")->items.front());
        if (mono)
            for (std::size_t i = 1; i < at(curves, "L")->items.size(); ++i)
                mono = mono && number(&at(curves, "L")->items[i - 1]) <= number(&at(curves, "L")->items[i]) + 1e-12;
        c.check(mono, "E29-05", "anytime curves: best-so-far is monotone per arm");
        int oCells = 0, oTwelve = 0;
        {
            std::istringstream in(mgh::readBytes(lb / "traces.jsonl"));
            std::string l;
            while (std::getline(in, l)) {
                if (l.empty()) continue;
                const JsonValue t = mgh::parseJson(l);
                if (str(t.find("arm")) != "O") continue;
                ++oCells;
                oTwelve += same(t.find("evaluations"), "12") && str(t.find("status")) == "ok";
            }
        }
        c.check(oCells == 24 && oTwelve == 24, "E29-06",
                "O is 12 single runs per cell at seeds s..s+11: " + std::to_string(oTwelve) + " of " + std::to_string(oCells));
        const JsonValue stops = readJson(lb / "stop-rules.json");
        const std::set<std::string> want = {"fixed-1", "fixed-2", "fixed-3", "fixed-4", "fixed-8", "patience-1-0.0", "patience-3-0.01", "D", "oracle"};
        std::set<std::string> names;
        if (const JsonValue* rows = at(stops, "rows"))
            for (const auto& r : rows->items) names.insert(str(r.find("rule")));
        c.check(std::includes(names.begin(), names.end(), want.begin(), want.end()) && names.size() == 13, "E29-07",
                "US2-3 stop-rule table has the 13 registered rules: " + std::to_string(names.size()));
        c.check(same(at(stops, "rerun_census.cells"), "3") && same(at(stops, "rerun_census.reproduced"), "3"), "E29-08",
                "US2-3 10% rerun census reproduces the traces");
        const JsonValue fc = readJson(lb / "repair-vs-resample.json");
        bool contrast = size(at(fc, "cases")) > 0;
        if (const JsonValue* cs = at(fc, "cases"))
            for (const auto& x : cs->items) contrast = contrast && str(x.find("label")) == "contrast";
        c.check(same(at(fc, "n"), "6") && contrast && number(at(fc, "mcnemar.b_l_only")) >= 1 && size(at(fc, "restored_per_round.l")) == 4,
                "E29-09", "failed-constraint cases: L restores by round 2, per-round shares: " + canonical(fc).substr(0, 300));
        const JsonValue* g = at(res, "secondary.guards");
        const JsonValue seamFile = readJson(lb / "objective-seam-ids.json");
        c.check(g && same(at(seamFile, "objective_seam_ids"), canonical(*at(g, "objective_seam_ids"))) &&
                    same(at(seamFile, "guard_ids"), canonical(*at(g, "guard_ids"))) && seamFile.members.size() == 2,
                "E29-11", "FR-006 objective-seam-ids.json beside the result lists the seam ids and the guard ids");
        const std::set<std::string> guardIds = strSet(at(g, "guard_ids"));
        c.check(size(at(g, "objective_seam_ids")) == 0 && guardIds.count("seam.energy_jump") && guardIds.count("recurrence.exact_ceiling"),
                "E29-12", "guard report without loop seam ids");
        c.check(number(member(at(res, "secondary.faults.L"), "auto.note.chord_fit")) > 0 &&
                    str(at(res, "secondary.recorded_plan_stratum.outcome")) == "not_estimable",
                "E29-13", "fault counts per code; recorded stratum not_estimable without sources (US3 AS1)");
        std::string lower = res ? canonical(*res) : std::string();
        std::transform(lower.begin(), lower.end(), lower.begin(), [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
        std::set<std::string> secIds;
        if (const JsonValue* s = at(res, "secondaries"))
            for (const auto& x : s->items) secIds.insert(str(x.find("id")));
        c.check(secIds == std::set<std::string>{"L-R", "L-G", "L-S", "repair_vs_resample.mcnemar"} && p && !p->find("p_less") &&
                    !contains(lower, "holm"),
                "E29-14", "secondaries L-R, L-G, L-S and the McNemar test carry one raw p each under an id; no adjusted value");

        // ---- block 3: tie, O better, seed-insensitive set, no `auto run` (US1 AS2..AS5)
        e = analyze(exe, "E29", build(work, {"tie", "tie"}), ov);
        res = e.result();
        c.check(str(at(res, "outcome")) == "null" && near(at(res, "primary.estimate"), 0.0, 0.0) && at(res, "primary.mde"), "E29-15",
                "US1-2 equal AUC: null with MDE: " + e.brief());
        e = analyze(exe, "E29", build(work, {"O_better", "O_better"}), ov);
        c.check(str(at(e.result(), "outcome")) == "contrary", "E29-16", "US1-3 O above L: contrary: " + e.brief());
        e = analyze(exe, "E29", build(work, {"flat", "flat"}), ov);
        res = e.result();
        c.check(str(at(res, "outcome")) == "not_estimable" && contains(str(at(res, "reason")), "not testable on this fixture set") &&
                    same(at(res, "primary.census_k"), "0"),
                "E29-17", "US1-4 census k < 5: not testable: " + e.brief());
        e = analyze(exe, "E29", build(work, {"no_command", "no_command"}), ov);
        res = e.result();
        c.check(str(at(res, "outcome")) == "not_estimable" && contains(str(at(res, "reason")), "auto run") && size(at(res, "coverage")) > 0,
                "E29-18", "US1-5 no studio auto run: not_estimable with coverage: " + e.brief());

        // ---- block 4: seam id read by the loop, identical L and R, a crash (US2 AS1, AS2, AS4)
        Case seam{"seam"};
        seam.seam = true;
        e = analyze(exe, "E29", build(work, seam), ov);
        g = at(e.result(), "secondary.guards");
        const std::set<std::string> gi = strSet(at(g, "guard_ids"));
        c.check(same(at(g, "objective_seam_ids"), "[\"seam.energy_jump\"]") && !gi.count("seam.energy_jump") && gi.count("seam.density_jump"),
                "E29-19", "US2-1 a seam id read by the loop is listed and dropped from the guard report: " + e.brief());
        const fs::path sl = build(work, {"same_lr", "same_lr"});
        e = analyze(exe, "E29", sl, ov);
        const JsonValue fs2 = readJson(sl / "repair-vs-resample.json");
        c.check(same(at(fs2, "n"), "6") && same(at(fs2, "by_construction"), "6") && same(at(fs2, "mcnemar.b_l_only"), "0") &&
                    same(at(fs2, "mcnemar.c_r_only"), "0"),
                "E29-20", "US2-2 identical L and R traces are by_construction: " + canonical(fs2).substr(0, 300));
        Case crash{"crash"};
        crash.crash = g_mutate == "e29_crash-inv-1" ? "main-02|2|resample" : "main-02|2|loop";
        const fs::path cr = build(work, crash);
        e = analyze(exe, "E29", cr, ov);
        res = e.result();
        bool l2 = false;
        if (const JsonValue* cov = at(res, "coverage"))
            for (const auto& x : cov->items)
                l2 = l2 || (str(x.find("brief")) == "main-02" && same(x.find("seed"), "2") && str(x.find("arm")) == "L" &&
                            str(x.find("status")) == "excluded");
        c.check(l2, "E29-21", "US2-4 a crash is excluded and listed (main-02 seed 2, arm L)");
        // C13 (amendment (h)): the raw table of the crash case keeps the failed unit as a technical failure row, and its
        // preregistered specification (seed mean, Wilcoxon: the Hodges-Lehmann shift of the per-brief seed means over the
        // ok rows) gives the frozen estimate to 1e-12
        const JsonValue raw = readJson(cr / "raw.json");
        bool failedRow = false;
        std::vector<std::string> order;
        std::map<std::string, std::vector<double>> byUnit;
        if (const JsonValue* rows = at(raw, "rows"))
            for (const auto& r : rows->items) {
                const std::string u = str(r.find("unit"));
                failedRow = failedRow || (u == "main-02" && str(r.find("status")) == "technical_failure");
                const JsonValue* v = at(&r, "values.O");
                if (str(r.find("status")) != "ok" || !v || isNull(v)) continue;
                if (!byUnit.count(u)) order.push_back(u);
                byUnit[u].push_back(number(v));
            }
        std::vector<double> means, walsh;
        for (const auto& u : order) {
            double s = 0;
            for (const double x : byUnit[u]) s += x;
            means.push_back(s / static_cast<double>(byUnit[u].size()));
        }
        for (std::size_t i = 0; i < means.size(); ++i)
            for (std::size_t j = i; j < means.size(); ++j) walsh.push_back((means[i] + means[j]) / 2);
        std::sort(walsh.begin(), walsh.end());
        const double hl = walsh.empty() ? -1e9
                                        : (walsh.size() % 2 ? walsh[walsh.size() / 2] : (walsh[walsh.size() / 2 - 1] + walsh[walsh.size() / 2]) / 2);
        c.check(str(at(raw, "schema")) == "mg.multiverse.raw/1" && same(at(raw, "preregistered.aggregation"), "\"seed_mean\"") &&
                    same(at(raw, "preregistered.test"), "\"wilcoxon\"") && failedRow && near(at(res, "primary.estimate"), hl, 1e-12) &&
                    member(at(e.record(), "written"), "raw.json") != nullptr,
                "E29-22", "C13 E29: raw.json written, the failed brief kept as a technical_failure row, baseline identity " +
                              std::to_string(hl) + ": " + canonical(raw).substr(0, 300));

        // ---- block 5: the recorded-plan stratum (US3 AS2, AS3)
        Case rc{"recorded"};
        rc.recorded = true;
        e = analyze(exe, "E29", build(work, rc), ov);
        const JsonValue* rs = at(e.result(), "secondary.recorded_plan_stratum");
        c.check(str(at(rs, "outcome")) == "descriptive" && same(at(rs, "excluded"), "[\"c3\"]"), "E29-23",
                "US3-2 sha256 mismatch excluded and listed: " + e.brief());
        const JsonValue* grp = member(at(rs, "groups"), "claude|opus 2026-12-01");
        c.check(same(at(grp, "itt_cells"), "3") && same(at(grp, "per_protocol_cells"), "1") && at(grp, "mean_auc_l") &&
                    !isNull(at(grp, "mean_auc_l")),
                "E29-24", "US3-3 ITT and per-protocol counts apart, labelled with model and date");

        // ---- block 6 (row O10, section 5.5): the five refusals and the call-log difference
        for (const auto& [reason, what] : std::vector<std::pair<std::string, int>>{{"recorded.hash_mismatch", 0}, {"recorded.missing", 1},
                                                                                     {"recorded.unlisted", 2}}) {
            const fs::path d = build(work, {"o10-" + reason});
            const std::string call = d.string() + "/" + RunFolder::callPath(1);
            if (what == 0) mgh::writeBytes(call, "{}");
            else if (what == 1) fs::remove(call);
            else {
                const std::string idx = mgh::readBytes(d / "recorded/index.jsonl");
                mgh::writeBytes(d / "recorded/index.jsonl", idx.substr(idx.find('\n') + 1));
            }
            e = analyze(exe, "E29", d, ov);
            bool found = false;
            if (const JsonValue* tf = at(e.record(), "technical_failures"))
                for (const auto& t : tf->items) found = found || (str(t.find("reason")) == reason && str(t.find("source")) == "recorded_input");
            c.check(e.code() == 0 && found, "E29-O10-" + reason, reason + " -> technical failure: " + e.brief());
        }
        {
            const fs::path d = build(work, {"o10-no_manifest"});
            fs::remove(d / "recorded/index.jsonl");
            e = analyze(exe, "E29", d, ov);
            c.check(e.code() == 7 && e.errorCode() == "entry.refused.recorded.no_manifest", "E29-O10-no_manifest",
                    "recorded.no_manifest refuses the analysis: " + e.brief());
            const fs::path o = build(work, {"o10-other_run"});
            std::string st = mgh::readBytes(o / "steps.json");
            st.replace(st.find("\"run_id\":\"r1\""), 13, "\"run_id\":\"r2\"");
            mgh::writeBytes(o / "steps.json", st);
            e = analyze(exe, "E29", o, ov);
            c.check(e.code() == 7 && e.errorCode() == "entry.refused.recorded.other_run", "E29-O10-other_run",
                    "recorded.other_run refused: " + e.brief());
        }
        {
            RunFolder rf(work, "o10-calllog");
            for (const char* a : {"a", "b", "c", "a"}) rf.ok({a}, "{}");
            rf.finish();
            const Evidence extra = callLog(exe, rf, {expectedCall({"a"}), expectedCall({"b"}), expectedCall({"c"})});
            RunFolder ro(work, "o10-reordered");
            for (const char* a : {"b", "a", "c"}) ro.ok({a}, "{}");
            ro.finish();
            const Evidence reord = callLog(exe, ro, {expectedCall({"a"}), expectedCall({"b"}), expectedCall({"c"})});
            c.check(str(at(extra.doc, "result.difference.kind")) == "extra" && str(at(reord.doc, "result.difference.kind")) == "reordered",
                    "E29-O10-calls", "planted extra and reordered calls give their record: " + extra.brief() + " | " + reord.brief());
        }

        // ---- block 7 (condition 10, condition 5): a missing required key names the key and the recorded file; the
        // planted raise of the old analysis (an `auto run` result without `run`, KeyError) ends the run too
        {
            Case nr{"cond10-run"};
            nr.firstRunNoRun = true;
            e = analyze(exe, "E29", build(work, nr), ov);
            c.check(e.code() == 5 && e.errorCode() == "entry.validation.missing_key" && contains(e.errorMessage(), "run") &&
                        contains(e.errorMessage(), RunFolder::callPath(1)),
                    "E29-C10", "an auto run result without `run` fails naming the key and file: " + e.brief());
            const std::string raiseOv = overridesFile(work, "e29-raise", "{\"__raise\":\"KeyError\"}");
            e = analyze(exe, "E29", lb, raiseOv);
            c.check(e.code() == 1 && e.errorCode() == "entry.analysis_error" && contains(e.errorMessage(), "KeyError"), "E29-C5",
                    "planted raise -> entry.analysis_error KeyError (runner: not_run analysis_error): " + e.brief());
        }
        // ---- block 8: the step list imports no network or process module
        {
            const std::set<std::string> modNames = imports(mgh::readBytes(repo / "scripts/experiments/e29/analysis.py"));
            std::string banned;
            for (const char* m : {"socket", "subprocess", "urllib", "http", "requests", "asyncio", "ssl",
                                  g_mutate == "e29_offline-inv-1" ? "json" : "ssl"})
                if (modNames.count(m)) banned += std::string(" ") + m;
            c.check(banned.empty(), "E29-25", "no network or process module imported:" + banned);
        }
        // ---- block 9: the experiment registration is unchanged (freeze check on the repository)
        const Evidence fz = runEvidence(exe, {"freeze", "check", "--root", repo.string()});
        c.check(fz.code() == 0, "E29-FRZ", "freeze check: " + fz.brief());
    } catch (const std::exception& ex) {
        c.check(false, "E29-EXC", std::string("exception: ") + ex.what());
    }
    // ---- block 8 (T027): the registration pin. scripts/experiments/frozen.json is byte-unchanged (sha256 of its LF
    // form, so a CRLF checkout gives the same hash); a registration change fails here before any run of record.
    try {
        std::string fz = mgh::readBytes(repo / "scripts" / "experiments" / "frozen.json");
        for (std::size_t i = fz.find("\r\n"); i != std::string::npos; i = fz.find("\r\n", i)) fz.erase(i, 1);
        c.check(mgh::sha256Hex(fz) == "114bbf643b63d7b5922b4a37fafb8ed3c270192d780125c323ed65e300f11f77", "E29-B8",
                "frozen.json pinned by sha256 (LF form): " + mgh::sha256Hex(fz));
    } catch (const std::exception& ex) {
        c.check(false, "E29-B8", std::string("frozen.json unreadable: ") + ex.what());
    }
    return c.finish();
}
