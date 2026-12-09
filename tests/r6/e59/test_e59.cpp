// MG-976 (Round 7 HD) research.r6_e59: the E59 trivial-generator contrast, fixture-fed. Converted from test_e59.py
// (assertion map specs/976-mg-976-convert-entry-tests-e02-e06-e17-e29-e59-e43/evidence/test_e59.assertion-map.md).
// Each planted case of the old simulated studio (support, null, contrary, no composite, a crash, recorded plans of two
// providers) becomes a run folder built here with tests/harness/entry_run.h in the step list's call order
// (scripts/experiments/e59/analysis.py: snapshot per song, lab control per song x generator x seed, metrics card,
// analyze per item, recorded plans) and is fed to `mg_evidence entry analyze --entry E59 --mode dry` as a subprocess.
// Expected values are the old test's hand-written constants. HEADLINE is not overridable: the planted metric ids are
// the registered headline ids (Session 2026-12-08). No studio process runs. Offline only, never of record.
//   mg_core_tests r6_e59 --mg-evidence EXE --repo DIR --work DIR [--mutate e59_<group>-inv-<n>]
#include "files.h"
#include "entry_run.h"
#include "mg_test_main.h"

#include <cstdio>
#include <functional>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace fs = std::filesystem;
using namespace mgh::entry;
using mgh::JsonValue;

