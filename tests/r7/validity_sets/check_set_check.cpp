// MG-929 (Round 7 G5b): Qt-free checks of the E43 level-set freeze check, the E06/E60 case-set checks and the E43
// summaries against the Python reference (tests/r7/validity_sets/fixtures/mg929/goldens.json, written by running E43's
// own functions on synthetic recorded results, E06/E60 make_cases() and stats.py; see the feature's equivalence.md).
// Inputs: committed development fixtures (class D: the E06/E60 cases.json, the 24 main-set songs and the MG-717
// manifest), synthetic recorded results (class S) and planted copies (class P); never registered evaluation inputs or
// out/r6-holdout.
//   r7_mg929_check check-set <repo>        core.r7_check_set
//   r7_mg929_check level-mismatch <repo>   core.r7_check_set_level_mismatch (pinned counts)
//   r7_mg929_check summary <repo>          core.r7_levels_summary
// Prints "r7_mg929_check: OK <mode>" on success.
#include "mg_test_main.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/analysis/case_sets.h"
#include "midigenesis/analysis/level_summary.h"
#include "midigenesis/analysis/py_json.h"
#include "midigenesis/analysis/py_random.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"

namespace lv = mg::analysis::levels;
namespace cs = mg::analysis::casesets;
namespace pj = mg::analysis::pyjson;
using mg::Json;

