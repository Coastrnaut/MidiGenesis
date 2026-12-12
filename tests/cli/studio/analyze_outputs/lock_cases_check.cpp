// MG-922 core.r7_lock_cases and core.r7_auto_trace.
// r7_lock_cases_check E06_CASES E60_CASES:
//  - the CPython random.Random port gives CPython 3.12's draws (vectors computed with CPython: string and int seeds,
//    getrandbits(32), getrandbits(64), randrange, shuffle);
//  - e06Cases() and e60Cases() equal the frozen cases.json files beside the experiments (the files make_cases() wrote),
//    as JSON documents (e06/e60 analyze() compares `frozen != make_cases()` the same way);
//  - counts 990 and 120, ids E06-0001.. and main-01#01..; casesSha256 is the sha256 of the compact dump, stable;
//  - e60Cases with other songs or per-class size changes the draw (seeded per workspace).
// r7_auto_trace_check: the E29 trace on hand-built `auto log` records: best-so-far by the lexicographic objective (a
// higher share with a worse objective is not best), padding to the budget, share 0.0 for a null note share, anytime AUC
// as a left-to-right mean, first_full, stop rule D (first full share; patience 2 margin 0.01; cap 8), a constant curve
// (auc = its value, stop at evaluation 3), no evaluation (auc, stop_at and first_full null), plan_ok_at_first and the
// census (distinct shares, seed_sensitive, by_construction vs contrast labels).
// Prints "<name>: OK". Offline.
#include "mg_test_main.h"

#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/analysis/auto_trace.h"
#include "midigenesis/analysis/lock_cases.h"
#include "midigenesis/analysis/py_random.h"
#include "midigenesis/core/project.h"

namespace {

using namespace mg;

int g_fail = 0;
void expect(bool ok, const std::string& what) {
    if (!ok) {
        std::fprintf(stderr, "FAIL: %s\n", what.c_str());
        ++g_fail;
    }
}

Json readJson(const char* path) {
    auto t = readText(path, 8u * 1024u * 1024u);
    if (!t.ok()) return Json();
    auto j = Json::parse(t.value());
    return j.ok() ? j.value() : Json();
}

Json check(const char* id, bool ok) {
    Json c = Json::object();
    c["id"] = id;
    c["satisfied"] = ok;
    return c;
}

// one `auto log` record: step {kind: check, evaluation {...}}
Json evalRecord(const char* revision, long long hard, double distance, std::vector<Json> checks, bool guard = false) {
    Json ev = Json::object();
    ev["revision"] = revision;
    ev["satisfied_hard"] = static_cast<std::int64_t>(hard);
    ev["failed_distance"] = distance;
    ev["guard_flagged"] = guard;
    Json cs = Json::array();
    for (auto& c : checks) cs.push(c);
    ev["checks"] = cs;
    Json step = Json::object();
    step["kind"] = "check";
    step["evaluation"] = ev;
    Json r = Json::object();
    r["step"] = step;
    return r;
}

Json otherRecord(const char* kind) {
    Json step = Json::object();
    step["kind"] = kind;
    Json r = Json::object();
    r["step"] = step;
    return r;
}

std::vector<Json> planChecks(bool ok) {
    return {check("brief.tempo", ok), check("brief.metre", true), check("brief.length", true), check("brief.sections", true)};
}

bool near(const Json& v, double x) { return v.isNumber() && std::fabs(v.asDouble() - x) < 1e-12; }

}  // namespace

