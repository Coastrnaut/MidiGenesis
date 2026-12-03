// MG-632 owner preference loop (Qt-free, mg_core only; every preset including core-only). Every rating here is
// synthetic: the committed fixture sheet carries provenance synthetic-test, generated sheets come from
// syntheticSheetCsv (synthetic-test), and the owner-run workspace-import section builds an in-memory sheet text only to
// exercise that code path (never written to disk, never a fixture, never reported as listening). No one listened.
// Usage: preference_loop_check <tests/fixtures/listening_loop> <scratch dir>; prints "preference_loop_check: OK".
// Covers: planner validation table; side balance |A-B| <= 1 for 2..32 variants (all pairs capped at 200 trials, and
// explicit pairs); no adjacent trials of one pair; repeats swapped and >= 2 apart; determinism; key round trip; blank
// sheet; package writing (folder holds only clips and the sheet, no variant id in any folder file name or the sheet,
// clips byte-identical, key-inside refusal for the folder, a nested path and a mixed-case path writing nothing,
// existing-sheet refusal, missing clip); sheet parsing (aliases, CRLF, BOM, quotes, every refusal); ranking oracle
// against an independent Bradley-Terry fit (strengths, 1/(1+e^-s), normalised weights summing to 1), consistency and
// side-A counts hand-counted on the fixture, blank sheet "no data" with unknown weights, synthetic labels and
// owner_listening no, disconnected graph reported insufficient; workspace import (synthetic refused, agent refused,
// read-only refused, empty refused, all writing nothing; the code-path owner-run import records MG-504 choices, the
// MG-506 ranking by "your choices" follows them, a second import records 0, the music does not change).
#include "mg_test_main.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <set>
#include <sstream>
#include <string>

#include "midigenesis/analysis/preference_loop.h"
#include "midigenesis/orchestration/listening_import.h"
#include "midigenesis/orchestration/variant_ranking.h"
#include "session_mode_fixture.h"

#define CHECK(x) do { if (!(x)) { std::printf("preference_loop_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

using namespace mg;
namespace fs = std::filesystem;

