// Qt-free percussion fill-intent and ranking check (MG-2373, extends MG-209; contract
// specs/2373-mg-2373-extends-mg-209-percussion-specialist/contracts/fill-intent.md).
// Mode `fills` (backlog.r8_100.ac01): hand-placed drums with a tom fill and a density fill, a five-hand chord inside a fill
// bar and a timing slip outside any fill; fill intents listed apart from the findings, in-fill marks, the unmarked document
// unchanged, edge cases. Mode `ranking` (backlog.r8_100.ac02): every proposeGrooves candidate's score and order against an
// independent oracle (genre match, density fit, fill recomputed from the candidate's own hits), and planted rankings
// refused. Offline; no provider.
#include "mg_test_main.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <exception>
#include <stdexcept>
#include <functional>
#include <string>
#include <vector>

#include "midigenesis/generators/genre_profiles.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/orchestration/percussion_specialist.h"
#include "midigenesis/orchestration/state.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
namespace orch = mg::orch;
constexpr Tick kBar = 384;  // PPQ 96, 4/4

mgl::Project projectFrom(const std::string& text) {
    auto r = mgl::parseText(text);
    if (!r.ok()) throw std::runtime_error("parse failed");
    mgl::Project p;
    p.plan = *r.document;
    auto c = mgl::compile(p.plan);
    if (!c.ok()) throw std::runtime_error("compile failed");
    p.score = *c.composition;
    return p;
}

void put(mgl::Project& p, const std::string& name, Tick start, int key) {
    for (auto& t : p.score.tracks)
        if (t.name == name) {
            Note n;
            n.id = p.score.allocateId();
            n.start = start;
            n.duration = 24;
            n.pitch = key;
            t.notes.push_back(n);
            t.sortEvents();
            return;
        }
    throw std::runtime_error("no track " + name);
}

orch::Snapshot snap(const mgl::Project& p) { return orch::buildSnapshot(p, {}, 1, 0); }

const char* kHand =
    "MGL 1\nPPQ 96\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS\nSECTION B 4 BARS\nTRACK DRUMS { ROLE drums; CHANNEL 10 }\n"
    "TRACK PERC { ROLE percussion; CHANNEL 10 }\n";

mgl::Project fillFixture() {
    mgl::Project p = projectFrom(kHand);
    for (int b = 0; b < 8; ++b) {
        if (b == 3 || b == 7) continue;
        put(p, "DRUMS", b * kBar, 36);
        put(p, "DRUMS", b * kBar + 192, 38);
    }
    put(p, "DRUMS", 1 * kBar + 10, 42);         // bar 2: off the grid (perc.timing), not a fill bar
    put(p, "DRUMS", 3 * kBar, 36);              // bar 4 (end of A): a tom fill
    put(p, "DRUMS", 3 * kBar + 192, 45);
    for (int i = 0; i < 6; ++i) put(p, "DRUMS", 7 * kBar + i * 48, 38);  // bar 8 (end of B): 6 snares, density
    for (int k : {39, 42, 49, 51, 57}) put(p, "DRUMS", 7 * kBar + 336, k);  // five hands at once inside the fill bar
    for (int b = 0; b < 8; ++b) put(p, "PERC", b * kBar, 70);  // one shaker per bar
    put(p, "PERC", 3 * kBar + 96, 70);          // bar 4: 3 shakers, density fill of PERC in A
    put(p, "PERC", 3 * kBar + 288, 70);
    return p;
}

// The document without the MG-2373 keys.
Json stripMarks(Json doc) {
    doc.mutObject().erase("fill_intents");
    for (auto& f : doc["findings"].mutArray()) f.mutObject().erase("in_fill");
    return doc;
}