MG_TEST_MAIN_ARGS(r7_lock_cases_check, int argc, char** argv) {
    using analysis::pyrandom::PyRandom;
    {
        PyRandom r(std::string("20261203|E06"));
        expect(r.getrandbits(32) == 1443476113ULL && r.getrandbits(32) == 2974067695ULL && r.getrandbits(32) == 636270456ULL, "string seed getrandbits(32)");
        expect(r.randrange(2147483648LL) == 335945844LL && r.randrange(10) == 3, "randrange after the draws");
        PyRandom i(std::uint64_t{42});
        expect(i.getrandbits(32) == 2746317213ULL && i.getrandbits(32) == 478163327ULL, "int seed draws");
        const std::uint64_t lo = i.getrandbits(32), hi = i.getrandbits(32);  // CPython getrandbits(64): low word first
        expect(((hi << 32) | lo) == 13679192365072849617ULL, "int seed getrandbits(64) as two 32-bit words");
        std::vector<int> x = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9};
        PyRandom(std::string("abc")).shuffle(x);
        expect(x == std::vector<int>({4, 3, 0, 9, 1, 2, 6, 5, 7, 8}), "shuffle");
    }
    expect(argc >= 3, "usage: r7_lock_cases_check E06_CASES E60_CASES");
    if (argc < 3) return 1;
    const Json e06 = analysis::e06Cases(), e60 = analysis::e60Cases();
    const Json f06 = readJson(argv[1]), f60 = readJson(argv[2]);
    expect(f06.isObject() && f60.isObject(), "the frozen cases.json files parse");
    expect(e06.dump() == f06.dump(), "e06Cases() equals scripts/experiments/e06/cases.json");
    expect(e60.dump() == f60.dump(), "e60Cases() equals scripts/experiments/e60/cases.json");
    expect(e06["cases"].size() == 990 && e60["cases"].size() == 120, "990 and 120 cases");
    expect(e06["cases"].asArray().front()["case"].asString() == "E06-0001" && e06["cases"].asArray().back()["case"].asString() == "E06-0990", "e06 ids");
    expect(e60["cases"].asArray().front()["case"].asString() == "main-01#01" && e60["cases"].asArray().back()["case"].asString() == "main-22#15", "e60 ids");
    const std::string s06 = analysis::casesSha256(e06);
    expect(s06.size() == 64 && s06 == sha256Hex(e06.dump()) && s06 == analysis::casesSha256(analysis::e06Cases()), "cases_sha256 of the compact dump, stable");
    expect(s06 != analysis::casesSha256(e60), "the two sets differ");
    const Json small = analysis::e60Cases({"main-02"}, 2);
    expect(small["cases"].size() == 6 && small["cases"].asArray()[1]["note_rank"].asInt() == 3, "e60 other songs and per-class size");
    expect(analysis::e60Cases({"main-01"})["cases"].dump() != analysis::e60Cases({"main-02"})["cases"].dump(), "the class order is seeded per workspace");
    if (g_fail) {
        std::fprintf(stderr, "r7_lock_cases_check: %d failure(s)\n", g_fail);
        return 1;
    }
    std::printf("r7_lock_cases_check: OK\n");
    return 0;
}

