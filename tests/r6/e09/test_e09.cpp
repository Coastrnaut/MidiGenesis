// research.r6_e09 (MG-780, R6-050; converted by MG-980 from tests/r6/e09/test_e09.py): the E09 seed-variance check.
// Subject: `mg_evidence entry describe|analyze --entry E09` (subprocess, T4), fed recorded run folders laid out as the
// runner writes them (MG-909, row O10): the old simulated studio CLI (brief-dominated, seed-dominated and constant
// scores, a missing `lab rank` command, a crashed rank call) becomes a planted studio written here and replayed in the
// order of the thin step list scripts/experiments/e09/analysis.py: studio --help, the BRIEFS plans copied into
// <run>/pool, then per seed one `studio lab rank --ranker composite --compile-seed S` and per brief one `studio metrics
// --input SONG --seeds S`. Reply bodies are real-shaped: the pinned M6 captures tests/evidence/entries/m6/real
// (lab_rank_composite_seed.json, metrics.json) with only the planted objectives, ranking order and metric values
// changed to the old simulation's numbers. The old module-attribute bound (six briefs, six seeds) is the test-overrides
// file tests/r6/e09/fixtures/overrides/six-seeds.json. The old runner dry run stays a subprocess of the repository's
// runner on a planted root (bounded to two briefs and two seeds by a planted test-overrides.json instead of an edited
// analysis). Expected values are the old test's hand-written constants (T1). Assertion map:
// specs/980-mg-980-convert-entry-tests-e04-e32-e05-e08-e09-e11/evidence/test_e09.assertion-map.md.
#include "he_entry.h"

#include "files.h"
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>