namespace {

const std::vector<std::string> kSongs = {"main-01", "main-02", "main-03"};
const std::vector<long long> kSeeds = {20261203, 20261204};
const std::vector<std::string> kGens = {"chord", "arpeggio", "random"};
const std::map<std::string, std::string> kKind = {{"chord", "constant"}, {"arpeggio", "arpeggio"}, {"random", "random"}};
// The old simulated registry's metrics under the registered headline ids: m.conf, m.guard, m.desc.
const char* const kConf = "harmony.chord_tone_ratio";
const char* const kGuard = "melody.stepwise_ratio";
const char* const kDesc = "m.desc";
const std::vector<std::string> kHeadline = {"harmony.chord_tone_ratio", "melody.stepwise_ratio", "melody.leap_recovery",
                                            "melody.motif_recurrence", "melody.interval_entropy", "melody.phrase_development",
                                            "rhythm.accent_alignment", "interval.gap_fill", "longform.energy_arc_fit",
                                            "tension.curve_correlation"};
const char* const kOverrides = "{\"SONGS\":[\"main-01\",\"main-02\",\"main-03\"],\"SEEDS\":[20261203,20261204]}";

// Mutation run (MG-966 driver, evidence/mutation-cases.txt): `--mutate NAME` changes one planted input the way the
// old test's mutated copy changes its simulated studio, so both must fail. Empty: the unmutated baseline.
std::string g_mutate;

using Composite = std::function<bool(const std::string& kind, int k, double& value)>;  // false: no composite key

// scenario(name) of the old test: the planted composite of an analyze call (kind, k = analyze calls so far).
Composite scenario(const std::string& name) {
    return [name](const std::string& kind, int k, double& v) {
        if (name == "missing") return false;
        const bool song = kind == "songs" || kind == "recorded";
        if (name == "null" && kind == "arpeggio") v = 0.8 + (k % 3) * 0.01;
        else if (name == "contrary" && kind == "chord") v = 0.95 + k * 1e-4;
        else v = song ? 0.8 + (k % 3) * 0.01 : (g_mutate == "e59_primary-inv-1" ? 0.95 : 0.1) + k * 1e-4;
        return true;
    };
}

struct Cell {
    std::string id, provider, prompt, grade;
    bool mismatch = false;
};
// fake_corpus of the old test: c0..c4 claude, c5..c7 local; c4 unbindable with a plan sha256 mismatch.
std::vector<Cell> fakeCorpus() {
    std::vector<Cell> cells;
    for (int i = 0; i < 8; ++i) {
        char p[8];
        std::snprintf(p, sizeof p, "P%03d", i % (g_mutate == "e59_recorded-inv-1" ? 3 : 2));
        cells.push_back({"c" + std::to_string(i), i < 5 ? "claude" : "local", p, i != 4 ? "bindable" : "unbindable", i == 4});
    }
    return cells;
}

struct Case {
    std::string name;
    Composite composite;
    std::set<std::string> crash;
    bool corpus = false;
    // planted envelope of the first song's analyze call instead of the Sim's (null composite case)
    std::string firstSongEnvelope;
};

std::string analyzeResult(const std::string& kind, int k, const Composite& comp) {
    const bool song = kind == "songs" || kind == "recorded";
    const std::string conf = num(song ? 0.9 + k * 1e-3 : (kind == "random" ? 0.99 : 0.2));
    const std::string guard = song ? "0.7" : "null";
    std::string metrics = list({obj({{"id", q(kConf)}, {"value", conf}}), obj({{"id", q(kGuard)}, {"value", guard}}),
                                obj({{"id", q(kDesc)}, {"value", "0.5"}})});
    std::vector<std::pair<std::string, std::string>> r = {{"report", obj({{"metrics", metrics}})}};
    double c = 0;
    if (comp(kind, k, c)) r.push_back({"composite", obj({{"score", num(c)}})});
    return obj(r);
}

// Builds the run folder the step list records for one case and returns it.
fs::path build(const fs::path& work, const Case& cs) {
    RunFolder run(work, "case-" + cs.name);
    struct Unit {
        std::string set, unit, song, path;
        long long seed = 0;
        bool ok = false;
        int realiseCall = 0, analyzeCall = 0;
    };
    std::vector<Unit> items, controls;
    for (const auto& s : kSongs) {  // 1. references realised to SMF
        Unit it{"songs", s, s, "refs/" + s + ".mid"};
        const std::vector<std::string> argv = {"snapshot", "--input", "tests/fixtures/r6/main/songs/" + s + ".mgl", "--seed",
                                               "20261203", "--out", it.path, "--overwrite"};
        if (cs.crash.count(s)) {
            it.realiseCall = run.raw(argv, "3221225477", "");
        } else {
            it.realiseCall = run.ok(argv, "{}");
            run.file(it.path, "MThd planted reference");
            it.ok = true;
        }
        items.push_back(it);
    }
    for (const auto& it : items) {  // 2. controls before any score
        for (const auto& g : kGens) {
            for (const long long seed : kSeeds) {
                Unit c{g, g + "-" + it.unit + "-s" + std::to_string(seed), it.unit, ""};
                c.seed = seed;
                if (it.ok) {
                    c.path = "controls/" + c.unit + ".mid";
                    const std::string res = obj({{"shape", obj({{"tempo_usec", "600000"}, {"metre", "[3,4]"}, {"quarters", "24.0"},
                                                                {"bars", "8.0"}})},
                                                 {"sha256", q(mgh::sha256Hex(c.unit))}, {"out", q(c.path)}});
                    c.realiseCall = run.ok({"lab", "control", "--kind", kKind.at(g), "--like", it.path, "--seed",
                                            std::to_string(seed), "--out", c.path}, res);
                    run.file(c.path, "MThd planted control " + c.unit);
                    c.ok = true;
                }
                controls.push_back(c);
            }
        }
    }
    const int cards = run.ok({"metrics", "card", "--all"},
                             obj({{"cards", list({obj({{"id", q(kConf)}, {"kind", q("conformance")}}),
                                                  obj({{"id", q(kGuard)}, {"kind", q("guard")}}),
                                                  obj({{"id", q(kDesc)}, {"kind", q("descriptor")}})})}}));
    int k = 0;
    auto score = [&](Unit& u, const std::string& kind, bool firstSong) {
        if (!u.ok) return;
        ++k;
        const std::string env = firstSong && !cs.firstSongEnvelope.empty() ? cs.firstSongEnvelope
                                                                             : envOk(analyzeResult(kind, k, cs.composite));
        u.analyzeCall = run.call({{"analyze", "--all", "--composite", "--input", u.path}, "0", env});
    };
    for (std::size_t i = 0; i < items.size(); ++i) score(items[i], "songs", i == 0);
    for (auto& c : controls) score(c, c.set, false);
    std::string recorded = obj({{"absent_reason", q("recorded sources absent from this checkout (1); no cell is synthesised")},
                                {"entries", "[]"}});
    if (cs.corpus) {
        std::vector<std::string> entries;
        const std::size_t first = items.size() + controls.size();
        for (const auto& cell : fakeCorpus()) {
            if (cell.mismatch) {
                entries.push_back(obj({{"set", q(cell.provider)}, {"unit", q(cell.id)}, {"status", q("excluded:mgl_sha256_mismatch")}}));
                continue;
            }
            if (cell.grade != "bindable") continue;
            char rel[40];
            std::snprintf(rel, sizeof rel, "recorded/%05zu.mid", first + entries.size());
            Unit u{cell.provider, cell.id, "", rel};
            u.realiseCall = run.ok({"snapshot", "--input", "plans/" + cell.id + ".mgl", "--seed", "7", "--out", rel, "--overwrite"}, "{}");
            run.file(rel, "MThd planted plan " + cell.id);
            u.ok = true;
            score(u, "recorded", false);
            entries.push_back(obj({{"set", q(cell.provider)}, {"unit", q(cell.id)}, {"cluster", q(cell.prompt)}, {"model", q("m")},
                                   {"ok", "true"}, {"path", q(rel)},
                                   {"calls", obj({{"snapshot", std::to_string(u.realiseCall)}, {"analyze", std::to_string(u.analyzeCall)}})}}));
        }
        recorded = obj({{"absent_reason", "null"}, {"entries", list(entries)}});
    }
    auto unitJson = [](const Unit& u, bool control) {
        const std::string calls = control
            ? obj({{"control", u.realiseCall ? std::to_string(u.realiseCall) : "null"}, {"analyze", u.analyzeCall ? std::to_string(u.analyzeCall) : "null"}})
            : obj({{"snapshot", std::to_string(u.realiseCall)}, {"analyze", u.analyzeCall ? std::to_string(u.analyzeCall) : "null"}});
        if (!control) return obj({{"unit", q(u.unit)}, {"path", q(u.path)}, {"ok", u.ok ? "true" : "false"}, {"calls", calls}});
        return obj({{"set", q(u.set)}, {"unit", q(u.unit)}, {"song", q(u.song)}, {"seed", std::to_string(u.seed)},
                    {"path", u.path.empty() ? "null" : q(u.path)}, {"ok", u.ok ? "true" : "false"}, {"calls", calls}});
    };
    std::vector<std::string> itemsJ, controlsJ;
    for (const auto& u : items) itemsJ.push_back(unitJson(u, false));
    for (const auto& u : controls) controlsJ.push_back(unitJson(u, true));
    run.steps(obj({{"schema", q("mg.entry.steps/1")}, {"run_id", q(run.runId())}, {"entry", q("E59")}, {"cards_call", std::to_string(cards)},
                   {"context", obj({{"seeds", "[20261203,20261204]"}, {"fallback_active", "false"}, {"dry_run", "true"}})},
                   {"items", list(itemsJ)}, {"controls", list(controlsJ)}, {"recorded", recorded}}));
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

// The registered result-time p rules (freeze.result_p_problems as `mg_evidence freeze result-p`): no problems.
bool pRulesPass(const fs::path& exe, const fs::path& repo, const fs::path& work, const JsonValue* result, std::string& why) {
    if (!result) {
        why = "no result";
        return false;
    }
    const fs::path f = work / "result-p.json";
    mgh::writeBytes(f, mgh::canonical(*result));
    const Evidence e = runEvidence(exe, {"freeze", "result-p", f.string(), "--entry", "E59", "--root", repo.string()});
    why = e.brief();
    const JsonValue* problems = at(e.doc, "result.problems");
    return e.code() == 0 && (!problems || size(problems) == 0);
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_e59, int argc, char** argv) {
    const fs::path exe = option(argc, argv, "--mg-evidence");
    const fs::path repo = option(argc, argv, "--repo");
    const fs::path work = option(argc, argv, "--work");
    g_mutate = option(argc, argv, "--mutate");
    if (exe.empty() || repo.empty() || work.empty()) {
        std::fprintf(stderr, "usage: r6_e59 --mg-evidence EXE --repo DIR --work DIR\n");
        return 2;
    }
    fs::remove_all(work);
    fs::create_directories(work);
    mgh::Report c("r6_e59");
    const std::string ov = overridesFile(work, "e59", kOverrides);
    try {
        // ---- block 1: registered constants through the single source (describe)
        const Evidence dsc = describe(exe, "E59");
        const JsonValue* k = at(dsc.doc, "result.constants");
        c.check(dsc.code() == 0 && size(at(k, "SONGS.value")) == 24 && same(at(k, "SEEDS.value"), "[20261203,20261204,20261205]") &&
                    same(at(k, "RESAMPLES.value"), "10000") && same(at(k, "NULL_AUC.value"), "0.75") &&
                    same(at(k, "GENERATORS.value"), "[\"chord\",\"arpeggio\",\"random\"]"),
                "E59-01", "E59 sizes, seeds, resamples: " + dsc.brief());
        c.check(same(at(k, "HEADLINE.value"), strs(kHeadline)) && same(at(k, "PLANNED_PROMPTS.value"), "30"), "E59-03",
                "headline list fixed by the research ruling of 2026-12-06 (composite plus 10 manuscript metrics)");

        // ---- block 2: the simulated cases of the old test as planted run folders
        const fs::path sup = build(work, {"support", scenario("support")});
        Evidence e = analyze(exe, "E59", sup, ov);
        const JsonValue* res = e.result();
        c.check(str(at(res, "outcome")) == "support" && same(at(res, "primary.p_raw"), "0.0") &&
                    near(at(res, "primary.mde"), 0.90),
                "E59-04", "US1-1 support: every song above every control: " + e.brief());
        bool aucOne = size(at(res, "primary.by_generator")) == 3;
        if (const JsonValue* bg = at(res, "primary.by_generator"))
            for (const auto& [g, v] : bg->members) aucOne = aucOne && near(v.find("auc"), 1.0);
        c.check(aucOne, "E59-04b", "US1-1 support: AUC 1.0 for every generator");
        std::string why;
        c.check(pRulesPass(exe, repo, work, res, why), "E59-05", "one registered primary p, secondary p with ids, no adjusted key: " + why);
        const JsonValue cj = readJson(sup / "controls.json");
        bool sha = size(at(cj, "controls")) == 18;
        if (const JsonValue* cs = at(cj, "controls"))
            for (const auto& x : cs->items) sha = sha && str(x.find("sha256")).size() == 64;
        c.check(sha && e.code() == 0, "E59-06", "controls.json (18 controls with sha256) written");
        int ctrlObserved = 0, observed = 0;
        if (const JsonValue* cov = at(res, "coverage"))
            for (const auto& x : cov->items) {
                observed += str(x.find("status")) == "observed";
                ctrlObserved += str(x.find("status")) == "observed" && str(x.find("set")) != "songs";
            }
        c.check(ctrlObserved == 18, "E59-07", "every control is kept and observed (18): " + std::to_string(ctrlObserved));
        c.check(same(at(cj, "controls[0].shape"), "{\"metre\":[3,4],\"quarters\":24.0,\"tempo_usec\":600000}"), "E59-08",
                "a control has the reference's tempo, metre and length (24 quarters = 8 bars of 3/4), as lab control recorded it");
        c.check(observed == 3 + 18, "E59-09", "every arm scored (3 songs + 18 controls observed): " + std::to_string(observed));
        const JsonValue per = readJson(sup / "per-metric.json");
        auto row = [&](const std::string& metric, const std::string& gen) -> const JsonValue* {
            if (const JsonValue* rows = at(per, "rows"))
                for (const auto& r : rows->items)
                    if (str(r.find("reference_set")) == "songs" && str(r.find("metric")) == metric && str(r.find("generator")) == gen) return &r;
            return nullptr;
        };
        c.check(truthy(at(row(kConf, "random"), "above_median")) && !truthy(at(row(kConf, "chord"), "above_median")), "E59-10",
                "US2-1 a directed metric whose control median beats the songs is named");
        c.check(same(at(per, "summary.songs.random.above_median"), strs({kConf})), "E59-11", "above-median names per generator");
        const JsonValue* descRow = row(kDesc, "chord");
        c.check(isNull(at(row(kGuard, "chord"), "auc")) && descRow && !descRow->find("interval"), "E59-12",
                "unknown values never read as 0; descriptors reported without interval or p");
        std::vector<std::string> ids;
        if (const JsonValue* s = at(res, "secondaries"))
            for (const auto& x : s->items) ids.push_back(str(x.find("id")));
        bool songsIds = ids.size() == 3;
        for (const auto& i : ids) songsIds = songsIds && i.rfind("E59.songs.", 0) == 0;
        c.check(songsIds, "E59-13", "headline secondaries: the directed metric with known values, per generator: " + std::to_string(ids.size()));
        c.check(str(at(per, "recorded.status")) == "not_estimable", "E59-14b", "recorded sources absent -> recorded sets not_estimable");
        c.check(contains(str(at(per, "recorded.reason")), "recorded sources absent from this checkout"), "E59-14",
                "the recorded-sources step's absent reason is carried into per-metric.json: " + str(at(per, "recorded.reason")));
        bool ne = same(member(at(res, "secondary.headline_not_estimable"), kGuard),
                       "{\"songs/chord\":6,\"songs/arpeggio\":6,\"songs/random\":6}");
        for (std::size_t i = 2; i < kHeadline.size(); ++i)
            ne = ne && same(member(at(res, "secondary.headline_not_estimable"), kHeadline[i]), "{\"songs/chord\":9,\"songs/arpeggio\":9,\"songs/random\":9}");
        std::vector<std::string> hl = {"composite"};
        hl.insert(hl.end(), kHeadline.begin(), kHeadline.end());
        c.check(ne && same(at(res, "secondary.headline"), strs(hl)), "E59-15",
                "a headline metric unknown after import stays in the list as not_estimable with its count");
        c.check(str(at(res, "secondary.permutation")).rfind("not_computed", 0) == 0, "E59-16", "the AUC = 0.5 permutation is not computed");

        e = analyze(exe, "E59", build(work, {"null", scenario("null")}), ov);
        res = e.result();
        c.check(str(at(res, "outcome")) == "null" && str(at(res, "primary.binding_generator")) == "arpeggio" &&
                    number(at(res, "primary.p_raw")) > 0.05,
                "E59-17", "US1-2 null: one generator like the songs: " + e.brief());
        // rank AUC of the planted null case by hand (Mann-Whitney with ties as 1/2): songs {0.81, 0.82, 0.80} over the
        // arpeggio controls {0.80, 0.81, 0.80, 0.81, 0.80, 0.81} = 12/18.
        c.check(near(at(res, "primary.by_generator.arpeggio.auc"), 0.666667, 1e-9), "E59-02",
                "rank AUC equals the hand-computed Mann-Whitney AUC 12/18: " + str(at(res, "primary.by_generator.arpeggio.auc")));
        e = analyze(exe, "E59", build(work, {"contrary", scenario("contrary")}), ov);
        res = e.result();
        c.check(str(at(res, "outcome")) == "contrary" && contains(str(at(res, "reason")), "chord"), "E59-18",
                "US1-3 contrary: " + e.brief());
        // US1-4 (D9, declared): a missing composite key fails the analysis (exit 5) instead of not_estimable ...
        e = analyze(exe, "E59", build(work, {"missing", scenario("missing")}), ov);
        c.check(e.code() == 5 && e.errorCode() == "entry.validation.missing_key" && contains(e.errorMessage(), "result.composite"),
                "E59-19", "US1-4 / D9: no composite key -> exit 5 entry.validation.missing_key: " + e.brief());
        // ... and an emitted null composite gives not_estimable with secondaries still recorded (D2).
        Case nullComp{"nullcomp", scenario("support")};
        nullComp.firstSongEnvelope = envOk(obj({{"report", obj({{"metrics", list({obj({{"id", q(kConf)}, {"value", "0.9"}})})}})},
                                                {"composite", obj({{"score", "null"}})}}));
        const fs::path nc = build(work, nullComp);
        e = analyze(exe, "E59", nc, ov);
        res = e.result();
        const JsonValue perNc = readJson(nc / "per-metric.json");
        c.check(e.code() == 0 && str(at(res, "outcome")) == "not_estimable" && contains(str(at(res, "reason")), "no composite") &&
                    truthy(at(res, "coverage")) && truthy(at(res, "secondaries")) && truthy(at(perNc, "rows")),
                "E59-19b", "US1-4 no composite -> not_estimable, secondaries still recorded: " + e.brief());
        c.check(pRulesPass(exe, repo, work, res, why), "E59-20", "not_estimable result passes the p checks: " + why);

        Case crash{"crash", scenario("support"), {g_mutate == "e59_crash-inv-1" ? "main-09" : "main-02"}};
        e = analyze(exe, "E59", build(work, crash), ov);
        res = e.result();
        int bad = 0;
        if (const JsonValue* cov = at(res, "coverage"))
            for (const auto& x : cov->items) bad += str(x.find("status")) != "observed";
        c.check(str(at(res, "outcome")) == "not_estimable" &&
                    same(at(e.record(), "exclusions"), "[{\"unit\":\"main-02\",\"reason\":\"crash exit 3221225477\"}]") && bad == 1 + 6,
                "E59-21", "a crash is excluded and listed; its controls are not observed: " + std::to_string(bad) + " " + e.brief());

        Case corp{"corpus", scenario("support")};
        corp.corpus = true;
        const fs::path cp = build(work, corp);
        e = analyze(exe, "E59", cp, ov);
        res = e.result();
        const JsonValue perC = readJson(cp / "per-metric.json");
        const JsonValue* rec = at(perC, "recorded");
        c.check(size(rec) == 2 && rec->find("claude") && rec->find("local") && same(at(rec, "claude.plans"), "4") &&
                    same(at(rec, "local.plans"), "3") && same(at(rec, "claude.prompts"), "2"),
                "E59-22", "US2-2 one reference set per provider, never pooled: " + e.brief());
        bool c4 = false;
        if (const JsonValue* cov = at(res, "coverage"))
            for (const auto& x : cov->items) c4 = c4 || (str(x.find("unit")) == "c4" && str(x.find("status")) == "excluded:mgl_sha256_mismatch");
        c.check(c4, "E59-23", "hash-mismatched plan excluded and listed");
        bool claudeSec = false;
        if (const JsonValue* s = at(res, "secondaries"))
            for (const auto& x : s->items) claudeSec = claudeSec || str(x.find("id")).rfind("E59.claude.", 0) == 0;
        c.check(claudeSec && contains(str(at(rec, "claude.composite.chord.method")), "cluster_bootstrap_ci"), "E59-24",
                "recorded plans resampled by prompt cluster");
        c.check(str(at(res, "outcome")) == "support", "E59-25", "recorded sets do not change the primary");
        c.check(same(at(res, "secondary.prompt_clusters"), "{\"claude\":2,\"local\":2}") &&
                    same(at(res, "secondary.prompt_cluster_notes"),
                         "[\"claude: 2 prompt clusters present, not the planned 30\",\"local: 2 prompt clusters present, not the planned 30\"]"),
                "E59-26", "cluster counts are the prompts present per provider, named when not 30");

        // ---- block 4 (row O10, section 5.5): the five refusals and the call-log difference
        for (const auto& [reason, what] : std::vector<std::pair<std::string, int>>{{"recorded.hash_mismatch", 0}, {"recorded.missing", 1},
                                                                                     {"recorded.unlisted", 2}}) {
            const fs::path d = build(work, {"o10-" + reason, scenario("support")});
            const std::string call = d.string() + "/" + RunFolder::callPath(1);
            if (what == 0) mgh::writeBytes(call, "{}");
            else if (what == 1) fs::remove(call);
            else {
                const std::string idx = mgh::readBytes(d / "recorded/index.jsonl");
                mgh::writeBytes(d / "recorded/index.jsonl", idx.substr(idx.find('\n') + 1));
            }
            e = analyze(exe, "E59", d, ov);
            c.check(e.code() == 0 && firstTechnicalReason(e) == reason && str(at(e.record(), "technical_failures[0].source")) == "recorded_input",
                    "E59-O10-" + reason, reason + " -> technical failure: " + e.brief());
        }
        {
            const fs::path d = build(work, {"o10-no_manifest", scenario("support")});
            fs::remove(d / "recorded/index.jsonl");
            e = analyze(exe, "E59", d, ov);
            c.check(e.code() == 7 && e.errorCode() == "entry.refused.recorded.no_manifest", "E59-O10-no_manifest",
                    "recorded.no_manifest refuses the analysis: " + e.brief());
            const fs::path o = build(work, {"o10-other_run", scenario("support")});
            std::string st = mgh::readBytes(o / "steps.json");
            st.replace(st.find("\"run_id\":\"r1\""), 13, "\"run_id\":\"r2\"");
            mgh::writeBytes(o / "steps.json", st);
            e = analyze(exe, "E59", o, ov);
            c.check(e.code() == 7 && e.errorCode() == "entry.refused.recorded.other_run", "E59-O10-other_run",
                    "recorded.other_run refused: " + e.brief());
        }
        {
            RunFolder rf(work, "o10-calllog");
            rf.ok({"a"}, "{}");
            rf.ok({"b"}, "{}");
            rf.ok({"c"}, "{}");
            rf.ok({"a"}, "{}");
            rf.finish();
            Evidence extra = callLog(exe, rf, {expectedCall({"a"}), expectedCall({"b"}), expectedCall({"c"})});
            RunFolder ro(work, "o10-reordered");
            ro.ok({"b"}, "{}");
            ro.ok({"a"}, "{}");
            ro.ok({"c"}, "{}");
            ro.finish();
            Evidence reord = callLog(exe, ro, {expectedCall({"a"}), expectedCall({"b"}), expectedCall({"c"})});
            c.check(str(at(extra.doc, "result.difference.kind")) == "extra" && str(at(reord.doc, "result.difference.kind")) == "reordered",
                    "E59-O10-calls", "planted extra and reordered calls give their record: " + extra.brief() + " | " + reord.brief());
        }

        // ---- block 5 (condition 10): a missing required key names the key and the recorded file
        {
            Case mk{"cond10-value", scenario("support")};
            mk.firstSongEnvelope = envOk(obj({{"report", obj({{"metrics", list({obj({{"id", q("x")}})})}})}, {"composite", obj({{"score", "1"}})}}));
            e = analyze(exe, "E59", build(work, mk), ov);
            c.check(e.code() == 5 && e.errorCode() == "entry.validation.missing_key" && contains(e.errorMessage(), "result.report.metrics[x].value") &&
                        contains(e.errorMessage(), "recorded/call-"),
                    "E59-C10", "missing metric value key fails naming the key and file: " + e.brief());
        }
        // ---- block 6 (condition 5): a planted raise gives exit 1 entry.analysis_error with the Python type name
        {
            const std::string raiseOv = overridesFile(work, "e59-raise", "{\"__raise\":\"AttributeError\"}");
            e = analyze(exe, "E59", sup, raiseOv);
            c.check(e.code() == 1 && e.errorCode() == "entry.analysis_error" && contains(e.errorMessage(), "AttributeError"), "E59-C5",
                    "planted raise -> entry.analysis_error AttributeError (runner: not_run analysis_error): " + e.brief());
        }
        // ---- block 7: the step list imports no network or process module
        {
            const std::string py = mgh::readBytes(repo / "scripts/experiments/e59/analysis.py");
            std::string banned;
            for (const char* m : {"socket", "subprocess", "urllib", "http", "requests", "asyncio", "ssl",
                                  g_mutate == "e59_offline-inv-1" ? "json" : "ssl"})
                if (contains(py, std::string("\nimport ") + m) || contains(py, std::string("\nfrom ") + m + " ") ||
                    contains(py, std::string("\nfrom ") + m + ".")) banned += std::string(" ") + m;
            c.check(banned.empty(), "E59-27", "no network or process module imported:" + banned);
        }
        // ---- block 8: the experiment registration is unchanged (freeze check on the repository)
        const Evidence fz = runEvidence(exe, {"freeze", "check", "--root", repo.string()});
        c.check(fz.code() == 0, "E59-FRZ", "freeze check: " + fz.brief());
    } catch (const std::exception& ex) {
        c.check(false, "E59-EXC", std::string("exception: ") + ex.what());
    }
    // ---- block 8 (T027): the registration pin. scripts/experiments/frozen.json is byte-unchanged (sha256 of its LF
    // form, so a CRLF checkout gives the same hash); a registration change fails here before any run of record.
    try {
        std::string fz = mgh::readBytes(repo / "scripts" / "experiments" / "frozen.json");
        for (std::size_t i = fz.find("\r\n"); i != std::string::npos; i = fz.find("\r\n", i)) fz.erase(i, 1);
        c.check(mgh::sha256Hex(fz) == "114bbf643b63d7b5922b4a37fafb8ed3c270192d780125c323ed65e300f11f77", "E59-B8",
                "frozen.json pinned by sha256 (LF form): " + mgh::sha256Hex(fz));
    } catch (const std::exception& ex) {
        c.check(false, "E59-B8", std::string("frozen.json unreadable: ") + ex.what());
    }
    return c.finish();
}
