// research.r6_e11 (MG-782, R6-052; MG-980 Round 7 HE): the E11 selection census, fixture-fed. Converted from
// tests/r6/e11/test_e11.py (assertion map specs/980-*/evidence/test_e11.assertion-map.md). Each planted case of the old
// simulated studio (a complete census, paper figures that differ and agree, a crashed cell, an empty ranking, a crashed
// adherence call, replies without objectives or missing_objectives, an unknown objective sense, a build without
// `lab rank`) and one run on the slot's real adherence and lab rank (real-dev) is a recorded run folder built from
// tests/r6/e11/recorded/ and analysed by `mg_evidence entry analyze --entry E11` as a subprocess. The recorded replies
// were recorded through the repository runner's own Context by the M6 harness (tests/r6/r7/equiv_m6.py --entry E11) on
// its planted root of two development songs (4 pools of 6 at a non-registered seed base; the old test planted 48 pools
// of 32, whose sizes are asserted on describe). The chore C21/C28 real lab rank captures (tests/r6/e11/fixtures/) are
// planted as replies of one pool. No studio process runs. Expected values are hand-written constants.
#include "entry_cases.h"
#include "files.h"
#include "report.h"

#include "mg_test_main.h"

#include <cstdio>
#include <set>
#include <string>
#include <vector>