MG_TEST_MAIN(r7_auto_trace_check) {
    // improving run: e2 has share 1.0 but a worse objective than e1; e3 is the new best
    Json a = Json::array();
    a.push(otherRecord("plan"));
    {
        auto c1 = planChecks(true);
        c1.push_back(check("brief.key", true));
        c1.push_back(check("chord_fit.bar1", false));
        a.push(evalRecord("r1", 5, 2.0, c1));
        a.push(otherRecord("locate"));
        a.push(evalRecord("r2", 4, 1.0, {check("brief.key", true), check("chord_fit.bar1", true)}));
        a.push(evalRecord("r3", 6, 0.5, {check("brief.key", true), check("chord_fit.bar1", true)}, true));
    }
    const Json t = analysis::autoTrace(a, 5);
    expect(t["schema"].asString() == "mg.auto_trace/1" && t["budget"].asInt() == 5, "schema and budget");
    expect(t["evaluations"].size() == 3, "only check steps with an evaluation are evaluations");
    const auto& ev = t["evaluations"].asArray();
    expect(near(ev[0]["note_share"], 0.5) && ev[0]["note_failed"].size() == 1 && ev[0]["plan_ok"].asBool(), "e1 summary");
    expect(ev[0]["objective"].asArray()[0].asInt() == 5 && near(ev[0]["objective"].asArray()[1], -2.0), "objective (hard, -distance)");
    expect(ev[2]["guard_flagged"].asBool() && ev[1]["plan_ok"].asBool(), "guard flag; plan_ok with no plan check is true (all of none)");
    const auto& tr = t["trace"].asArray();
    expect(tr.size() == 5, "padded to the budget");
    const char* bestRev[] = {"r1", "r1", "r3", "r3", "r3"};
    const double share[] = {0.5, 0.5, 1.0, 1.0, 1.0};
    for (std::size_t i = 0; i < 5; ++i) {
        expect(tr[i]["best_so_far"].asString() == bestRev[i], "best_so_far " + std::to_string(i + 1));
        expect(near(tr[i]["share"], share[i]), "share " + std::to_string(i + 1));
        expect(tr[i]["stop_rule_fired"].asBool() == (i == 2), "stop rule D fires at the first full share");
    }
    expect(near(t["anytime_auc"], 0.8) && t["first_full"].asInt() == 3 && t["stop_at"].asInt() == 3, "auc, first_full, stop_at");
    expect(t["by_construction"]["plan_ok_at_first"].asBool(), "plan_ok_at_first");

    // constant curve: no note-level check (share 0.0), the tempo fails
    Json b = Json::array();
    b.push(evalRecord("q1", 3, 1.0, planChecks(false)));
    b.push(evalRecord("q2", 3, 1.0, planChecks(false)));
    const Json c = analysis::autoTrace(b, 4);
    expect(c["evaluations"].asArray()[0]["note_share"].isNull(), "null note share with no note-level check");
    expect(c["trace"].size() == 4 && near(c["anytime_auc"], 0.0) && c["first_full"].isNull(), "constant curve: auc 0.0, never full");
    expect(c["stop_at"].asInt() == 3 && c["trace"].asArray()[2]["stop_rule_fired"].asBool(), "constant curve: patience 2 stops at evaluation 3");
    expect(!c["by_construction"]["plan_ok_at_first"].asBool(), "plan not met at first");
    expect(c["trace"].asArray()[3]["best_so_far"].asString() == "q1", "ties keep the first best");

    // budget below the evaluations, and the cap of 8
    expect(analysis::autoTrace(a, 1)["trace"].size() == 1 && analysis::autoTrace(a, 1)["stop_at"].asInt() == 1, "budget 1 truncates");
    Json rising = Json::array();
    for (int k = 0; k < 10; ++k) {
        std::vector<Json> cs;
        for (int q = 0; q < 10; ++q) cs.push_back(check(q == 0 ? "brief.key" : ("chord_fit.b" + std::to_string(q)).c_str(), q <= k / 2));
        rising.push(evalRecord(("s" + std::to_string(k)).c_str(), k, 0.0, cs));
    }
    const Json rs = analysis::autoTrace(rising, 10);
    expect(rs["stop_at"].asInt() == 8 && rs["trace"].size() == 10, "a steadily rising curve stops at the cap of 8");

    // nothing evaluated
    const Json e = analysis::autoTrace(Json::array(), 12);
    expect(e["trace"].size() == 0 && e["anytime_auc"].isNull() && e["stop_at"].isNull() && e["first_full"].isNull() &&
               e["by_construction"]["plan_ok_at_first"].isNull(),
           "no evaluation: nulls");

    // census
    const Json k = analysis::autoTraceCensus({{1, t}, {2, analysis::autoTrace(a, 5)}, {3, c}});
    const auto& rows = k["runs"].asArray();
    expect(rows[0]["label"].isNull() && rows[1]["label"].asString() == "by_construction" && rows[2]["label"].asString() == "contrast", "census labels");
    expect(k["distinct_shares"].size() == 3 && k["seed_sensitive"].asBool(), "distinct shares {0, 0.5, 1}");
    expect(!analysis::autoTraceCensus({{1, c}, {2, c}})["seed_sensitive"].asBool(), "a constant brief is not seed-sensitive");

    if (g_fail) {
        std::fprintf(stderr, "r7_auto_trace_check: %d failure(s)\n", g_fail);
        return 1;
    }
    std::printf("r7_auto_trace_check: OK\n");
    return 0;
}
