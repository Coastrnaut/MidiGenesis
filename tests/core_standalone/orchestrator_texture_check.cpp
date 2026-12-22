// MG-2374: the orchestrator (MG-211) chooses a voiced-pair texture on request, and its candidate ranking by separation
// and centrality is asserted. Fixture: an original inline MGL plan (lead, strings, bass, drums; sections A and B). Two
// oracles: every candidate of a voiced-pair request is a voiced pair (judged by an independent rule, not the product's
// isVoicedPair), and every proposal's candidates carry separation, centrality and score recomputed here from their notes,
// in descending score order. Planted behaviours that must fail: the style ignored (the passed MG-211 route), a pair rule
// that accepts three-note chords, candidates ranked ascending, candidates ranked by separation only. Offline, no provider.
// Contract: specs/2374-mg-2374-extends-mg-211-orchestrator-role/contracts/orchestrator-texture.md.
#include "mg_test_main.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <functional>
#include <map>
#include <string>
#include <vector>

#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/mgl/transaction.h"
#include "midigenesis/orchestration/orchestrator.h"
#include "midigenesis/orchestration/state.h"

using namespace mg;
namespace orch = mg::orch;

namespace {
int g_fail = 0;
void check(bool ok, const std::string& what) {
    if (ok) return;
    std::printf("FAIL %s\n", what.c_str());
    ++g_fail;
}

const char* kPlan =
    "MGL 1\nCOMPOSITION \"Texture fixture\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS\nSECTION B 4 BARS\n"
    "HARMONY { C | Am | F | G }\nTRACK LEAD { ENGINE contour_arch; ROLE lead; REGISTER C5..C6 }\n"
    "TRACK STRINGS { ENGINE ot_register_partition; ROLE strings; REGISTER G3..G5 }\n"
    "TRACK BASS { ENGINE bass_root_fifth; ROLE bass }\nTRACK DRUMS { ENGINE drums_rock; ROLE drums; CHANNEL 10 }\n";

std::unique_ptr<orch::CompositionState> makeState(const char* text) {
    auto r = mgl::parseText(text);
    if (!r.ok()) return nullptr;
    mgl::Project p;
    p.plan = *r.document;
    auto c = mgl::compile(p.plan);
    if (!c.ok()) return nullptr;
    p.score = *c.composition;
    auto s = orch::CompositionState::create(std::move(p));
    if (!s.ok()) return nullptr;
    return std::move(s.state);
}

// Independent voiced-pair oracle (FR-002 wording): per start tick exactly two notes 3..12 apart; never three sounding.
bool oraclePair(const std::vector<Note>& part, std::size_t maxGroup = 2) {
    if (part.empty()) return false;
    std::map<Tick, std::vector<int>> at;
    for (const auto& n : part) at[n.start].push_back(n.pitch);
    for (const auto& [t, ps] : at) {
        if (ps.size() < 2 || ps.size() > maxGroup) return false;
        const auto [lo, hi] = std::minmax_element(ps.begin(), ps.end());
        if (*hi - *lo < 3 || *hi - *lo > 12) return false;
        std::size_t sounding = 0;
        for (const auto& n : part) sounding += n.start <= t && t < n.start + n.duration;
        if (sounding > maxGroup) return false;
    }
    return true;
}

double medianOf(std::vector<int> v) {
    std::sort(v.begin(), v.end());
    const std::size_t m = v.size() / 2;
    return v.size() % 2 ? v[m] : (v[m - 1] + v[m]) / 2.0;
}
double round4(double x) { return std::round(x * 10000.0) / 10000.0; }

// Ranking oracle (US3): recompute separation, centrality and score from the candidate notes; check descending order.
std::string judgeRanking(const Composition& song, const std::string& track, Tick s0, Tick s1, const orch::OrcResult& res) {
    if (res.candidates.empty()) return "no candidates";
    for (std::size_t i = 0; i < res.candidates.size(); ++i) {
        const auto& c = res.candidates[i];
        std::vector<int> ps;
        for (const auto& n : c.notes) ps.push_back(n.pitch);
        const double med = medianOf(ps);
        double nearest = -1;
        for (const auto& t : song.tracks) {
            if (t.name == track || orch::orchestraLayer(t) != orch::OrcLayer::Foreground) continue;
            std::vector<int> fp;
            for (const auto& n : t.notes)
                if (n.start >= s0 && n.start < s1) fp.push_back(n.pitch);
            if (fp.empty()) continue;
            const double d = std::abs(med - medianOf(fp));
            nearest = nearest < 0 ? d : std::min(nearest, d);
        }
        const double sep = round4(nearest < 0 ? 1.0 : std::min(1.0, nearest / 12.0));
        const double centre = (res.instrument.low + res.instrument.high) / 2.0;
        const double half = std::max(1.0, (res.instrument.high - res.instrument.low) / 2.0);
        const double cent = round4(std::clamp(1.0 - std::abs(med - centre) / half, 0.0, 1.0));
        const std::string at = "candidate " + std::to_string(i + 1) + " (" + c.strategy + ")";
        if (std::abs(c.separation - sep) > 1e-9) return at + ": separation " + std::to_string(c.separation) + " vs " + std::to_string(sep);
        if (std::abs(c.centrality - cent) > 1e-9) return at + ": centrality";
        if (std::abs(c.score - round4(0.5 * sep + 0.5 * cent)) > 1e-9) return at + ": score";
        if (i > 0 && res.candidates[i - 1].score < c.score) return at + ": out of order";
    }
    return "";
}

std::string judgePairs(const orch::OrcResult& res, const std::function<bool(const std::vector<Note>&)>& rule) {
    if (!res.ok()) return "refused: " + res.error.code;
    if (res.candidates.empty()) return "no candidates";
    for (const auto& c : res.candidates)
        if (!rule(c.notes)) return c.strategy + " seed " + std::to_string(c.seed) + " is not a voiced pair";
    return "";
}
}  // namespace