namespace {

namespace fs = std::filesystem;
using he::JsonValue;

// Old site with no new assertion: the old fake studio's check() stub (no assertion of its own, fake studio removed;
// MG-980 T037).
[[maybe_unused]] const char* const kRetired[] = {"E09-sim-042"};
const char* const kReal = "tests/evidence/entries/m6/real";
const char* const kOverrides = "tests/r6/e09/fixtures/overrides/six-seeds.json";
const char* const kSongs = "tests/fixtures/r6/main/songs";
const std::vector<std::string> kSim = {"main-01", "main-02", "main-03", "main-13", "main-15", "main-20"};
const long long kSeed0 = 20261203;

std::string exe(const std::string& name) {
#ifdef _WIN32
    return name + ".exe";
#else
    return name;
#endif
}

// The shortest spelling that reads back as the same double, with ".0" on integral values (Python's repr).
std::string repr(double d) {
    char b[64];
    for (int p = 1; p <= 17; ++p) {
        std::snprintf(b, sizeof b, "%.*g", p, d);
        if (std::strtod(b, nullptr) == d) break;
    }
    std::string s = b;
    if (s.find_first_of(".eEn") == std::string::npos) s += ".0";
    return s;
}

JsonValue jnum(const std::string& spelling) {
    JsonValue v;
    v.kind = JsonValue::Kind::Number;
    v.text = spelling;
    return v;
}
JsonValue jstr(const std::string& s) {
    JsonValue v;
    v.kind = JsonValue::Kind::String;
    v.text = s;
    return v;
}
JsonValue jobj() {
    JsonValue v;
    v.kind = JsonValue::Kind::Object;
    return v;
}
JsonValue jarr() {
    JsonValue v;
    v.kind = JsonValue::Kind::Array;
    return v;
}

std::string helpEnv(const std::vector<std::string>& catalog) {
    std::string c;
    for (const auto& id : catalog) c += (c.empty() ? "" : ", ") + std::string("{\"id\": ") + he::quote(id) + "}";
    return "{\"ok\": true, \"result\": {\"commands\": [" + c + "]}}";
}

// The old simulation's plants (Sim(mode=..., catalog=..., crash=...)).
struct Plants {
    std::string mode = "brief";
    std::vector<std::string> catalog = {"lab rank", "metrics"};
    long long crash = 0;
    bool dropObjectives = false;  // condition 10: the first rank reply without its required `objectives`
};

// Sim.score: brief-dominated (default), seed-dominated or constant.
double score(const std::string& mode, const std::string& brief, long long seed) {
    const long long i = static_cast<long long>(std::find(kSim.begin(), kSim.end(), brief) - kSim.begin());
    const long long k = seed - kSeed0;
    if (mode == "const") return 0.5;
    if (mode == "seed") return 0.5 + 0.001 * static_cast<double>(i) + 0.1 * static_cast<double>((k * 7 + i * 3) % 5);
    return 0.1 * static_cast<double>(i) + 0.001 * static_cast<double>((k * 7 + i * 3) % 5);
}

struct Bodies {
    JsonValue rank, metrics;  // the pinned captures, parsed
};

// A real-shaped `lab rank` reply: the capture with the old simulation's objectives and composite scores.
std::string rankBody(const Bodies& b, const Plants& p, long long seed, const std::vector<std::string>& briefs) {
    JsonValue env = b.rank;
    JsonValue& res = env.members["result"];
    JsonValue obj = jobj();
    obj.members["metric"] = jstr("m.a");
    obj.members["sense"] = jstr("more");
    obj.members["weight"] = jnum("1.0");
    JsonValue objs = jarr();
    objs.items.push_back(obj);
    if (p.dropObjectives) res.members.erase("objectives");
    else res.members["objectives"] = objs;
    std::vector<std::string> sorted = briefs;
    std::sort(sorted.begin(), sorted.end());
    JsonValue order = jarr(), cands = jarr();
    for (const auto& br : sorted) {
        JsonValue o = jobj();
        o.members["id"] = jstr(br + ".mgl");
        o.members["score"] = jnum(repr(score(p.mode, br, seed)));
        order.items.push_back(o);
        cands.items.push_back(jstr(br + ".mgl"));
    }
    res.members["candidates"] = cands;
    res.members["ranking"].members["order"] = order;
    return he::dump(env);
}

// A real-shaped `metrics` reply: the capture with the old simulation's three metric values.
std::string metricsBody(const Bodies& b, const Plants& p, const std::string& brief, long long seed) {
    JsonValue env = b.metrics;
    const long long i = static_cast<long long>(std::find(kSim.begin(), kSim.end(), brief) - kSim.begin());
    JsonValue vals = jobj();
    vals.members["m.a"] = jnum(repr(score(p.mode, brief, seed)));
    vals.members["m.const"] = jnum("1.0");
    if (brief == "main-01" && seed % 2) vals.members["m.null"] = JsonValue();
    else vals.members["m.null"] = jnum(repr(0.2 * static_cast<double>(i) + 0.01 * static_cast<double>(seed % 3)));
    env.members["result"].members["values"] = vals;
    return he::dump(env);
}

struct Outcome {
    hb::EvidenceRun env;
    std::optional<JsonValue> perMetric;
    long long calls = 0;
};

std::string stepsDoc(const he::Run& run, long long catalogCall, const std::string& cells) {
    return "{\"schema\": \"mg.entry.steps/1\", \"run_id\": " + he::quote(run.runId()) +
           ", \"entry\": \"E09\", \"catalog_call\": " + std::to_string(catalogCall) +
           ", \"context\": {\"seeds\": [20261203], \"fallback_active\": false, \"dry_run\": true}, \"seeds\": [" + cells +
           "]}";
}

// The thin step list (scripts/experiments/e09/analysis.py) against the planted studio; `order` is the seed order the
// cells are recorded in (the registered order unless a test plants another).
Outcome runPlanted(const he::Args& a, const fs::path& dir, const Plants& p, const Bodies& b, const std::string& over,
                   const std::vector<std::string>& briefs, const std::vector<long long>& order, he::Run** keep = nullptr) {
    static std::vector<std::unique_ptr<he::Run>> runs;  // kept alive for the O10 group and the determinism check
    runs.push_back(std::make_unique<he::Run>(a, dir, "E09", "r7-e09"));
    he::Run& run = *runs.back();
    if (keep) *keep = &run;
    run.setOverrides(over);
    // the old simulation's root: one placeholder plan per brief (Sim.__init__)
    const fs::path root = dir / "root";
    for (const auto& br : kSim) mgh::writeBytes(root / kSongs / (br + ".mgl"), "// " + br + "\n");
    const long long cat = run.studio({"--help"}, he::Exit::of(0), helpEnv(p.catalog));
    const bool hasRank = std::find(p.catalog.begin(), p.catalog.end(), "lab rank") != p.catalog.end();
    const bool hasMetrics = std::find(p.catalog.begin(), p.catalog.end(), "metrics") != p.catalog.end();
    std::string cells;
    if (hasRank && hasMetrics) {
        const fs::path pool = run.out() / "pool";
        for (const auto& br : briefs) mgh::writeBytes(pool / (br + ".mgl"), hb::readText(root / kSongs / (br + ".mgl")));
        bool first = true;
        for (long long seed : order) {
            const bool crash = seed == p.crash;
            Plants q = p;
            q.dropObjectives = p.dropObjectives && first;
            first = false;
            const long long rank =
                run.studio({"lab", "rank", "--pool", pool.string(), "--ranker", "composite", "--compile-seed", std::to_string(seed)},
                           he::Exit::of(crash ? 3221225477LL : 0), crash ? std::string() : rankBody(b, q, seed, briefs));
            std::string metrics;
            for (const auto& br : briefs) {
                const long long m = run.studio({"metrics", "--input", (root / kSongs / (br + ".mgl")).string(), "--seeds",
                                                std::to_string(seed)},
                                               he::Exit::of(0), metricsBody(b, p, br, seed));
                metrics += (metrics.empty() ? "" : ", ") + he::quote(br) + ": " + std::to_string(m);
            }
            cells += (cells.empty() ? "" : ", ") + std::string("{\"seed\": ") + std::to_string(seed) +
                     ", \"rank_call\": " + std::to_string(rank) + ", \"metrics\": {" + metrics + "}}";
        }
    }
    run.writeSteps(stepsDoc(run, cat, cells));
    Outcome o;
    o.env = run.analyze();
    o.calls = run.calls();
    o.perMetric = he::parse(hb::readText(run.out() / "per-metric.json"));
    return o;
}

const JsonValue* metricRow(const std::optional<JsonValue>& pm, const std::string& id) {
    const JsonValue* rows = pm ? he::at(*pm, "metrics") : nullptr;
    for (std::size_t i = 0; rows && i < rows->items.size(); ++i)
        if (he::str(rows->items[i].find("id")) == id) return &rows->items[i];
    return nullptr;
}

std::vector<std::string> numbers(const JsonValue* v) {
    std::vector<std::string> out;
    for (std::size_t i = 0; v && v->kind == JsonValue::Kind::Array && i < v->items.size(); ++i) out.push_back(v->items[i].text);
    return out;
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_e09, int argc, char** argv) {
    const he::Args a = he::parseArgs(argc, argv);
    if (!a.error.empty()) {
        std::printf("FAIL usage: %s\n", a.error.c_str());
        return 2;
    }
    he::Checks c("r6_e09", a.mutate);
    he::Scratch tmp(a, "r7-e09");
    const fs::path work = tmp.path();

    // E09-001: every studio call of the analysis is a release midigenesis_ws call (old: the Sim's assert); the step
    // list's single call site, read as text
    const std::string stepText = hb::readText(a.src / "scripts/experiments/e09/analysis.py");
    c.expect(he::contains(stepText, "ctx.studio(\"release\", \"midigenesis_ws\", args)") &&
                 stepText.find("ctx.studio(") == stepText.rfind("ctx.studio("),
             "E09-001", "every studio call goes to the release midigenesis_ws (the step list's one call site)");

    // E09-006/007: sizes, seeds and the frozen threshold, read through describe (the registered single source, B1)
    const he::Describe d = he::describe(a, "E09");
    std::vector<std::string> wantSeeds;
    for (long long k = 0; k < 20; ++k) wantSeeds.push_back(std::to_string(kSeed0 + k));
    c.expect(d.ok && d.constants.count("BRIEFS") && d.constants.at("BRIEFS").items.size() == 24 && d.constants.count("SEEDS") &&
                 numbers(&d.constants.at("SEEDS")) == wantSeeds && d.constants.count("THRESHOLD") &&
                 he::num(&d.constants.at("THRESHOLD")) == 0.5,
             "E09-006", "E09 sizes, seeds 20261203 + k (k = 0..19) and the frozen threshold");
    c.expect(d.ok && d.constants.count("RELATED_DROP") &&
                 he::strings(&d.constants.at("RELATED_DROP")) == std::vector<std::string>{"main-03", "main-15"},
             "E09-007", "sensitivity drops one song of each related pair");

    // the old bound (mod.BRIEFS, mod.SEEDS = SIM_BRIEFS, SEEDS[:6]) as the test-overrides file
    const std::string over = hb::readText(a.src / kOverrides);
    const auto overDoc = he::parse(over);
    std::vector<long long> seeds;
    const std::vector<std::string> overSeeds = overDoc ? numbers(he::at(*overDoc, "SEEDS")) : std::vector<std::string>();
    for (const auto& s : overSeeds) seeds.push_back(std::stoll(s));
    const std::vector<std::string> briefs = overDoc ? he::strings(he::at(*overDoc, "BRIEFS")) : std::vector<std::string>();

    Bodies b;
    b.rank = he::J(hb::readText(a.src / kReal / "lab_rank_composite_seed.json"));
    b.metrics = he::J(hb::readText(a.src / kReal / "metrics.json"));

    // E09-008..015: brief-dominated
    he::Run* base = nullptr;
    Outcome o = runPlanted(a, work / "brief-varying", Plants{}, b, over, briefs, seeds, &base);
    const JsonValue* res = he::result(o.env);
    const JsonValue* pr = res ? he::at(*res, "primary") : nullptr;
    c.expect(res && he::str(he::at(*res, "outcome")) == "support" && pr && he::num(he::at(*pr, "estimate"), 0) > 0.9 &&
                 he::size(he::at(*pr, "interval")) == 2,
             "E09-008", "US1-1 brief-dominated -> support with interval: " + o.env.brief());
    c.expect(pr && he::str(he::at(*pr, "mde")).rfind("not_applicable", 0) == 0 && !he::at(*pr, "p_raw"), "E09-009",
             "check: no p");
    c.expect(pr && he::integer(he::at(*pr, "n_briefs")) == 6 && he::integer(he::at(*pr, "n_seeds")) == 6, "E09-010",
             "units: briefs x seeds");
    const JsonValue* sens = res ? he::at(*res, "secondary.related_pair_sensitivity") : nullptr;
    c.expect(sens && he::integer(he::at(*sens, "n_briefs")) == 4 && !he::isNull(he::at(*sens, "estimate")) &&
                 he::str(he::at(*sens, "label")).rfind("sensitivity", 0) == 0,
             "E09-011", "related-pair sensitivity labelled, without main-03 and main-15");
    std::vector<std::string> rankSeeds;
    bool composite = true;
    for (const auto& line : base->indexLines()) {
        const auto v = he::parse(line);
        const auto callArgv = v ? he::strings(v->find("argv")) : std::vector<std::string>();
        if (callArgv.size() < 4 || callArgv[2] != "lab" || callArgv[3] != "rank") continue;
        for (std::size_t i = 0; i + 1 < callArgv.size(); ++i) {
            if (callArgv[i] == "--compile-seed") rankSeeds.push_back(callArgv[i + 1]);
            if (callArgv[i] == "--ranker") composite = composite && callArgv[i + 1] == "composite";
        }
    }
    c.expect(!overSeeds.empty() && rankSeeds == overSeeds && composite && pr && numbers(he::at(*pr, "seeds")) == overSeeds,
             "E09-012", "one composite rank call per seed (the override file's seed list, read back by the analysis)");
    const JsonValue* ma = metricRow(o.perMetric, "m.a");
    c.expect(ma && he::num(ma->find("icc"), 0) > 0.9 && he::integer(ma->find("known")) == 36, "E09-013",
             "US2-1 per-metric ICC and known count");
    const JsonValue* mn = metricRow(o.perMetric, "m.null");
    c.expect(mn && he::integer(mn->find("known")) == 33 && !he::isNull(mn->find("icc")), "E09-014",
             "US2-2 null cells missing, not 0");
    const JsonValue* mc = metricRow(o.perMetric, "m.const");
    c.expect(mc && he::isNull(mc->find("icc")) && he::contains(he::str(mc->find("reason")), "no variance") &&
                 he::num(mc->find("seed_sd"), 1) == 0,
             "E09-015", "US2-2 constant metric: ICC null with its reason");

    // E09-016: seed-dominated
    Plants ps;
    ps.mode = "seed";
    o = runPlanted(a, work / "seed-varying", ps, b, over, briefs, seeds);
    res = he::result(o.env);
    c.expect(res && he::str(he::at(*res, "outcome")) == "contrary" && he::num(he::at(*res, "primary.estimate"), 1) < 0.5 &&
                 he::contains(he::str(he::at(*res, "reason")), "seed noise"),
             "E09-016", "US1-2 seed-dominated -> contrary: " + o.env.brief());
    // E09-017: constant
    Plants pk;
    pk.mode = "const";
    o = runPlanted(a, work / "constant", pk, b, over, briefs, seeds);
    res = he::result(o.env);
    c.expect(res && he::str(he::at(*res, "outcome")) == "not_estimable" && he::contains(he::str(he::at(*res, "reason")), "undefined") &&
                 he::integer(he::at(*res, "secondary.seed_insensitive_briefs.count")) == 6,
             "E09-017", "all equal -> not_estimable; 6 insensitive: " + o.env.brief());
    // E09-018: no lab rank in the catalog
    Plants pn;
    pn.catalog = {"metrics"};
    o = runPlanted(a, work / "catalog-no-rank", pn, b, over, briefs, seeds);
    res = he::result(o.env);
    c.expect(res && he::str(he::at(*res, "outcome")) == "not_estimable" && o.calls == 1 && he::size(he::at(*res, "coverage")) > 0,
             "E09-018", "US1-3 no lab rank -> not_estimable after the catalog only: " + o.env.brief());
    // E09-019: a crashed rank call
    Plants pc;
    pc.crash = 20261205;
    o = runPlanted(a, work / "crash-seed", pc, b, over, briefs, seeds);
    res = he::result(o.env);
    std::size_t bad = 0;
    const JsonValue* cov = res ? he::at(*res, "coverage") : nullptr;
    for (std::size_t i = 0; cov && i < cov->items.size(); ++i) bad += he::str(cov->items[i].find("status")) != "observed";
    const JsonValue* ex = o.env.hasDoc ? he::at(o.env.doc, "result.exclusions") : nullptr;
    c.expect(res && he::str(he::at(*res, "outcome")) == "not_estimable" && he::size(ex) == 1 && bad == 6, "E09-019",
             "crash excluded and listed: " + std::to_string(he::size(ex)) + " " + std::to_string(bad) + " " + o.env.brief());

    // E09-020: the step list imports no network or process module (read as text, never imported)
    const auto imports = he::pythonImports(stepText);
    bool clean = true;
    for (const char* m : {"socket", "subprocess", "urllib", "http", "requests", "asyncio", "ssl"}) clean = clean && !imports.count(m);
    c.expect(clean, "E09-020", "no network or process module imported");

    // MG-980 additions: overrides (FR-010), seed list handling (FR-013), condition 10, determinism, O10
    {
        // keep the outcome alive: the result pointer points into its envelope
        const Outcome ovr = runPlanted(a, work / "overrides-recorded", Plants{}, b, over, briefs, seeds);
        const JsonValue* r = he::result(ovr.env);
        c.expect(r && numbers(he::at(*r, "overrides.SEEDS")) == overSeeds && he::strings(he::at(*r, "overrides.BRIEFS")) == briefs,
                 "E09-A01", "test-mode overrides used and written into the result: " + ovr.env.brief());
        he::Run reg(a, work / "overrides-registered", "E09", "r7-e09");
        reg.setOverrides(over);
        reg.writeSteps(stepsDoc(reg, 1, ""));
        const auto r7 = reg.analyze("registered");
        c.expect(r7.code() == 7 && he::errorCode(r7) == "entry.refused.overrides_registered", "E09-A02",
                 "registered mode refuses test overrides: " + r7.brief());
    }
    {
        std::vector<long long> swapped = seeds;
        if (swapped.size() > 1) std::swap(swapped[0], swapped[1]);
        const auto r = runPlanted(a, work / "seed-order", Plants{}, b, over, briefs, swapped).env;
        c.expect(r.code() == 5 && he::errorCode(r) == "entry.validation.steps" && he::contains(he::errorMessage(r), "seed order"),
                 "E09-A03", "seed list handling: cells recorded out of the declared seed order exit 5: " + r.brief());
    }
    {
        Plants pd;
        pd.dropObjectives = true;
        const auto r = runPlanted(a, work / "missing-key", pd, b, over, briefs, seeds).env;
        c.expect(r.code() == 5 && he::errorCode(r) == "entry.validation.missing_key" &&
                     he::contains(he::errorMessage(r), "objectives") && he::contains(he::errorMessage(r), "call-0002.json"),
                 "E09-A04", "condition 10: a rank reply without objectives exits 5 naming key and file: " + r.brief());
    }
    {
        const fs::path out = work / "brief-varying" / "out";
        const std::string first = hb::readText(out / "per-metric.json");
        he::Run again(a, work / "unused", "E09", "r7-e09");
        again.setOverrides(over);
        const auto r = again.evidence({"entry", "analyze", "--entry", "E09", "--run", out.string(), "--mode", "dry"});
        const auto firstRun = runPlanted(a, work / "brief-varying-2", Plants{}, b, over, briefs, seeds).env;
        c.expect(r.code() == 0 && r.hasDoc && firstRun.hasDoc &&
                     he::dump(*he::at(r.doc, "result")) == he::dump(*he::at(firstRun.doc, "result")) &&
                     first == hb::readText(out / "per-metric.json") &&
                     first == hb::readText(work / "brief-varying-2" / "out" / "per-metric.json"),
                 "E09-A05", "the same recorded folder analysed twice gives identical results and run files");
    }
    // O10 on the brief-dominated folder, on the first metrics call (a refused metrics read excludes only that cell)
    he::o10Group(c, a, *base, "E09", "dry", 3, "E09-O10", {"--test-overrides", (a.src / kOverrides).string()});
    he::manifestCheck(c, a, "e09", "E09-A06");

    // E09-002..005: the real entry through the repository's runner on a planted root, bounded to two briefs and two
    // seeds (dry run, never of record)
    if (!(a.hasDevBin() && fs::is_regular_file(a.devBin / exe("midigenesis_ws")))) {
        std::printf("skip: the real-entry dry run needs midigenesis_ws, which this build (Qt-free core) does not have\n");
        return c.done();
    }
    c.expect(d.overridable.count("BRIEFS") != 0 && d.overridable.count("SEEDS") != 0, "E09-002",
             "bounded dry run: BRIEFS and SEEDS are overridable constants (the planted test-overrides.json bounds them)");
    std::map<std::string, std::string> files;
    files["scripts/experiments/e09/test-overrides.json"] =
        "{\"BRIEFS\": [\"main-01\", \"main-13\"], \"SEEDS\": [20261203, 20261204]}";
    for (const char* br : {"main-01", "main-13"})
        files[std::string(kSongs) + "/" + br + ".mgl"] = hb::readText(a.src / kSongs / (std::string(br) + ".mgl"));
    he::EntryRoot er(a, work / "entry-root", "E09", files);
    std::optional<JsonValue> dry;
    const auto r = er.run(dry);
    const std::string outcome = dry ? he::str(dry->find("outcome")) : std::string();
    const std::string reason = dry ? he::str(dry->find("reason")) : std::string();
    c.expect(dry && (outcome == "support" || outcome == "contrary" || (outcome == "not_estimable" && he::contains(reason, "undefined"))),
             "E09-003", "bounded dry run: composite observed for 2 x 2 cells: " + outcome + " " + reason + " " +
                            er.freezeMessage() + " " + hb::tail(r.out, 400) + " " + hb::tail(r.err, 400));
    const auto pm = he::parse(hb::readText(er.out() / "per-metric.json"));
    const JsonValue* rows = pm ? he::at(*pm, "metrics") : nullptr;
    bool known = rows != nullptr;
    for (std::size_t i = 0; rows && i < rows->items.size(); ++i) known = known && rows->items[i].find("known");
    c.expect(he::size(rows) > 50 && known, "E09-004", "bounded dry run: per-metric.json rows: " + std::to_string(he::size(rows)));
    int ranks = 0, metrics = 0;
    {
        const std::string att = hb::readText(er.out() / "attempts.jsonl");
        std::size_t s = 0;
        while (s < att.size()) {
            const auto e = att.find('\n', s);
            const auto v = he::parse(att.substr(s, e == std::string::npos ? std::string::npos : e - s));
            s = e == std::string::npos ? att.size() : e + 1;
            if (!v || he::str(v->find("kind")) != "call") continue;
            const auto args = he::strings(v->find("args"));
            if (args.size() >= 2 && args[0] == "lab" && args[1] == "rank") ++ranks;
            if (args.size() >= 2 && args[0] == "metrics" && args[1] == "--input") ++metrics;
        }
    }
    c.expect(ranks == 2 && metrics == 4, "E09-005",
             "bounded dry run: 2 rank calls and 4 metrics calls: " + std::to_string(ranks) + " " + std::to_string(metrics));
    return c.done();
}