namespace {

using r7e::Envelope;

const char* const kRankers[] = {"pareto", "composite", "chebyshev", "sweep"};
// The census case's calls: 1 the catalog, then per pool (main-01-a, main-01-b, main-02-a, main-02-b) one adherence
// call and the four rank calls in RANKERS order.
int rankCall(int pool, int ranker) { return 3 + 5 * pool + ranker; }

// Old sites with no new assertion: the simulated studio's check() stub and its call-shape assert (no assertion of the
// test's own, fake studio removed; MG-980 T037).
[[maybe_unused]] const char* const kRetired[] = {"E11-sim-039", "E11-sim-046"};

bool contains(const std::string& s, const std::string& p) { return s.find(p) != std::string::npos; }
std::string rr(const Envelope& e, const std::string& p) { return e.str("/result/result/" + p); }

Envelope runCase(const r7e::Args& a, const std::string& name) { return r7e::rootedEntry(a, "E11", name).run(name, "out"); }

std::vector<std::string> notObserved(const Envelope& e) {
    std::vector<std::string> v;
    for (std::size_t i = 0; i < e.count("/result/result/coverage"); ++i) {
        const std::string p = "/result/result/coverage/" + std::to_string(i);
        if (e.str(p + "/status") != "observed")
            v.push_back(e.str(p + "/pool") + "|" + e.str(p + "/ranker") + "|" + e.str(p + "/status"));
    }
    return v;
}

// The by_pool row of one pool ("" when absent).
std::string poolRow(const Envelope& e, const std::string& pool) {
    for (std::size_t i = 0; i < e.count("/result/result/secondary/by_pool"); ++i) {
        const std::string p = "/result/result/secondary/by_pool/" + std::to_string(i);
        if (e.str(p + "/pool") == pool) return p;
    }
    return std::string();
}

void settingsBlock(mgh::Report& r, const r7e::Entry& e) {
    const Envelope d = e.describe();
    const std::string c = "/result/constants/";
    r.check(d.exit == 0 && d.count(c + "SONGS/value") == 24 && d.count(c + "BLOCKS/value") == 2 &&
                d.integer(c + "POOL_SIZE/value") == 32,
            "E11-002", "FR-002 48 pools of 32 (24 songs x 2 blocks): " + d.brief());
    r.check(r7e::join(d.strings(c + "RANKERS/value")) == "pareto,composite,chebyshev,sweep", "E11-003",
            "the four rankers in order");
    const std::string steps = mgh::readBytes(e.args().src / "scripts/experiments/e11/analysis.py");
    bool clean = !steps.empty();
    for (const char* m : {"socket", "subprocess", "urllib", "http", "requests", "asyncio", "ssl"})
        clean = clean && !contains(steps, std::string("\nimport ") + m) && !contains(steps, std::string("\nfrom ") + m);
    r.check(clean, "E11-180", "no network or process module imported by the step list");
}

void censusBlock(mgh::Report& r, const r7e::Args& a) {
    const r7e::Entry e = r7e::rootedEntry(a, "E11", "census");
    const Envelope res = e.run("census", "census");
    if (!r.check(res.exit == 0, "E11-B00", "census: analyze exit 0: " + res.brief())) return;
    // Blocks a and b of one song use distinct seeds (the pool.json files the step list wrote).
    std::set<std::string> seeds;
    std::size_t listed = 0;
    for (const char* p : {"pools/main-01-a/pool.json", "pools/main-01-b/pool.json"})
        if (const auto pj = res.file(p))
            if (const auto* s = pj->find("seeds"))
                for (const auto& x : s->items) {
                    ++listed;
                    seeds.insert(x.text);
                }
    r.check(listed == 12 && seeds.size() == 12, "E11-004",
            "blocks a and b of one song use distinct seeds: " + std::to_string(seeds.size()) + " of " +
                std::to_string(listed));
    // U-step (old lines 158-160, "blocks a and b of one song use 64 distinct seeds"): the registered pool design from
    // `entry step --step pools` (no overrides; a pure read of the constants): 48 pools of 32, main-01's two pools 64
    // distinct seeds.
    const auto pr = e.build("census", "pools-step");
    const Envelope st = e.evidence({"entry", "step", "--entry", "E11", "--step", "pools", "--run", pr.string(), "--mode", "dry"});
    const std::size_t nPools = st.count("/result/result/pools");
    bool sized = nPools == 48;
    std::set<std::string> main01;
    std::size_t main01Pools = 0;
    for (std::size_t i = 0; i < nPools; ++i) {
        const std::string pp = "/result/result/pools/" + std::to_string(i);
        sized = sized && st.count(pp + "/seeds") == 32;
        if (st.str(pp + "/song") != "main-01") continue;
        ++main01Pools;
        for (const auto& x : st.strings(pp + "/seeds")) main01.insert(x);
    }
    r.check(st.exit == 0 && sized && main01Pools == 2 && main01.size() == 64, "E11-005",
            "entry step pools: 48 pools of 32; blocks a and b of main-01 use 64 distinct seeds: " +
                std::to_string(main01.size()) + " " + st.brief());
    r.check(rr(res, "outcome") == "support" && res.integer("/result/result/primary/n_pools") == 4 &&
                res.count("/result/result/coverage") == 16 && notObserved(res).empty(),
            "E11-010", "US1-1 complete census: " + rr(res, "outcome") + " " + rr(res, "reason"));
    // The planted adherence passes main-01 and fails main-02 (chore C21: the top pick's pass is the plan-level value).
    bool rates = res.integer("/result/result/primary/discordant_pools") == 0;
    for (const char* k : kRankers)
        rates = rates && r7e::near(res.num(std::string("/result/result/primary/by_ranker/") + k + "/rate"), 0.5) &&
                res.integer(std::string("/result/result/primary/by_ranker/") + k + "/top_pass") == 2;
    const std::string r1 = poolRow(res, "main-01-a"), r2 = poolRow(res, "main-02-a");
    bool plan = !r1.empty() && !r2.empty();
    for (const char* k : kRankers)
        plan = plan && res.str(r1 + "/top_pass/" + k) == "true" && res.str(r2 + "/top_pass/" + k) == "false";
    r.check(rates && plan, "E11-012",
            "chore C21: 0 discordant pools; each top pick's pass is its plan's adherence value (main-01 pass, main-02 fail)");
    r.check(contains(rr(res, "primary/mde"), "not_applicable") && !res.has("/result/result/primary/interval") &&
                !res.has("/result/result/primary/p_raw"),
            "E11-014", "census: no interval, no p");
    r.check(res.integer("/result/result/secondary/conflict_pools") == 4, "E11-016",
            "opposed objectives flagged as conflict in every pool");
    // missing / (pool size x objectives): one of 6 candidates of main-01-a has no m.b.
    r.check(r7e::near(res.num(r1 + "/missingness"), 0.055556), "E11-018",
            "missingness = missing / (6 x 3): " + res.str(r1 + "/missingness"));
    const auto rows = r7e::Entry::listing(res.run);
    bool order = rows.size() == 21;
    std::string seen;
    for (int p = 0; order && p < 4; ++p) {
        const auto* adh = rows[static_cast<std::size_t>(1 + 5 * p)].find("argv");
        order = order && adh && adh->items.size() > 2 && adh->items[2].text == "adherence";
        for (int k = 0; order && k < 4; ++k) {
            const auto* argv = rows[static_cast<std::size_t>(rankCall(p, k) - 1)].find("argv");
            std::string ranker;
            for (std::size_t i = 0; argv && i + 1 < argv->items.size(); ++i)
                if (argv->items[i].text == "--ranker") ranker = argv->items[i + 1].text;
            order = order && ranker == kRankers[k];
            seen += ranker + " ";
        }
    }
    r.check(order, "E11-020", "catalog + per pool 1 adherence + 4 rankings in RANKERS order: " +
                                  std::to_string(rows.size()) + " calls " + seen);
    std::string all = mgh::readBytes(res.run / "steps.json") + mgh::readBytes(res.run / "recorded" / "index.jsonl") +
                      mgh::readBytes(a.src / "scripts/experiments/e11/analysis.py");
    r.check(!contains(all, "prompt_attributes"), "E11-022",
            "the step list, steps.json and the call argv never name prompt_attributes");
}

void outcomeBlock(mgh::Report& r, const r7e::Args& a) {
    Envelope res = runCase(a, "empty-order");  // US1-2
    auto bad = notObserved(res);
    r.check(rr(res, "outcome") == "not_estimable" && bad.size() == 1 && bad[0] == "main-02-a|pareto|missing_output",
            "E11-030", "US1-2 missing ranking named: " + r7e::join(bad));
    res = runCase(a, "crash-cell");
    bad = notObserved(res);
    r.check(rr(res, "outcome") == "not_estimable" && bad.size() == 1 &&
                bad[0].rfind("main-01-b|chebyshev|excluded", 0) == 0 && res.count("/result/exclusions") == 1 &&
                res.str("/result/exclusions/0/unit") == "main-01-b|chebyshev",
            "E11-032", "crash excluded, counted and listed: " + r7e::join(bad));
    res = runCase(a, "adherence-crash");
    r.check(rr(res, "outcome") == "support" && res.count("/result/exclusions") == 2 &&
                res.integer("/result/result/primary/by_ranker/pareto/observed") == 2,
            "E11-034", "a crashed adherence call is excluded and leaves the pool's pass unknown: " + res.brief());
    res = runCase(a, "no-rank");  // US1-3
    std::set<std::string> statuses;
    for (std::size_t i = 0; i < res.count("/result/result/coverage"); ++i)
        statuses.insert(res.str("/result/result/coverage/" + std::to_string(i) + "/status"));
    r.check(rr(res, "outcome") == "not_estimable" && res.count("/result/result/coverage") == 16 &&
                r7e::Entry::listing(res.run).size() == 1 && statuses.size() == 1 && statuses.count("no_rank_command"),
            "E11-036", "US1-3 no lab rank -> every cell no_rank_command, the catalog the only call");
    res = runCase(a, "paper-differs");  // US1-4
    r.check(rr(res, "outcome") == "contrary" && res.count("/result/result/secondary/paper_comparison/differences") == 1 &&
                rr(res, "secondary/paper_comparison/differences/0/figure") == "top_pass",
            "E11-038", "US1-4 paper figures that differ -> contrary: " + rr(res, "reason"));
    res = runCase(a, "paper-agrees");
    r.check(rr(res, "outcome") == "support" && res.count("/result/result/secondary/paper_comparison/differences") == 0,
            "E11-039", "paper figures that agree -> support");
}

void objectivesBlock(mgh::Report& r, const r7e::Args& a) {
    // Chore C29 item 4: a reply without objectives or missing_objectives is exit 5 naming the key and the file.
    Envelope res = runCase(a, "no-objectives");
    r.check(res.exit == 5 && res.errorCode() == "entry.validation.missing_key" &&
                contains(res.errorMessage(), "result.objectives") && contains(res.errorMessage(), "call-0004.json"),
            "E11-040", "chore C29: the missing objectives key is named with its file: " + res.brief());
    res = runCase(a, "no-missing-objectives");
    r.check(res.exit == 5 && contains(res.errorMessage(), "result.missing_objectives") &&
                contains(res.errorMessage(), "call-0003.json"),
            "E11-041", "a reply without missing_objectives is named with its file: " + res.brief());
    res = runCase(a, "unknown-sense");
    r.check(res.exit == 1 && res.errorCode() == "entry.analysis_error" && contains(res.errorMessage(), "'between'") &&
                contains(res.errorMessage(), "main-01-a|composite"),
            "E11-042", "an unknown objective sense is a runner failure naming the cell: " + res.brief());

    const r7e::Entry e = r7e::rootedEntry(a, "E11", "census");
    // Chore C29: an emitted empty objectives list is reported as it is.
    auto run = e.build("census", "empty-objectives");
    auto doc = r7e::parse(r7e::Entry::callBytes(run, rankCall(0, 1)));
    mgh::JsonValue empty;
    empty.kind = mgh::JsonValue::Kind::Array;
    r7e::set(doc, "/result/objectives", empty);
    r7e::Entry::setCall(run, rankCall(0, 1), r7e::dump(doc));
    res = e.analyzeCase("census", run);
    std::string row = poolRow(res, "main-01-a");
    r.check(rr(res, "outcome") == "support" && !row.empty() && res.isNull(row + "/missingness") &&
                res.count(row + "/kendall") == 0 && r7e::near(res.num(row + "/random_expected"), 0.0),
            "E11-044", "chore C29: an empty objectives list is reported as it is: " + res.brief());

    // Kendall tau-b: reversed orders give -1, equal orders give 1 with a missing value dropped (planted values on the
    // composite reply of main-01-a: m.a = i, m.b = 5 - i, m.c = i with candidate 0's m.c missing).
    run = e.build("census", "tau");
    doc = r7e::parse(r7e::Entry::callBytes(run, rankCall(0, 1)));
    if (auto* order = const_cast<mgh::JsonValue*>(r7e::pointer(doc, "/result/ranking/order")))
        for (std::size_t i = 0; i < order->items.size(); ++i) {
            mgh::JsonValue v;
            v.kind = mgh::JsonValue::Kind::Array;
            v.items = {r7e::jnum(std::to_string(i)), r7e::jnum(std::to_string(5 - static_cast<int>(i))),
                       i == 0 ? r7e::jnull() : r7e::jnum(std::to_string(i))};
            order->items[i].members["values"] = v;
        }
    r7e::Entry::setCall(run, rankCall(0, 1), r7e::dump(doc));
    res = e.analyzeCase("census", run);
    row = poolRow(res, "main-01-a");
    r.check(!row.empty() && r7e::near(res.num(row + "/kendall/m.a~m.b"), -1.0) &&
                r7e::near(res.num(row + "/kendall/m.a~m.c"), 1.0) && r7e::near(res.num(row + "/kendall/m.b~m.c"), -1.0),
            "E11-046", "Kendall tau-b of reversed and equal orders: " + res.brief());
}

// Chore C21/C28 (research condition 9): the real lab rank captures. Every key E11 reads is present; planted as the four
// rank replies of main-01-a every cell is observed, and the non-dominated set the census finds from the printed
// values matches the product's own first front (the composite top 3 in it, and its size through random_expected).
void realFixtureBlock(mgh::Report& r, const r7e::Args& a) {
    const r7e::Entry e = r7e::rootedEntry(a, "E11", "census");
    for (const char* form : {"lab-rank-dev", "lab-rank-pool-dev"}) {
        const std::string tag = std::string(form) == "lab-rank-dev" ? "C21" : "C28";
        const auto run = e.build("census", std::string("real-") + form);
        bool keys = true;
        std::size_t firstFront = 0, top3 = 0, cands = 0;
        for (int k = 0; k < 4; ++k) {
            const std::string bytes =
                mgh::readBytes(a.src / "tests/r6/e11/fixtures" / (std::string(form) + "-" + kRankers[k] + ".json"));
            mgh::JsonValue env;
            try {
                env = r7e::parse(bytes);
            } catch (const std::exception&) {
                keys = false;
                continue;
            }
            const auto* order = r7e::pointer(env, "/result/ranking/order");
            const auto* objs = r7e::pointer(env, "/result/objectives");
            keys = keys && order && !order->items.empty() && objs && r7e::pointer(env, "/result/missing_objectives");
            for (std::size_t i = 0; keys && i < order->items.size(); ++i)
                keys = keys && order->items[i].find("id") && order->items[i].find("values");
            for (std::size_t i = 0; keys && i < objs->items.size(); ++i)
                keys = keys && objs->items[i].find("metric") && objs->items[i].find("sense");
            if (tag == "C28" && keys) {
                const auto* pool = r7e::pointer(env, "/result/pool");
                keys = order->items.size() == 32 && r7e::pointer(env, "/result/candidates") &&
                       r7e::pointer(env, "/result/candidates")->items.size() == 32 && pool &&
                       r7e::text(pool->find("mode")) == "plan_seeds" && r7e::text(pool->find("source")) == "pool.json" &&
                       r7e::text(pool->find("compiled")) == "32" && pool->find("excluded") &&
                       pool->find("excluded")->items.empty();
            }
            if (keys && std::string(kRankers[k]) == "composite") {
                long long first = -1;
                for (const auto& x : order->items) {
                    const long long f = std::stoll(r7e::text(x.find("front")));
                    if (first < 0 || f < first) first = f;
                }
                cands = order->items.size();
                for (std::size_t i = 0; i < order->items.size(); ++i)
                    if (std::stoll(r7e::text(order->items[i].find("front"))) == first) {
                        ++firstFront;
                        if (i < 3) ++top3;
                    }
            }
            r7e::Entry::setCall(run, rankCall(0, k), bytes);
        }
        const bool c21 = tag == "C21";
        r.check(keys, c21 ? "E11-C21-keys" : "E11-C28-keys",
                "condition 9: real lab rank (" + std::string(form) + ") has every key E11 reads");
        const Envelope res = e.analyzeCase("census", run);
        bool observed = true;
        for (const auto& b : notObserved(res)) observed = observed && b.rfind("main-01-a|", 0) != 0;
        const std::string row = poolRow(res, "main-01-a");
        bool passes = !row.empty();
        for (const char* k : kRankers) passes = passes && res.str(row + "/top_pass/" + k) == "true";
        r.check(res.exit == 0 && observed && passes && res.count(row + "/kendall") == 6 && !res.isNull(row + "/missingness"),
                c21 ? "E11-C21-observed" : "E11-C28-observed",
                "chore " + tag + ": the four real rankings are observed, 6 objective pairs: " + res.brief());
        r.check(cands > 0 && res.integer(row + "/composite_top3_nondominated") == static_cast<long long>(top3) &&
                    r7e::near(res.num(row + "/random_expected"), 3.0 * static_cast<double>(firstFront) /
                                                                     static_cast<double>(cands), 1e-6),
                c21 ? "E11-C21-front" : "E11-C28-front",
                "chore " + tag + ": the non-dominated set matches the product's first front (" + std::to_string(firstFront) +
                    " of " + std::to_string(cands) + ", top 3: " + std::to_string(top3) + ")");
    }
}

void realDevBlock(mgh::Report& r, const r7e::Args& a) {
    const Envelope res = runCase(a, "real-dev");  // the slot's real adherence and lab rank, 4 pools of 3
    bool pairs = res.count("/result/result/secondary/by_pool") == 4;
    for (std::size_t i = 0; pairs && i < 4; ++i)
        pairs = res.count("/result/result/secondary/by_pool/" + std::to_string(i) + "/kendall") == 6;
    r.check(rr(res, "outcome") == "support" && res.integer("/result/result/primary/n_pools") == 4 &&
                res.count("/result/result/coverage") == 16 && notObserved(res).empty() && pairs,
            "E11-050", "real adherence and lab rank on 2 development songs: every cell observed: " + res.brief());
}

void conditionBlocks(mgh::Report& r, const r7e::Args& a) {
    const r7e::Entry e = r7e::rootedEntry(a, "E11", "census");
    e.o10(r, "census", "E11-O10");
    e.missingKey(r, "census", 3, "{\"ok\": true, \"result\": {}}", "E11-K01");
    const std::string ov = "{\"SONGS\":[\"main-01\",\"main-02\"],\"POOL_SIZE\":6,\"SEED_BASE\":11000000";
    Envelope res = e.analyze(e.build("census", "raise"), {"--mode", "dry"}, ov + ",\"__raise\":\"KeyError\"}");
    r.check(res.exit == 1 && res.errorCode() == "entry.analysis_error" && res.errorMessage().rfind("KeyError", 0) == 0,
            "E11-R01", "a planted raise is exit 1 entry.analysis_error KeyError: " + res.brief());
    res = e.analyze(e.build("census", "registered"), {"--mode", "registered"}, ov + "}");
    r.check(res.exit == 7, "E11-R02", "test overrides are refused in registered mode: " + res.brief());
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_e11, int argc, char** argv) {
    const r7e::Args a = r7e::parseArgs(argc, argv, "e11");
    mgh::Report r("r6_e11");
    if (!r.check(a.error.empty(), "E11-ARGS", a.error)) return r.finish();
    r7e::Work work(a.work);
    const r7e::Entry e(a, "E11");
    e.verifyFixtures(r, "E11-F");
    r7e::verifyRoots(r, a, "E11-F");
    settingsBlock(r, e);
    censusBlock(r, a);
    outcomeBlock(r, a);
    objectivesBlock(r, a);
    realFixtureBlock(r, a);
    realDevBlock(r, a);
    conditionBlocks(r, a);
    std::printf("the old planted-root dry run is unreachable on a build with studio lab rank (the old test printed a "
                "note and stopped there); the run of record is MG-720's\n");
    return r.finish();
}