namespace {

int g_failures = 0;
#define EXPECT(cond, what)                                                                    \
    do {                                                                                      \
        if (!(cond)) {                                                                        \
            ++g_failures;                                                                     \
            std::printf("FAIL %s (%s:%d)\n", std::string(what).c_str(), __FILE__, __LINE__); \
        }                                                                                     \
    } while (0)

std::string readRaw(const std::string& p) {
    std::ifstream in(p, std::ios::binary);
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}
Json readJson(const std::string& p) {
    auto j = Json::parse(pj::lf(readRaw(p)));
    if (!j.ok()) {
        std::printf("FAIL cannot parse %s\n", p.c_str());
        ++g_failures;
        return Json();
    }
    return j.value();
}

double asNum(const Json& v) { return v.type() == Json::Type::Int ? static_cast<double>(v.asInt()) : v.asDouble(); }

int g_identical = 0, g_tolerant = 0;
// Deep equality: numbers identical, or within 1e-12 (counted); objects by key; arrays by position.
bool same(const Json& want, const Json& got, const std::string& at, std::vector<std::string>& diffs) {
    if (want.isNumber() && got.isNumber()) {
        const double a = asNum(want), b = asNum(got);
        if (a == b) {
            ++g_identical;
            return true;
        }
        if (std::fabs(a - b) <= 1e-12 * (1.0 + std::fabs(a))) {
            ++g_tolerant;
            return true;
        }
        diffs.push_back(at + ": " + want.dump() + " != " + got.dump());
        return false;
    }
    if (want.type() != got.type()) {
        diffs.push_back(at + ": " + want.dump() + " != " + got.dump());
        return false;
    }
    if (want.isObject()) {
        bool ok = true;
        for (const auto& [k, v] : want.asObject()) {
            if (!got.contains(k)) {
                diffs.push_back(at + "." + k + " missing");
                ok = false;
                continue;
            }
            ok = same(v, got[k], at + "." + k, diffs) && ok;
        }
        for (const auto& [k, v] : got.asObject())
            if (!want.contains(k)) {
                diffs.push_back(at + "." + k + " extra");
                ok = false;
            }
        return ok;
    }
    if (want.isArray()) {
        const auto& a = want.asArray();
        const auto& b = got.asArray();
        if (a.size() != b.size()) {
            diffs.push_back(at + ": length " + std::to_string(a.size()) + " != " + std::to_string(b.size()));
            return false;
        }
        bool ok = true;
        for (std::size_t i = 0; i < a.size(); ++i) ok = same(a[i], b[i], at + "[" + std::to_string(i) + "]", diffs) && ok;
        return ok;
    }
    if (!(want == got)) {
        diffs.push_back(at + ": " + want.dump() + " != " + got.dump());
        return false;
    }
    return true;
}

void expectSame(const Json& want, const Json& got, const std::string& what) {
    std::vector<std::string> diffs;
    const bool ok = same(want, got, what, diffs);
    for (std::size_t i = 0; i < diffs.size() && i < 12; ++i) std::printf("  diff %s\n", diffs[i].c_str());
    EXPECT(ok, what + " equals the Python reference (" + std::to_string(diffs.size()) + " differences)");
}

// The records of a recorded list (the same reading as `validity levels --summary` and `lab check-set --recorded`).
lv::Records recordsOf(const std::string& listPath) {
    lv::Records recs;
    const Json l = readJson(listPath);
    const auto dir = std::filesystem::path(listPath).parent_path();
    for (const auto& e : l["results"].asArray()) {
        const std::string song = e["song"].asString();
        const std::string status = e.contains("status") ? e["status"].asString() : std::string("ok");
        Json result;
        if (status == "ok" && recs[song].status == "ok") {
            const Json env = readJson((dir / e["file"].asString()).string());
            result = env.contains("result") ? env["result"] : env;
        }
        lv::addResult(recs[song], song, static_cast<std::uint64_t>(e["seed"].asInt()), status, result);
    }
    return recs;
}

std::vector<std::pair<std::string, mg::Composition>> loadSongs(const std::string& dir) {
    std::vector<std::filesystem::path> files;
    for (const auto& e : std::filesystem::directory_iterator(dir))
        if (e.is_regular_file() && e.path().extension() == ".mgl") files.push_back(e.path());
    std::sort(files.begin(), files.end());
    std::vector<std::pair<std::string, mg::Composition>> out;
    for (const auto& f : files) {
        auto p = mg::mgl::parseText(readRaw(f.string()));
        EXPECT(p.ok(), "parse " + f.filename().string());
        if (!p.ok()) continue;
        auto c = mg::mgl::compile(*p.document);
        EXPECT(c.ok(), "compile " + f.filename().string());
        if (c.ok()) out.emplace_back(f.stem().string(), *c.composition);
    }
    return out;
}

Json freezeJson(const lv::FreezeCheck& f) {
    // In the shape of E43 freeze_check's (matches, detail) for comparison with the goldens.
    Json detail = Json::object();
    if (f.outcome == "manifest_not_frozen") {
        detail["reason"] = f.reason;
    } else {
        detail["frozen_sha256"] = f.expectedSha256;
        detail["compared"] = static_cast<std::int64_t>(f.compared);
        detail["differing"] = static_cast<std::int64_t>(f.differing.value_or(0));
        Json e = Json::array();
        for (std::size_t i = 0; i < f.entries.size() && i < 20; ++i) e.push(f.entries[i]);
        detail["differing_entries"] = e;
    }
    Json a = Json::array();
    a.push(f.outcome == "matches");
    a.push(detail);
    return a;
}

void modeCheckSet(const std::string& root) {
    const std::string fx = root + "/tests/r7/validity_sets/fixtures/mg929";
    const Json g = readJson(fx + "/goldens.json");
    // Case sets (D): the regeneration equals make_cases() and the committed file; planted changes are found (P).
    for (const char* name : {"e06", "e60"}) {
        const Json regen = std::string(name) == "e06" ? cs::e06Cases() : cs::e60Cases();
        const Json frozen = readJson(root + "/scripts/experiments/" + name + "/cases.json");
        const std::string gk = std::string(name) + "_cases";
        EXPECT(mg::sha256Hex(pj::dumps(regen, 1)) == g[gk]["sha256"].asString(), std::string(name) + " regeneration sha256 equals make_cases()");
        EXPECT(static_cast<std::int64_t>(regen["cases"].asArray().size()) == g[gk]["count"].asInt(), std::string(name) + " case count");
        const auto cmp = cs::compare(frozen, regen);
        EXPECT(cmp.matches && cmp.differing.empty(), std::string(name) + " committed cases.json matches");
        Json planted = frozen;
        auto& c0 = planted["cases"].mutArray()[6];
        if (std::string(name) == "e06") c0["rank"] = c0["rank"].asInt() + 1;
        else c0["class"] = c0["class"].asString() == "control" ? "stale_conflict" : "control";
        const auto pc = cs::compare(planted, regen);
        EXPECT(!pc.matches && pc.differing.size() == 1 && pc.differing[0] == "changed " + regen["cases"].asArray()[6]["case"].asString(),
               std::string(name) + " planted change is the one differing entry");
        Json seed = frozen;
        seed["seed"] = 1;
        const auto sc = cs::compare(seed, regen);
        EXPECT(!sc.matches && sc.differing.size() == 1 && sc.differing[0] == "field seed", std::string(name) + " planted seed field differs");
        Json removed = frozen;
        removed["cases"].mutArray().pop_back();
        const auto rc = cs::compare(removed, regen);
        EXPECT(!rc.matches && rc.differing.size() == 1 && rc.differing[0].rfind("extra ", 0) == 0, std::string(name) + " removed case is reported");
        std::printf("%s: %zu cases match; planted change -> %s\n", name, cmp.compared, pc.differing.empty() ? "-" : pc.differing[0].c_str());
    }
    // Synthetic recorded level set (S) and its planted copy (P): freeze_check equals E43's.
    const std::string man = readRaw(fx + "/levels/manifest.json"), frozen = readRaw(fx + "/levels/frozen.json");
    const auto recs = recordsOf(fx + "/recorded.json");
    auto f1 = lv::freezeCheck(man, frozen, lv::levelManifest(recs));
    EXPECT(f1.ok() && f1->outcome == "matches", "synthetic recorded level set matches its frozen manifest");
    if (f1.ok()) expectSame(g["freeze_reproducing"], freezeJson(f1.value()), "freeze_reproducing");
    auto f2 = lv::freezeCheck(man, frozen, lv::levelManifest(recordsOf(fx + "/recorded_planted.json")));
    EXPECT(f2.ok() && f2->outcome == "level_set_mismatch" && f2->differing == std::optional<std::size_t>(2), "planted recorded set: level_set_mismatch, 2 entries");
    if (f2.ok()) expectSame(g["freeze_planted"], freezeJson(f2.value()), "freeze_planted");
    auto f3 = lv::freezeCheck(man, readRaw(fx + "/levels/frozen-wrong.json"), lv::levelManifest(recs));
    EXPECT(f3.ok() && f3->outcome == "manifest_not_frozen" && !f3->differing, "a manifest that is not the frozen one is not compared");
    if (f3.ok()) expectSame(g["freeze_not_frozen"], freezeJson(f3.value()), "freeze_not_frozen");
    EXPECT(mg::sha256Hex(pj::dumps(lv::levelManifest(recs), 1)) == g["manifest_sha256"].asString(), "level_manifest sha256 equals E43's");
    // The MG-717 level sets (D), regenerated in process from the 24 development songs. Since MG-894 (section ENERGY
    // scales velocities) the build regenerates version 2 (tests/r6/metamorphic/levels-v2): it matches, and version 1
    // (kept byte-identical for results recorded before MG-894) is a level_set_mismatch, as E43 reports it.
    const auto songs = loadSongs(root + "/tests/fixtures/r6/main/songs");
    EXPECT(songs.size() == 24, "24 main-set songs");
    auto planted = lv::plantLevelSet(songs);
    EXPECT(planted.ok(), "plant the development level set");
    if (planted.ok()) {
        const Json regen = lv::levelManifest(planted.value());
        auto v2 = lv::freezeCheck(readRaw(root + "/tests/r6/metamorphic/levels-v2/manifest.json"), readRaw(root + "/tests/r6/metamorphic/levels-v2/frozen.json"), regen);
        EXPECT(v2.ok() && v2->outcome == "matches" && v2->compared == 216 && v2->differing == std::optional<std::size_t>(0),
               "the version 2 level set matches its regeneration (216 entries)");
        if (v2.ok()) std::printf("v2 level set: %s, compared %zu\n", v2->outcome.c_str(), v2->compared);
        auto v1 = lv::freezeCheck(readRaw(root + "/tests/r6/metamorphic/levels/manifest.json"), readRaw(root + "/tests/r6/metamorphic/levels/frozen.json"), regen);
        EXPECT(v1.ok() && v1->outcome == "level_set_mismatch" && v1->compared == 216 && v1->differing && *v1->differing > 0,
               "the version 1 level set is a level_set_mismatch on an MG-894 build");
        if (v1.ok()) std::printf("v1 level set: %s, compared %zu, differing %zu\n", v1->outcome.c_str(), v1->compared, v1->differing ? *v1->differing : std::size_t{0});
    }
}

void modeLevelMismatch(const std::string& root) {
    const std::string fx = root + "/tests/r7/validity_sets/fixtures/mg929";
    const std::string man = readRaw(root + "/tests/r6/metamorphic/levels/manifest.json");
    const std::string frozen = readRaw(root + "/tests/r6/metamorphic/levels/frozen.json");
    // The committed v1 entries as the regeneration: matches; 5 planted entries: level_set_mismatch with 5 (pinned).
    Json regen = Json::parse(man).value();
    auto same0 = lv::freezeCheck(man, frozen, regen);
    EXPECT(same0.ok() && same0->outcome == "matches" && same0->compared == 216, "v1 entries match themselves");
    for (std::size_t i : {0u, 17u, 40u, 99u, 215u}) regen["entries"].mutArray()[i]["outputs_sha256"] = std::string(64, 'e');
    auto five = lv::freezeCheck(man, frozen, regen);
    EXPECT(five.ok() && five->outcome == "level_set_mismatch" && five->differing == std::optional<std::size_t>(5), "5 planted entries: level_set_mismatch, differing 5");
    if (five.ok()) {
        EXPECT(five->entries.size() == 5 && five->entries[0] == "main-01/repetition", "the first differing entry is main-01/repetition");
        std::printf("planted 5: %s, differing %zu\n", five->outcome.c_str(), *five->differing);
    }
    // A version 2 regeneration (every output hash changed): level_set_mismatch with all 216 entries.
    Json v2 = Json::parse(man).value();
    for (auto& e : v2["entries"].mutArray()) e["outputs_sha256"] = mg::sha256Hex("v2|" + e["outputs_sha256"].asString());
    auto all = lv::freezeCheck(man, frozen, v2);
    EXPECT(all.ok() && all->outcome == "level_set_mismatch" && all->differing == std::optional<std::size_t>(216), "version 2 regeneration: differing 216");
    // A regeneration with an entry the manifest lacks counts it as differing.
    Json extra = Json::parse(man).value();
    Json e = extra["entries"].asArray()[0];
    e["song_id"] = "main-99";
    extra["entries"].push(e);
    auto ex = lv::freezeCheck(man, frozen, extra);
    EXPECT(ex.ok() && ex->differing == std::optional<std::size_t>(1) && ex->entries[0] == "main-99/repetition", "an unknown entry differs");
    // No regenerated entries: never matches.
    Json none = Json::parse(man).value();
    none["entries"] = Json::array();
    auto z = lv::freezeCheck(man, frozen, none);
    EXPECT(z.ok() && z->outcome == "level_set_mismatch" && z->differing == std::optional<std::size_t>(0) && !z->reason.empty(), "no entries: level_set_mismatch with a reason");
    // The planted synthetic recorded set: pinned to 2 (syn-01/density, syn-04/repetition).
    auto f = lv::freezeCheck(readRaw(fx + "/levels/manifest.json"), readRaw(fx + "/levels/frozen.json"), lv::levelManifest(recordsOf(fx + "/recorded_planted.json")));
    EXPECT(f.ok() && f->differing == std::optional<std::size_t>(2) && f->entries == std::vector<std::string>({"syn-01/density", "syn-04/repetition"}),
           "planted synthetic recorded set: 2 pinned entries");
    // Unreadable frozen record.
    EXPECT(!lv::freezeCheck(man, "{}", regen).ok(), "a frozen record without manifest_sha256 is an error");
}

void modeSummary(const std::string& root) {
    const std::string fx = root + "/tests/r7/validity_sets/fixtures/mg929";
    const Json g = readJson(fx + "/goldens.json");
    const auto recs = recordsOf(fx + "/recorded.json");
    for (const auto& [name, mc] : std::vector<std::pair<std::string, int>>{{"summary_min3", 3}, {"summary_min12", 12}}) {
        const Json s = lv::summary("S", recs, mc);
        for (const char* k : {"songs", "metrics", "controls", "void", "verdicts"}) expectSame(g[name][k], s[k], name + "." + k);
        EXPECT(s["outcome"].asString() == "summarised", name + " outcome summarised (no control holds)");
    }
    const Json pc = lv::summary("S", recordsOf(fx + "/planted_control.json"), 3);
    for (const char* k : {"songs", "metrics", "controls", "void", "verdicts"}) expectSame(g["planted_control_min3"][k], pc[k], std::string("planted_control.") + k);
    EXPECT(pc["outcome"].asString() == "void" && pc["void"].asArray().size() == 1 && pc["void"].asArray()[0].asString() == "S dynamics/control.constant",
           "a planted control that meets the monotonicity rule holds and voids the summary");
    // stats.py and random.Random units.
    const Json& st = g["stats"];
    namespace s = lv::stats;
    std::vector<double> v20;
    for (const auto& x : st["vals20"].asArray()) v20.push_back(asNum(x));
    EXPECT(s::spearman({1, 2, 2, 3, 4, 4}, {0.5, 0.1, 0.1, 0.9, 0.7, 0.8}) == asNum(st["spearman_ties"]), "spearman with ties");
    EXPECT(s::permutationP(v20) == asNum(st["perm_random"]), "permutation p, 20 values (9,999 seeded flips)");
    EXPECT(s::permutationP(std::vector<double>(v20.begin(), v20.begin() + 9)) == asNum(st["perm_exact"]), "permutation p, exact over 9 values");
    EXPECT(s::permutationP({0.0, 0.0}) == asNum(st["perm_zero"]), "permutation p without non-zero values");
    expectSame(st["bh"], s::bh({{0, 0.01}, {1, 0.04}, {2, std::nullopt}, {3, 0.03}, {4, 0.2}}), "bh");
    EXPECT(s::auc({1, 2, 3, 3}, {0, 3, 1}) == asNum(st["auc"]) && s::cliffsDelta({1, 2, 3, 3}, {0, 3, 1}) == asNum(st["cliffs"]), "auc and Cliff's delta");
    const auto pb = s::percentileBootstrapMedian(std::vector<double>(v20.begin(), v20.begin() + 7), 10000, 20261203);
    EXPECT(pb.first == asNum(st["pboot_median"].asArray()[0]) && pb.second == asNum(st["pboot_median"].asArray()[1]), "percentile bootstrap of the median");
    EXPECT(s::pysum({1e16, 1.0, -1e16, 0.1, 0.2, 0.3}) == asNum(st["sum_neumaier"]), "Python 3.12 compensated sum");
    namespace pr = mg::analysis::pyrandom;
    const Json& rnd = g["random"];
    auto seq = [](pr::PyRandom r, int n) {
        Json a = Json::array();
        for (int i = 0; i < n; ++i) a.push(r.random());
        return a;
    };
    expectSame(rnd["str_abc"], seq(pr::PyRandom(std::string_view("abc")), 3), "random.Random('abc')");
    expectSame(rnd["int_20261203"], seq(pr::PyRandom(std::uint64_t{20261203}), 3), "random.Random(20261203)");
    expectSame(rnd["int_0"], seq(pr::PyRandom(std::uint64_t{0}), 2), "random.Random(0)");
    expectSame(rnd["int_big"], seq(pr::PyRandom((std::uint64_t{1} << 40) + 7), 2), "random.Random(2**40 + 7)");
    EXPECT(lv::controlValue("control.random", "syn-01", "repetition", 20261203, 0) == asNum(rnd["control"]), "control.random value");
    std::vector<int> x(15);
    for (int i = 0; i < 15; ++i) x[static_cast<std::size_t>(i)] = i;
    pr::PyRandom(std::string_view("20261203|main-01")).shuffle(x);
    Json xs = Json::array();
    for (int v : x) xs.push(v);
    expectSame(rnd["shuffle15"], xs, "shuffle");
    pr::PyRandom rr(std::string_view("20261203|E06"));
    Json rs = Json::array();
    for (int i = 0; i < 5; ++i) rs.push(static_cast<std::int64_t>(rr.randrange(std::uint64_t{1} << 31)));
    expectSame(rnd["randrange31"], rs, "randrange(2**31)");
    pr::PyRandom lr(std::string(200, 'x'));
    Json ls = Json::array();
    for (int i = 0; i < 4; ++i) ls.push(static_cast<std::int64_t>(lr.getrandbits(7)));
    expectSame(rnd["long_str"], ls, "getrandbits after a 200-character str seed");
    std::printf("numbers identical %d, within 1e-12 %d\n", g_identical, g_tolerant);
}

}  // namespace

MG_TEST_MAIN_ARGS(r7_mg929_check, int argc, char** argv) {
    if (argc < 3) {
        std::printf("usage: r7_mg929_check check-set|level-mismatch|summary <repo root>\n");
        return 2;
    }
    const std::string mode = argv[1], root = argv[2];
    if (mode == "check-set") modeCheckSet(root);
    else if (mode == "level-mismatch") modeLevelMismatch(root);
    else if (mode == "summary") modeSummary(root);
    else {
        std::printf("unknown mode %s\n", mode.c_str());
        return 2;
    }
    if (g_failures) {
        std::printf("r7_mg929_check: FAIL %s (%d)\n", mode.c_str(), g_failures);
        return 1;
    }
    std::printf("r7_mg929_check: OK %s\n", mode.c_str());
    return 0;
}