int checkFills() {
    const auto s = snap(fillFixture());
    const auto plain = orch::analysePercussion(s);
    orch::PercOptions mark;
    mark.markFillIntents = true;
    const auto marked = orch::analysePercussion(s, mark);
    // Intents: (4, DRUMS, toms), (4, PERC, density), (8, DRUMS, density); bar then track.
    CHECK(marked.fillIntents.size() == 3);
    const auto& a = marked.fillIntents[0];
    const auto& b = marked.fillIntents[1];
    const auto& c = marked.fillIntents[2];
    CHECK(a.track == "DRUMS" && a.bar == 4 && a.reason == "toms" && a.hits == 2 && a.section == s.project.score.sections[0].label);
    CHECK(b.track == "PERC" && b.bar == 4 && b.reason == "density" && b.hits == 3 && std::abs(b.othersMean - 1.0) < 1e-9);
    CHECK(c.track == "DRUMS" && c.bar == 8 && c.reason == "density" && c.hits == 11 && std::abs(c.othersMean - 2.0) < 1e-9);
    // Apart from playability: same findings, playable and summary as unmarked.
    CHECK(marked.findings.size() == plain.findings.size() && !marked.findings.empty());
    for (std::size_t i = 0; i < plain.findings.size(); ++i) CHECK(marked.findings[i].code == plain.findings[i].code && marked.findings[i].bar == plain.findings[i].bar);
    CHECK(marked.playable == plain.playable && !plain.playable && marked.summary == plain.summary);
    bool limbsInFill = false, timingOutside = false;
    for (const auto& f : marked.findings) {
        if (f.code == "perc.limbs" && f.bar == 8) limbsInFill = f.inFill;
        if (f.code == "perc.timing" && f.bar == 2) timingOutside = !f.inFill;
        CHECK(!f.code.empty() && f.code.rfind("perc.", 0) == 0 && f.code != "perc.fill");
    }
    CHECK(limbsInFill && timingOutside);
    for (const auto& f : plain.findings) CHECK(!f.inFill);
    // Documents: unmarked has no marks and equals the marked one without them.
    const Json dp = orch::percussionReviewToJson(plain), dm = orch::percussionReviewToJson(marked);
    CHECK(!dp.contains("fill_intents") && dm.contains("fill_intents") && dm["fill_intents"].size() == 3);
    for (const auto& f : dp["findings"].asArray()) CHECK(!f.contains("in_fill"));
    for (const auto& f : dm["findings"].asArray()) CHECK(f.contains("in_fill"));
    CHECK(stripMarks(dm).dump() == dp.dump());
    CHECK(dm["fill_intents"].asArray()[0]["reason"].asString() == "toms");
    // A song whose only notable bars are fills stays playable.
    {
        mgl::Project p = projectFrom(kHand);
        for (int b = 0; b < 8; ++b) put(p, "DRUMS", b * kBar, 36);
        put(p, "DRUMS", 3 * kBar + 96, 45);
        const auto r = orch::analysePercussion(snap(p), mark);
        CHECK(r.playable && r.findings.empty() && r.fillIntents.size() == 1 && r.fillIntents[0].reason == "toms");
    }
    // Edge cases: one-bar section (density never, a tom still), empty other bars, no drum track.
    {
        mgl::Project p = projectFrom("MGL 1\nPPQ 96\nKEY C_MAJOR\nMETER 4/4\nSECTION A 1 BARS\nSECTION B 2 BARS\nTRACK DRUMS { ROLE drums; CHANNEL 10 }\n");
        for (int i = 0; i < 6; ++i) put(p, "DRUMS", i * 48, 38);   // one-bar A: many hits, no tom
        for (int i = 0; i < 5; ++i) put(p, "DRUMS", 2 * kBar + i * 48, 38);  // B: empty bar 2, busy bar 3
        const auto r = orch::analysePercussion(snap(p), mark);
        CHECK(r.fillIntents.empty());
        put(p, "DRUMS", 0 + 288, 45);  // a tom in the one-bar section
        const auto t = orch::analysePercussion(snap(p), mark);
        CHECK(t.fillIntents.size() == 1 && t.fillIntents[0].bar == 1 && t.fillIntents[0].reason == "toms" && t.fillIntents[0].othersMean == 0);
    }
    {
        mgl::Project p = projectFrom("MGL 1\nPPQ 96\nKEY C_MAJOR\nMETER 4/4\nSECTION A 2 BARS\nTRACK KEYS { ROLE pad }\n");
        const auto r = orch::analysePercussion(snap(p), mark);
        const Json d = orch::percussionReviewToJson(r);
        CHECK(r.error == "orch.perc.no_drums" && d["fill_intents"].isArray() && d["fill_intents"].size() == 0);
        CHECK(!orch::percussionReviewToJson(orch::analysePercussion(snap(p))).contains("fill_intents"));
    }
    std::printf("fills: 3 intents (toms, density, density) apart from %zu findings; limbs in the fill marked, timing outside not; unmarked bytes unchanged\n",
                marked.findings.size());
    return 0;
}