MG_TEST_MAIN(orchestrator_texture_check) {
    auto st = makeState(kPlan);
    if (!st) {
        std::printf("FAIL fixture did not build\n");
        return 1;
    }
    const auto snap = st->current();
    const Composition& song = snap->project.score;
    const Tick s0 = song.timeMap.barToTick(4), s1 = song.timeMap.barToTick(8);

    orch::OrcRequest req;
    req.track = "STRINGS";
    req.section = "B";
    req.candidates = 3;
    orch::OrcRequest pairReq = req;
    pairReq.texture = orch::kVoicedPairTexture;

    // US1: every candidate is a voiced pair; non-pairs are dropped by name.
    const auto pairRes = orch::proposeOrchestration(*snap, pairReq);
    const std::string pairWhy = judgePairs(pairRes, [](const std::vector<Note>& p) { return oraclePair(p); });
    check(pairWhy.empty(), "voiced-pair request: " + pairWhy);
    check(std::any_of(pairRes.dropped.begin(), pairRes.dropped.end(),
                      [](const std::string& d) { return d.find("not a voiced pair (texture voiced_pair)") != std::string::npos; }),
          "a non-pair strategy is dropped with the named reason");
    for (const auto& c : pairRes.candidates) {
        check(c.rationale.find(", voiced pair") != std::string::npos, "rationale names the voiced pair");
        mgl::Project copy = snap->project;
        auto rec = mgl::applyTransaction(copy, c.transaction);
        check(rec.ok, "candidate applies");
        std::vector<std::pair<Tick, int>> got, want;
        for (const auto& t : copy.score.tracks)
            if (t.name == "STRINGS")
                for (const auto& n : t.notes)
                    if (n.start >= s0 && n.start < s1) got.push_back({n.start, n.pitch});
        for (const auto& n : c.notes) want.push_back({n.start, n.pitch});
        std::sort(got.begin(), got.end());
        std::sort(want.begin(), want.end());
        check(got == want, "applied notes equal the candidate's");
        bool engineSet = false;
        for (const auto& t : copy.plan.tracks)
            if (t.name == "STRINGS") engineSet = engineSet || (t.engine && *t.engine == c.strategy);
        for (const auto& t : copy.plan.tracks)
            if (t.name == "STRINGS")
                for (const auto& o : t.overrides)
                    if (o.section == "B" && o.engine && *o.engine == c.strategy) engineSet = true;
        check(engineSet, "the plan's engine for STRINGS is the candidate strategy " + c.strategy);
    }
    std::printf("voiced pair: %zu candidates, %zu dropped\n", pairRes.candidates.size(), pairRes.dropped.size());

    // US1-5, US1-6: refusals.
    {
        orch::OrcRequest bad = req;
        bad.texture = "chorale";
        check(orch::proposeOrchestration(*snap, bad).error.code == "orch.orc.bad_request", "unknown style refused");
        orch::OrcRequest lead = pairReq;
        lead.track = "LEAD";
        lead.section = "B";
        lead.instrument = "square_lead";
        const auto r = orch::proposeOrchestration(*snap, lead);
        check(r.error.code == "orch.orc.bad_request" && r.error.message.find("square_lead") != std::string::npos, "one-voice instrument refused");
    }

    // US2: the empty style is the old route (deterministic and with no voiced-pair filter).
    const auto oldRes = orch::proposeOrchestration(*snap, req);
    const auto oldAgain = orch::proposeOrchestration(*snap, req);
    check(oldRes.ok() && oldRes.candidates.size() == oldAgain.candidates.size(), "old route deterministic");
    for (std::size_t i = 0; i < std::min(oldRes.candidates.size(), oldAgain.candidates.size()); ++i)
        check(oldRes.candidates[i].id == oldAgain.candidates[i].id && oldRes.candidates[i].rationale == oldAgain.candidates[i].rationale &&
                  oldRes.candidates[i].rationale.find("voiced pair") == std::string::npos,
              "old route candidate " + std::to_string(i));
    check(std::none_of(oldRes.dropped.begin(), oldRes.dropped.end(), [](const std::string& d) { return d.find("voiced pair") != std::string::npos; }),
          "old route drops nothing for the style");

    // US3: ranking asserted on both proposals.
    const std::string rankOld = judgeRanking(song, "STRINGS", s0, s1, oldRes);
    const std::string rankPair = judgeRanking(song, "STRINGS", s0, s1, pairRes);
    check(rankOld.empty(), "ranking (old route): " + rankOld);
    check(rankPair.empty(), "ranking (voiced pair): " + rankPair);

    // US4: planted behaviours.
    int caught = 0;
    auto planted = [&](const char* name, const std::string& why) {
        check(!why.empty(), std::string("planted ") + name + " is rejected");
        if (!why.empty()) {
            ++caught;
            std::printf("caught planted: %s (%s)\n", name, why.c_str());
        }
    };
    planted("texture_ignored", judgePairs(oldRes, [](const std::vector<Note>& p) { return oraclePair(p); }));
    {
        // A pair rule that accepts three-note chords: its candidates, judged by the strict oracle.
        auto loose = oldRes;
        loose.candidates.erase(std::remove_if(loose.candidates.begin(), loose.candidates.end(),
                                              [](const orch::OrcCandidate& c) { return !oraclePair(c.notes, 3); }),
                               loose.candidates.end());
        if (loose.candidates.empty()) {
            orch::OrcCandidate chord = pairRes.candidates.empty() ? orch::OrcCandidate{} : pairRes.candidates.front();
            chord.notes.push_back(Note{999, chord.notes.empty() ? 0 : chord.notes.front().start, 96, chord.notes.empty() ? 60 : chord.notes.front().pitch + 4, 80});
            loose.candidates = {chord};
        }
        planted("three_note_pairs", judgePairs(loose, [](const std::vector<Note>& p) { return oraclePair(p); }));
    }
    {
        auto asc = oldRes;  // ranked ascending: the reverse of a descending list with distinct scores
        std::stable_sort(asc.candidates.begin(), asc.candidates.end(), [](const auto& x, const auto& y) { return x.score < y.score; });
        const std::string why = judgeRanking(song, "STRINGS", s0, s1, asc);
        planted("ranking_ascending", why);
    }
    {
        auto sepOnly = oldRes;
        for (auto& c : sepOnly.candidates) c.score = c.separation;
        planted("separation_only", judgeRanking(song, "STRINGS", s0, s1, sepOnly));
    }

    if (g_fail || caught != 4) return 1;
    std::printf("orchestrator_texture_check: OK\n");
    return 0;
}