namespace {

std::string readFile(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::stringstream ss;
    ss << in.rdbuf();
    return ss.str();
}
bool near(double a, double b, double eps = 1e-9) { return std::fabs(a - b) <= eps; }

pref::LoopDesign design(std::size_t n, std::size_t repeats, std::uint64_t seed = 7) {
    pref::LoopDesign d;
    for (std::size_t i = 0; i < n; ++i) d.variants.push_back({"var" + std::to_string(i), "clip" + std::to_string(i) + ".wav"});
    d.repeats = repeats;
    d.seed = seed;
    return d;
}

std::string pairKey(const std::string& a, const std::string& b) { return a < b ? a + "|" + b : b + "|" + a; }

// Structural invariants of a planned package.
int checkPackage(const pref::LoopPackage& p, std::size_t expectTrials) {
    CHECK(p.trials.size() == expectTrials);
    CHECK(p.id.size() == 19 && p.id.rfind("lp-", 0) == 0);
    for (const auto& v : p.variants) CHECK(std::abs(p.sideA.at(v.id) - p.sideB.at(v.id)) <= 1);
    CHECK(p.maxSideImbalance <= 1);
    for (std::size_t i = 0; i < p.trials.size(); ++i) {
        CHECK(p.trials[i].trial == static_cast<int>(i + 1));
        CHECK(p.trials[i].a != p.trials[i].b);
        if (i > 0) CHECK(pairKey(p.trials[i].a, p.trials[i].b) != pairKey(p.trials[i - 1].a, p.trials[i - 1].b));
        if (p.trials[i].repeatOf != 0) {
            const auto& o = p.trials[static_cast<std::size_t>(p.trials[i].repeatOf - 1)];
            CHECK(o.repeatOf == 0);
            CHECK(o.a == p.trials[i].b && o.b == p.trials[i].a);  // sides swapped
            CHECK(p.trials[i].trial - o.trial >= pref::kMinRepeatGap);
        }
    }
    return 0;
}

int plannerSection() {
    // Validation table.
    CHECK(pref::planListeningPackage(design(1, 0)).error().code == "pref.loop.variants");
    CHECK(pref::planListeningPackage(design(33, 0)).error().code == "pref.loop.variants");
    auto dup = design(3, 0);
    dup.variants[2].id = "var0";
    CHECK(pref::planListeningPackage(dup).error().code == "pref.loop.variants");
    auto badId = design(3, 0);
    badId.variants[0].id = "has space";
    CHECK(pref::planListeningPackage(badId).error().code == "pref.loop.variants");
    auto noClip = design(3, 0);
    noClip.variants[1].clip.clear();
    CHECK(pref::planListeningPackage(noClip).error().code == "pref.loop.variants");
    auto self = design(3, 0);
    self.pairs = {{"var0", "var0"}};
    CHECK(pref::planListeningPackage(self).error().code == "pref.loop.pairs");
    auto unknown = design(3, 0);
    unknown.pairs = {{"var0", "nope"}};
    CHECK(pref::planListeningPackage(unknown).error().code == "pref.loop.pairs");
    auto twice = design(3, 0);
    twice.pairs = {{"var0", "var1"}, {"var1", "var0"}};
    CHECK(pref::planListeningPackage(twice).error().code == "pref.loop.pairs");
    CHECK(pref::planListeningPackage(design(3, 4)).error().code == "pref.loop.repeats");  // 3 pairs, 4 repeats
    auto tooMany = design(21, 0);  // 210 pairs > 200 trials
    CHECK(pref::planListeningPackage(tooMany).error().code == "pref.loop.pairs");

    // Balance, adjacency and repeat spacing for every size (all pairs where they fit, explicit ring pairs otherwise).
    for (std::size_t n = 2; n <= pref::kMaxLoopVariants; ++n) {
        auto d = design(n, n * (n - 1) / 2 >= 2 ? 2 : 0, 1000 + n);
        if (n * (n - 1) / 2 + d.repeats > pref::kMaxLoopTrials) {
            d.pairs.clear();
            for (std::size_t i = 0; i < n; ++i)
                for (std::size_t k = 1; k <= 3; ++k) d.pairs.push_back({d.variants[i].id, d.variants[(i + k) % n].id});
        }
        const std::size_t pairs = d.pairs.empty() ? n * (n - 1) / 2 : d.pairs.size();
        auto p = pref::planListeningPackage(d);
        if (!p.ok()) std::printf("n=%zu %s %s\n", n, p.error().code.c_str(), p.error().message.c_str());
        CHECK(p.ok());
        if (checkPackage(p.value(), pairs + d.repeats) != 0) { std::printf("n=%zu\n", n); return 1; }
        // Every pair appears exactly once as an original.
        std::set<std::string> seen;
        for (const auto& t : p.value().trials)
            if (t.repeatOf == 0) CHECK(seen.insert(pairKey(t.a, t.b)).second);
        CHECK(seen.size() == pairs);
    }
    // n = 2 with one pair: a repeat cannot be spaced 2 apart.
    CHECK(pref::planListeningPackage(design(2, 1)).error().code == "pref.loop.repeats");
    // Determinism, and a different seed changes the order.
    auto p1 = pref::planListeningPackage(design(6, 3, 42)).take();
    auto p2 = pref::planListeningPackage(design(6, 3, 42)).take();
    auto p3 = pref::planListeningPackage(design(6, 3, 43)).take();
    CHECK(pref::loopKeyJson(p1).dump() == pref::loopKeyJson(p2).dump());
    CHECK(pref::blankSheetCsv(p1) == pref::blankSheetCsv(p2));
    CHECK(pref::loopKeyJson(p1).dump() != pref::loopKeyJson(p3).dump());
    CHECK(p1.id != p3.id);
    // Key round trip.
    auto back = pref::parseLoopKey(pref::loopKeyJson(p1).dump(1));
    CHECK(back.ok());
    CHECK(pref::loopKeyJson(back.value()).dump() == pref::loopKeyJson(p1).dump());
    CHECK(pref::parseLoopKey("{").error().code == "pref.loop.key");
    CHECK(pref::parseLoopKey("{\"schema\":\"other\"}").error().code == "pref.loop.key");
    // A tampered key (trial naming an unknown variant) is refused.
    Json bad = pref::loopKeyJson(p1);
    bad["trials"].mutArray()[0]["a"] = Json("ghost");
    CHECK(pref::parseLoopKey(bad.dump()).error().code == "pref.loop.key");
    // The blank sheet names the package, has an empty provenance and no variant id.
    const std::string sheet = pref::blankSheetCsv(p1);
    CHECK(sheet.rfind(pref::kLoopSheetMagic, 0) == 0);
    CHECK(sheet.find("package," + p1.id) != std::string::npos);
    CHECK(sheet.find("provenance,\n") != std::string::npos);
    for (const auto& v : p1.variants) CHECK(sheet.find(v.id) == std::string::npos);
    CHECK(p1.clipName(7, 'A') == "trial007_A.wav");
    return 0;
}

int filesSection(const fs::path& fixtures, const fs::path& scratch) {
    fs::remove_all(scratch);
    fs::create_directories(scratch);
    pref::LoopDesign d;
    for (const char* v : {"v1", "v2", "v3", "v4"}) d.variants.push_back({v, (fixtures / "clips" / (std::string(v) + ".clip")).string()});
    d.repeats = 2;
    auto p = pref::planListeningPackage(d).take();
    const fs::path folder = scratch / "listen";
    // Key inside the folder (the folder itself, a file in it, a nested file, a mixed-case spelling): refused, nothing written.
    CHECK(pref::pathInsideFolder((folder / "key.json").string(), folder.string()));
    CHECK(!pref::pathInsideFolder((scratch / "listen-key.json").string(), folder.string()));
    CHECK(!pref::pathInsideFolder((scratch / "listenx" / "k.json").string(), folder.string()));
    for (const fs::path& inside : {folder, folder / "key.json", folder / "sub" / "key.json", scratch / "LISTEN" / "Key.json"}) {
        auto s = pref::writeListeningPackage(p, folder.string(), inside.string());
        CHECK(!s.ok() && s.error().code == "pref.loop.key_inside");
        CHECK(!fs::exists(folder));
    }
    // A missing clip: refused before anything is written.
    auto missing = p;
    missing.variants[0].clip = (fixtures / "clips" / "nope.clip").string();
    CHECK(pref::writeListeningPackage(missing, folder.string(), (scratch / "key.json").string()).error().code == "pref.loop.clip");
    CHECK(!fs::exists(folder) && !fs::exists(scratch / "key.json"));
    // Written package: the folder holds only the clips and the sheet; the key is outside.
    const fs::path keyPath = scratch / "keys" / "key.json";
    auto w = pref::writeListeningPackage(p, folder.string(), keyPath.string());
    if (!w.ok()) std::printf("%s %s\n", w.error().code.c_str(), w.error().message.c_str());
    CHECK(w.ok());
    CHECK(fs::exists(keyPath) && !pref::pathInsideFolder(keyPath.string(), folder.string()));
    std::set<std::string> names;
    for (const auto& e : fs::directory_iterator(folder)) names.insert(e.path().filename().string());
    CHECK(names.size() == p.trials.size() * 2 + 1);
    CHECK(names.count(pref::kLoopSheetName) == 1);
    for (const auto& t : p.trials) {
        CHECK(names.count(p.clipName(t.trial, 'A')) == 1 && names.count(p.clipName(t.trial, 'B')) == 1);
        const auto src = [&](const std::string& id) {
            for (const auto& v : p.variants)
                if (v.id == id) return fs::path(v.clip);
            return fs::path();
        };
        CHECK(readFile(folder / p.clipName(t.trial, 'A')) == readFile(src(t.a)));
        CHECK(readFile(folder / p.clipName(t.trial, 'B')) == readFile(src(t.b)));
    }
    for (const auto& n : names)
        for (const auto& v : p.variants) CHECK(n.find(v.id + ".") == std::string::npos && n.find("key") == std::string::npos);
    const std::string sheet = readFile(folder / pref::kLoopSheetName);
    CHECK(sheet == pref::blankSheetCsv(p));
    auto key = pref::parseLoopKey(readFile(keyPath));
    CHECK(key.ok() && pref::loopKeyJson(key.value()).dump() == pref::loopKeyJson(p).dump());
    // A second write is refused (no overwrite).
    CHECK(pref::writeListeningPackage(p, folder.string(), (scratch / "key2.json").string()).error().code == "pref.loop.exists");
    CHECK(!fs::exists(scratch / "key2.json"));
    return 0;
}

int sheetSection(const pref::LoopPackage& key, const fs::path& fixtures) {
    auto blank = pref::parseListeningSheet(key, readFile(fixtures / "sheet-blank.csv"));
    CHECK(blank.ok() && blank.value().rated() == 0 && blank.value().provenance.empty());
    auto syn = pref::parseListeningSheet(key, readFile(fixtures / "sheet-synthetic.csv"));
    CHECK(syn.ok() && syn.value().rated() == 8 && syn.value().provenance == pref::kProvenanceSyntheticTest);
    CHECK(pref::parseListeningSheet(key, readFile(fixtures / "sheet-bad-provenance.csv")).error().code == "pref.loop.provenance");
    CHECK(pref::parseListeningSheet(key, readFile(fixtures / "sheet-other-package.csv")).error().code == "pref.loop.sheet");

    const std::string head = "# midigenesis listening sheet v1\npackage," + key.id + "\nprovenance,synthetic-test\ntrial,clip_a,clip_b,choice\n";
    auto rows = [&](const std::vector<std::string>& c) {
        std::string s = head;
        for (std::size_t i = 0; i < c.size(); ++i) s += std::to_string(i + 1) + ",x,y," + c[i] + "\n";
        return s;
    };
    // Aliases, case, spaces, quotes, CRLF, BOM, a trailing note column.
    std::string crlf = "\xEF\xBB\xBF" + rows({"a", " b ", "=", "Same", "\"A\"", "", "same", "B"});
    for (std::size_t i = 0; (i = crlf.find('\n', i)) != std::string::npos; i += 2) crlf.insert(i, "\r");
    auto alias = pref::parseListeningSheet(key, crlf);
    CHECK(alias.ok());
    using C = pref::SheetChoice;
    const std::vector<C> expect{C::A, C::B, C::Same, C::Same, C::A, C::None, C::Same, C::B};
    CHECK(alias.value().choices == expect && alias.value().rated() == 7);
    CHECK(pref::parseListeningSheet(key, head + "1,x,y,A,liked the bass\n2,x,y,,\n3,x,y,\n4,x,y,\n5,x,y,\n6,x,y,\n7,x,y,\n8,x,y,\n").ok());
    // Refusals.
    CHECK(pref::parseListeningSheet(key, rows({"A", "A", "C", "A", "A", "A", "A", "A"})).error().code == "pref.loop.sheet");  // bad choice
    CHECK(pref::parseListeningSheet(key, rows({"A", "A", "A", "A", "A", "A", "A"})).error().code == "pref.loop.sheet");       // missing trial
    CHECK(pref::parseListeningSheet(key, rows({"A", "A", "A", "A", "A", "A", "A", "A", "A"})).error().code == "pref.loop.sheet");  // unknown trial 9
    CHECK(pref::parseListeningSheet(key, head + "1,x,y,A\n1,x,y,B\n2,x,y,\n3,x,y,\n4,x,y,\n5,x,y,\n6,x,y,\n7,x,y,\n8,x,y,\n").error().code == "pref.loop.sheet");
    CHECK(pref::parseListeningSheet(key, "trial,clip_a,clip_b,choice\n").error().code == "pref.loop.sheet");  // no magic
    std::string noProv = rows({"A", "", "", "", "", "", "", ""});
    noProv.replace(noProv.find("synthetic-test"), 14, "my-ears");
    CHECK(pref::parseListeningSheet(key, noProv).error().code == "pref.loop.provenance");
    // Blank provenance is fine while nothing is rated.
    std::string blankProv = rows({"", "", "", "", "", "", "", ""});
    blankProv.replace(blankProv.find("synthetic-test"), 14, "");
    CHECK(pref::parseListeningSheet(key, blankProv).ok());
    return 0;
}

int rankSection(const pref::LoopPackage& key, const fs::path& fixtures) {
    // Blank sheet: no data, every weight unknown, package order, consistency unknown.
    auto blank = pref::parseListeningSheet(key, readFile(fixtures / "sheet-blank.csv")).take();
    auto r0 = pref::rankListeningSheet(key, blank).take();
    CHECK(r0.rated == 0 && r0.trials == 8 && r0.fit.dataLabel == "no data" && !r0.ownerListening && !r0.synthetic);
    CHECK(!r0.consistencyRate && !r0.sideARate && r0.repeats == 2 && r0.repeatsRated == 0);
    CHECK(r0.ranking.size() == 4);
    for (std::size_t i = 0; i < 4; ++i) {
        CHECK(r0.ranking[i].id == key.variants[i].id && r0.ranking[i].position == i + 1);
        CHECK(!r0.ranking[i].compared && !r0.ranking[i].weight && !r0.ranking[i].preferredOverAverage && !r0.ranking[i].strength);
    }
    const std::string t0 = pref::loopResultText(r0);
    CHECK(t0.find("consistency: unknown (0 of 0 repeated pairs)") != std::string::npos);
    CHECK(t0.find("owner_listening=no") != std::string::npos && t0.find("rated=0/8") != std::string::npos);

    // Filled synthetic sheet: the ranking changes to the order the choices imply.
    auto syn = pref::parseListeningSheet(key, readFile(fixtures / "sheet-synthetic.csv")).take();
    auto r1 = pref::rankListeningSheet(key, syn).take();
    CHECK(r1.rated == 8 && r1.synthetic && !r1.ownerListening && r1.provenance == pref::kProvenanceSyntheticTest);
    CHECK(r1.fit.dataLabel.find("synthetic") != std::string::npos && r1.fit.userComparisons == 0 && r1.fit.syntheticComparisons == 8);
    // Hand-counted: trial 7 repeats trial 1 (v1 both times) -> consistent; trial 8 repeats trial 2 (v3 then v4) -> not.
    CHECK(r1.repeatsRated == 2 && r1.consistent == 1 && r1.consistencyRate && near(*r1.consistencyRate, 0.5));
    CHECK(r1.decisive == 8 && r1.sideAChosen == 4 && r1.sideARate && near(*r1.sideARate, 0.5));
    // Oracle: an independent fit on hand-written comparisons.
    const std::vector<pref::Comparison> oracle = {
        {"v1", "v2", 1, "", pref::Provenance::Synthetic},  {"v3", "v4", 1, "", pref::Provenance::Synthetic},
        {"v2", "v3", -1, "", pref::Provenance::Synthetic}, {"v1", "v4", 1, "", pref::Provenance::Synthetic},
        {"v3", "v1", -1, "", pref::Provenance::Synthetic},  {"v4", "v2", -1, "", pref::Provenance::Synthetic},
        {"v2", "v1", -1, "", pref::Provenance::Synthetic}, {"v4", "v3", 1, "", pref::Provenance::Synthetic}};
    auto fit = pref::fitBradleyTerry(oracle).take();
    double z = 0.0;
    for (const auto& s : fit.ranking) z += std::exp(s.strength);
    CHECK(r1.ranking.size() == 4 && r1.ranking[0].id == "v1" && r1.ranking[1].id == "v3");
    double sum = 0.0;
    for (std::size_t i = 0; i < r1.ranking.size(); ++i) {
        const auto& w = r1.ranking[i];
        CHECK(w.compared && w.strength && w.weight && w.preferredOverAverage && w.position == i + 1);
        CHECK(w.id == fit.ranking[i].id && near(*w.strength, fit.ranking[i].strength) && w.comparisons == fit.ranking[i].comparisons);
        CHECK(near(*w.preferredOverAverage, 1.0 / (1.0 + std::exp(-fit.ranking[i].strength))));
        CHECK(near(*w.weight, std::exp(fit.ranking[i].strength) / z));
        sum += *w.weight;
    }
    CHECK(near(sum, 1.0));
    CHECK(r1.ranking[0].comparisons == 4);
    const auto comps = pref::sheetComparisons(key, syn);
    CHECK(comps.size() == 8);
    for (std::size_t i = 0; i < 8; ++i) CHECK(comps[i].a == oracle[i].a && comps[i].b == oracle[i].b && comps[i].outcome == oracle[i].outcome);
    const std::string t1 = pref::loopResultText(r1);
    CHECK(t1.find("consistency: 0.500 (1 of 2 repeated pairs)") != std::string::npos);
    CHECK(t1.find("side_a_share: 0.500 (4 of 8 decisive choices)") != std::string::npos);
    CHECK(t1.find("owner_listening=no") != std::string::npos && t1.find(pref::kLoopSyntheticNote) != std::string::npos);
    CHECK(t1.find("1. v1 weight=") != std::string::npos);
    const Json j = pref::loopResultJson(r1);
    CHECK(j["schema"].asString() == pref::kLoopRankSchema && j["ownerListening"].asBool(true) == false && j["synthetic"].asBool());
    CHECK(near(j["consistencyRate"].asDouble(), 0.5) && j["ranking"].size() == 4);
    CHECK(pref::loopResultJson(r0)["consistencyRate"].isNull());

    // Partly rated: only trial 1 and 7 (the repeated pair); v3 and v4 are not compared and stay unknown, listed last.
    auto part = syn;
    for (std::size_t i = 0; i < part.choices.size(); ++i)
        if (i != 0 && i != 6) part.choices[i] = pref::SheetChoice::None;
    auto r2 = pref::rankListeningSheet(key, part).take();
    CHECK(r2.rated == 2 && r2.repeatsRated == 1 && r2.consistent == 1);
    CHECK(r2.ranking[0].id == "v1" && r2.ranking[1].id == "v2" && r2.ranking[2].id == "v3" && r2.ranking[3].id == "v4");
    CHECK(!r2.ranking[2].compared && !r2.ranking[2].weight && near(*r2.ranking[0].weight + *r2.ranking[1].weight, 1.0));
    CHECK(pref::loopResultText(r2).find("v3 weight=unknown preferred_over_average=unknown") != std::string::npos);
    // All "=": strengths 0, consistency still counted; no decisive choice -> side-A share unknown.
    auto same = syn;
    for (auto& c : same.choices) c = pref::SheetChoice::Same;
    auto r3 = pref::rankListeningSheet(key, same).take();
    CHECK(r3.consistent == 2 && near(*r3.consistencyRate, 1.0) && r3.decisive == 0 && !r3.sideARate);
    for (const auto& w : r3.ranking) CHECK(near(*w.strength, 0.0) && near(*w.weight, 0.25));
    // Disconnected graph (trials 1 and 2 only: {v1,v2} and {v3,v4}) -> reported insufficient.
    auto disc = syn;
    for (std::size_t i = 2; i < disc.choices.size(); ++i) disc.choices[i] = pref::SheetChoice::None;
    auto r4 = pref::rankListeningSheet(key, disc).take();
    CHECK(!r4.fit.connected && r4.fit.sufficiency == "insufficient");
    // A sheet of another package or length is refused.
    auto other = syn;
    other.packageId = "lp-00000000000000ff";
    CHECK(pref::rankListeningSheet(key, other).error().code == "pref.loop.sheet");
    other = syn;
    other.choices.pop_back();
    CHECK(pref::rankListeningSheet(key, other).error().code == "pref.loop.sheet");
    // Generated synthetic sheets are always labelled synthetic-test and parse back.
    const std::string gen = pref::syntheticSheetCsv(key, {{"v1", 2.0}, {"v2", 0.0}, {"v3", 1.0}, {"v4", -1.0}}, 5);
    CHECK(gen.find("provenance,synthetic-test") != std::string::npos);
    auto gs = pref::parseListeningSheet(key, gen);
    CHECK(gs.ok() && gs.value().rated() == 8 && !pref::rankListeningSheet(key, gs.value()).value().ownerListening);
    CHECK(gen == pref::syntheticSheetCsv(key, {{"v1", 2.0}, {"v2", 0.0}, {"v3", 1.0}, {"v4", -1.0}}, 5));
    return 0;
}

std::size_t events(ws::WorkspaceStore& s) { return s.read().value()->events(100000).value().size(); }

Result<orch::StoredCandidate> addNote(ws::WorkspaceService& song, const ws::TaskId& task, int pitch) {
    auto base = song.snapshot("main");
    if (!base.ok()) return base.error();
    orch::NotePatch p;
    p.add = {orch::NoteAdd{"Bass", pitch, mgtest::kModeBar / 2, mgtest::kModeBar / 4, 96}};
    auto r = orch::checkNotePatch(base.value().envelope.score, orch::IngestScope::bars("bass_specialist", 1, 4, {"Bass"}), p);
    if (r.outcome != orch::IngestOutcome::Accepted) return Error{"test.ingest", "patch"};
    return orch::storeIngestedCandidate(song, ws::processIdGenerator(), task, orch::CandidateProvenance{"bass_specialist", "offline", "scripted-fixture", true},
                                        base.value(), r, ws::UtcTime{1700000000000});
}

int importSection() {
    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids;
    auto song = ws::WorkspaceService::create(store, "listen", ids).take();
    auto person = ws::DocumentBridge::attach(song).take();
    CHECK(person.edit(mgtest::modeSong(), "seed").ok());
    orch::SessionService sessions(store, ids, mgtest::StepClock{});
    const auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main").take();
    const ws::TaskId task = mgtest::taskId(sessions, sid, "bass@s01");
    const auto c1 = addNote(song, task, 40).take();
    const auto c2 = addNote(song, task, 45).take();
    const auto c3 = addNote(song, task, 50).take();
    pref::LoopDesign d;
    d.variants = {{c1.recordHash, "c1.wav"}, {c2.recordHash, "c2.wav"}, {c3.recordHash, "c3.wav"}};
    d.repeats = 1;
    auto pkg = pref::planListeningPackage(d).take();
    CHECK(pkg.trials.size() == 4);
    const auto revision = song.snapshot("main").value().token;
    const std::size_t e0 = events(store);

    // Ranking by "your choices" before any import: preference unknown for every candidate.
    orch::RankingCriteria crit;
    crit.preferenceWeight = 1.0;
    auto before = orch::rankVariants(song, {c1.recordHash, c2.recordHash, c3.recordHash}, crit).take();
    CHECK(before.preferenceChoices == 0);
    for (const auto& row : before.order) CHECK(!row.relevance);

    // Synthetic sheet refused, nothing written.
    auto synSheet = pref::parseListeningSheet(pkg, pref::syntheticSheetCsv(pkg, {{c1.recordHash, 1.0}}, 3)).take();
    CHECK(orch::importListeningSheet(song, ids, pkg, synSheet, orch::TaskActor::user(), ws::UtcTime{1700000600000}).error().code == "orch.listening.synthetic");
    CHECK(events(store) == e0);

    // Code-path sheet (in memory only, never on disk, not listening): every trial names c3 as preferred (or c3 absent -> "=").
    std::string text = pref::blankSheetCsv(pkg);
    text.replace(text.find("provenance,\n"), 12, std::string("provenance,") + pref::kProvenanceOwnerRun + "\n");
    for (const auto& t : pkg.trials) {
        const std::string row = std::to_string(t.trial) + "," + pkg.clipName(t.trial, 'A') + "," + pkg.clipName(t.trial, 'B') + ",";
        const auto pos = text.find(row);
        CHECK(pos != std::string::npos);
        const char* c = t.a == c3.recordHash ? "A" : (t.b == c3.recordHash ? "B" : "=");
        text.insert(pos + row.size(), c);
    }
    auto ownerSheet = pref::parseListeningSheet(pkg, text).take();
    CHECK(ownerSheet.rated() == 4 && ownerSheet.provenance == pref::kProvenanceOwnerRun);
    // Ranking an owner-run sheet is the only case that reports owner listening (code path; nothing is listened to here).
    auto ownerRank = pref::rankListeningSheet(pkg, ownerSheet).take();
    CHECK(ownerRank.ownerListening && !ownerRank.synthetic && ownerRank.fit.dataLabel == "local user comparisons" && ownerRank.fit.userComparisons == 4);
    CHECK(pref::loopResultText(ownerRank).find("owner_listening=yes") != std::string::npos);
    CHECK(pref::loopResultText(ownerRank).find(pref::kLoopSyntheticNote) == std::string::npos);
    CHECK(ownerRank.ranking[0].id == c3.recordHash);
    // Agent actor refused; an empty owner-run sheet refused; both write nothing.
    CHECK(orch::importListeningSheet(song, ids, pkg, ownerSheet, orch::TaskActor::agent("producer"), ws::UtcTime{1700000600000}).error().code ==
          "orch.listening.actor");
    auto empty = ownerSheet;
    for (auto& c : empty.choices) c = pref::SheetChoice::None;
    CHECK(orch::importListeningSheet(song, ids, pkg, empty, orch::TaskActor::user(), ws::UtcTime{1700000600000}).error().code == "orch.listening.empty");
    CHECK(events(store) == e0);

    auto imp = orch::importListeningSheet(song, ids, pkg, ownerSheet, orch::TaskActor::user(), ws::UtcTime{1700000600000});
    if (!imp.ok()) std::printf("%s %s\n", imp.error().code.c_str(), imp.error().message.c_str());
    CHECK(imp.ok() && imp.value().recorded == 4 && imp.value().skipped == 0 && imp.value().unrated == 0 && imp.value().task == task);
    CHECK(events(store) == e0 + 4);
    auto active = orch::activePreferences(song, task).take();
    CHECK(active.size() == 4);
    for (std::size_t i = 0; i < active.size(); ++i) {
        CHECK(active[i].reason == orch::listeningReason(pkg.id, pkg.trials[i].trial));
        CHECK(active[i].first == pkg.trials[i].a && active[i].second == pkg.trials[i].b);
    }
    CHECK(orch::listeningReason(pkg.id, 3) == "blind listening " + pkg.id + " trial 3");
    // The MG-506 ranking by "your choices" now puts c3 first.
    auto after = orch::rankVariants(song, {c1.recordHash, c2.recordHash, c3.recordHash}, crit).take();
    CHECK(after.preferenceChoices == 4 && after.order[0].candidate == c3.recordHash && after.order[0].relevance);
    // Second import: nothing new.
    auto again = orch::importListeningSheet(song, ids, pkg, ownerSheet, orch::TaskActor::user(), ws::UtcTime{1700000700000}).take();
    CHECK(again.recorded == 0 && again.skipped == 4 && events(store) == e0 + 4);
    // The music did not change.
    CHECK(song.snapshot("main").value().token == revision);
    // Read-only workspace refused.
    store.setReadOnly(true);
    CHECK(orch::importListeningSheet(song, ids, pkg, ownerSheet, orch::TaskActor::user(), ws::UtcTime{1700000800000}).error().code == "ws.service.read_only");
    store.setReadOnly(false);
    // Variants that are not candidates are refused before writing.
    pref::LoopDesign bogus;
    bogus.variants = {{"aaaa", "a.wav"}, {"bbbb", "b.wav"}, {"cccc", "c.wav"}};
    bogus.repeats = 0;
    auto bpkg = pref::planListeningPackage(bogus).take();
    std::string btext = pref::blankSheetCsv(bpkg);
    btext.replace(btext.find("provenance,\n"), 12, "provenance,owner-run\n");
    btext.replace(btext.find("_B.wav,\n"), 8, "_B.wav,A\n");
    auto bsheet = pref::parseListeningSheet(bpkg, btext).take();
    auto br = orch::importListeningSheet(song, ids, bpkg, bsheet, orch::TaskActor::user(), ws::UtcTime{1700000900000});
    CHECK(!br.ok() && (br.error().code.rfind("cand.", 0) == 0 || br.error().code.rfind("ws.", 0) == 0));  // unknown record: the blob store refuses
    CHECK(events(store) == e0 + 4);
    return 0;
}

int runAll(int argc, char** argv) {
    if (argc < 3) {
        std::printf("usage: preference_loop_check <fixtures/listening_loop> <scratch dir>\n");
        return 2;
    }
    const fs::path fixtures = argv[1];
    const fs::path scratch = argv[2];
    if (plannerSection() != 0) return 1;
    if (filesSection(fixtures, scratch) != 0) return 1;
    auto key = pref::parseLoopKey(readFile(fixtures / "key.json"));
    if (!key.ok()) std::printf("%s %s\n", key.error().code.c_str(), key.error().message.c_str());
    CHECK(key.ok() && key.value().id == "lp-5e7a1c0de0000632" && key.value().trials.size() == 8 && key.value().maxSideImbalance == 0);
    if (sheetSection(key.value(), fixtures) != 0) return 1;
    if (rankSection(key.value(), fixtures) != 0) return 1;
    if (importSection() != 0) return 1;
    // Timing (informational): plan + rank of the largest package.
    const auto t0 = std::chrono::steady_clock::now();
    auto big = design(32, 8, 9);
    big.pairs.clear();
    for (std::size_t i = 0; i < 32; ++i)
        for (std::size_t k = 1; k <= 6; ++k) big.pairs.push_back({big.variants[i].id, big.variants[(i + k) % 32].id});
    auto bp = pref::planListeningPackage(big);
    CHECK(bp.ok() && bp.value().trials.size() == 200);
    std::map<std::string, double> strengths;
    for (std::size_t i = 0; i < 32; ++i) strengths[big.variants[i].id] = static_cast<double>(i) / 10.0;
    auto bs = pref::parseListeningSheet(bp.value(), pref::syntheticSheetCsv(bp.value(), strengths, 11));
    CHECK(bs.ok() && pref::rankListeningSheet(bp.value(), bs.value()).ok());
    const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t0).count();
    std::printf("timing: plan + synthetic sheet + rank of 32 variants / 200 trials: %lld ms (informational)\n", static_cast<long long>(ms));
    std::printf("preference_loop_check: OK\n");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(preference_loop_check, int argc, char** argv) { return runAll(argc, argv); }