// ---- ranking oracle ----
const char* kFixture =
    "MGL 1\nCOMPOSITION \"Percussion fixture\"\nPPQ 96\nTEMPO 120\nKEY G_MAJOR\nMETER 4/4\nSECTION A 4 BARS\nSECTION B 4 BARS\n"
    "HARMONY { G | Em | C | D }\nTRACK DRUMS { ENGINE drums_rock; ROLE drums; CHANNEL 10 }\n"
    "TRACK BASS { ENGINE bass_root_fifth; ROLE bass }\nTRACK PADS { ENGINE pad_voice_led; ROLE pad }\n";

struct Ranked {
    std::string strategy;
    bool genreMatch = false, fill = false;
    double mean = 0, score = 0;
    int attempt = 0;
};

bool isTom(int k) { return k == 41 || k == 43 || k == 45 || k == 47 || k == 48 || k == 50; }

// Fill from the candidate's own hits: a tom in the last section bar, or last >= 1.5 x the mean of the other bars.
bool oracleFill(const std::vector<Note>& hits, Tick s0, int bars) {
    std::vector<int> per(static_cast<std::size_t>(bars), 0);
    bool tom = false;
    for (const auto& n : hits) {
        const int b = static_cast<int>((n.start - s0) / kBar);
        if (b < 0 || b >= bars) continue;
        ++per[static_cast<std::size_t>(b)];
        if (b == bars - 1 && isTom(n.pitch)) tom = true;
    }
    if (tom) return true;
    if (bars < 2 || per.back() == 0) return false;
    double others = 0;
    for (int b = 0; b < bars - 1; ++b) others += per[static_cast<std::size_t>(b)];
    others /= (bars - 1);
    return others > 0 && per.back() >= 1.5 * others;
}

double r4(double x) { return std::round(x * 10000.0) / 10000.0; }

struct Weights {
    double genre = 0.4, fit = 0.3, fill = 0.3;
    bool ignoreFit = false;
};

double oracleScore(const Ranked& r, double target, const Weights& w) {
    const double fit = w.ignoreFit ? 1.0 : (target > 0 ? std::clamp(1.0 - std::abs(r.mean - target) / std::max(target, 1.0), 0.0, 1.0) : 1.0);
    return r4(w.genre * (r.genreMatch ? 1 : 0) + w.fit * fit + w.fill * (r.fill ? 1 : 0));
}

// Empty = `list` is scored and ordered as the oracle says.
std::string judge(const std::vector<Ranked>& list, double target, const Weights& w = {}) {
    for (std::size_t i = 0; i < list.size(); ++i) {
        if (std::abs(oracleScore(list[i], target, w) - list[i].score) > 1e-9) return "score of " + list[i].strategy;
        if (i > 0 && (list[i - 1].score < list[i].score || (list[i - 1].score == list[i].score && list[i - 1].attempt > list[i].attempt)))
            return "order at " + std::to_string(i);
    }
    return {};
}

int attemptOf(const std::string& id) { return std::stoi(id.substr(5, id.find('-', 5) - 5)); }  // "perc-<n>-..."

int checkRanking() {
    const mgl::Project p = projectFrom(kFixture);
    const auto s = snap(p);
    const Section* sec = nullptr;
    for (const auto& x : s.project.score.sections)
        if (x.label == "B" || x.name == "B") sec = &x;
    CHECK(sec);
    const Tick s0 = s.project.score.timeMap.barToTick(sec->startBar);
    const Tick s1 = s.project.score.timeMap.barToTick(sec->startBar + sec->bars);
    double currentHits = 0;
    for (const auto& t : s.project.score.tracks)
        if (t.name == "DRUMS")
            for (const auto& n : t.notes) currentHits += (n.start >= s0 && n.start < s1) ? 1 : 0;
    const double currentMean = currentHits / sec->bars;
    struct Req {
        std::string genre;
        double lo, hi;
        bool fill;
    };
    std::size_t total = 0;
    std::vector<Ranked> withFill, withRange;
    double rangeTarget = 0;
    for (const Req& q : {Req{"", 0, 0, false}, Req{"techno", 0, 0, false}, Req{"", 4, 12, false}, Req{"synthwave", 0, 0, true}}) {
        orch::PercRequest r;
        r.section = "B";
        r.genre = q.genre;
        r.minHitsPerBar = q.lo;
        r.maxHitsPerBar = q.hi;
        r.fill = q.fill;
        r.candidates = 4;
        const auto out = orch::proposeGrooves(s, r);
        if (!out.ok()) {
            std::fprintf(stderr, "request genre=%s refused: %s\n", q.genre.c_str(), out.error.message.c_str());
            return 1;
        }
        double target = currentMean;
        if (q.lo > 0 && q.hi > 0) target = (q.lo + q.hi) / 2;
        std::vector<Ranked> list;
        for (const auto& c : out.candidates) {
            Ranked k;
            k.strategy = c.strategy;
            k.genreMatch = !out.genreStrategy.empty() && c.strategy == out.genreStrategy;
            CHECK(k.genreMatch == c.genreMatch);
            k.mean = static_cast<double>(c.hits.size()) / sec->bars;
            CHECK(std::abs(r4(k.mean) - c.meanHitsPerBar) < 1e-9);
            k.fill = oracleFill(c.hits, s0, sec->bars);
            CHECK(k.fill == c.fill);
            k.score = c.score;
            k.attempt = attemptOf(c.id);
            list.push_back(k);
        }
        const std::string verdict = judge(list, target);
        if (!verdict.empty()) {
            std::fprintf(stderr, "ranking (genre=%s) broke: %s\n", q.genre.c_str(), verdict.c_str());
            return 1;
        }
        if (!q.genre.empty() && !out.genreStrategy.empty()) {
            bool any = false;
            for (const auto& k : list) any = any || k.genreMatch;
            CHECK(any);
        }
        total += list.size();
        std::printf("ranking genre=%-9s range=%g..%g fill=%d: %zu candidates, scores", q.genre.c_str(), q.lo, q.hi, q.fill ? 1 : 0, list.size());
        for (const auto& k : list) std::printf(" %.4f", k.score);
        std::printf("\n");
        if (q.fill) withFill = list;
        if (q.lo > 0) {
            withRange = list;
            rangeTarget = target;
        }
    }
    CHECK(total >= 3 && withFill.size() >= 2 && !withRange.empty());
    // Planted rankings.
    auto rescore = [](std::vector<Ranked> l, double target, const Weights& w) {
        for (auto& k : l) k.score = oracleScore(k, target, w);
        std::stable_sort(l.begin(), l.end(), [](const Ranked& a, const Ranked& b) { return a.score > b.score; });
        return l;
    };
    std::vector<Ranked> reversed = withFill;
    std::reverse(reversed.begin(), reversed.end());
    std::vector<Ranked> noFill = rescore(withFill, currentMean, Weights{0.4, 0.3, 0.0, false});
    std::vector<Ranked> noFit = rescore(withRange, rangeTarget, Weights{0.4, 0.3, 0.3, true});
    bool fitDiffers = false;
    for (const auto& k : withRange) fitDiffers = fitDiffers || std::abs(oracleScore(k, rangeTarget, {}) - oracleScore(k, rangeTarget, Weights{0.4, 0.3, 0.3, true})) > 1e-9;
    CHECK(fitDiffers);  // the range request must exercise density fit for the plant to bite
    const std::string v1 = judge(reversed, currentMean), v2 = judge(noFill, currentMean), v3 = judge(noFit, rangeTarget);
    std::printf("planted reversed -> %s\nplanted fill weight dropped -> %s\nplanted density fit ignored -> %s\n", v1.c_str(), v2.c_str(), v3.c_str());
    CHECK(v1.rfind("order", 0) == 0 || v1.rfind("score", 0) == 0);
    CHECK(!v2.empty() && !v3.empty());
    CHECK(reversed.front().score != reversed.back().score || reversed.front().attempt != reversed.back().attempt);
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(perc_fill_ranking_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    try {
        if (mode == "fills") {
            if (checkFills()) return 1;
        } else if (mode == "ranking") {
            if (checkRanking()) return 1;
        } else {
            std::fprintf(stderr, "usage: perc_fill_ranking_check fills|ranking\n");
            return 2;
        }
    } catch (const std::exception& e) {
        std::fprintf(stderr, "exception: %s\n", e.what());
        return 1;
    }
    std::printf("perc_fill_ranking_check: OK\n");
    return 0;
}
