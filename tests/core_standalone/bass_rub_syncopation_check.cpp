// Qt-free MG-2372 check (specs/2372-mg-2372-extends-mg-208-bass-specialist): deliberate timing rubs and syncopated kicks
// in the MG-208 bass specialist. Fixtures are original inline MGL plans (PPQ 96, 4/4 = 384 ticks per bar); oracles
// recount flams, rubs and syncopated kicks directly from note lists.
// Modes:
//   rub                  AC-1: a locked bass note 10 ticks after a kick, named as a rub, is a bass.deliberate_rub (no flam),
//                        every proposal keeps and lists it, the staged preview does not touch it, the approved song holds
//                        it; unknown, unlocked and on-kick notes are refused (orch.bass.rub); options off add no JSON key.
//   rub-planted          the same oracle against MG-208 behaviour (the rub request dropped) must fail.
//   syncopation          AC-2: 3 off-beat kicks, 1 met: measures, 2 missed findings; every candidate score is
//                        0.8 x the MG-208 score + 0.2 x its recounted share, and the order follows it.
//   syncopation-planted  the same oracle with the switch ignored (MG-208 behaviour) must fail.
#include "mg_test_main.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <exception>
#include <functional>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/mgl/transaction.h"
#include "midigenesis/orchestration/bass_specialist.h"
#include "midigenesis/orchestration/state.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
namespace orch = mg::orch;

const char* kFixture =
    "MGL 1\nCOMPOSITION \"Bass fixture\"\nPPQ 96\nTEMPO 100\nKEY G_MAJOR\nMETER 4/4\nSECTION A 4 BARS\nSECTION B 4 BARS\n"
    "HARMONY { G | Em | C | D }\nTRACK BASS { ENGINE bass_root_fifth; ROLE bass; REGISTER E1..G2 }\n"
    "TRACK DRUMS { ENGINE drums_rock; ROLE drums; CHANNEL 10 }\nTRACK PADS { ENGINE pad_voice_led; ROLE pad }\n";
const char* kHand =
    "MGL 1\nPPQ 96\nKEY G_MAJOR\nMETER 4/4\nSECTION A 4 BARS\nHARMONY { G | C | D | G }\n"
    "TRACK BASS { ROLE bass; REGISTER E1..G2 }\nTRACK DRUMS { ROLE drums; CHANNEL 10 }\n";
constexpr Tick kWindow = 12;  // MG-208 flam window: ppq / 8

bool projectFrom(const std::string& text, mgl::Project& p) {
    auto r = mgl::parseText(text);
    if (!r.ok()) return false;
    p.plan = *r.document;
    auto c = mgl::compile(p.plan);
    if (!c.ok()) return false;
    p.score = *c.composition;
    return true;
}
Track* track(Composition& c, const std::string& name) {
    for (auto& t : c.tracks)
        if (t.name == name) return &t;
    return nullptr;
}
const Track* track(const Composition& c, const std::string& name) {
    for (const auto& t : c.tracks)
        if (t.name == name) return &t;
    return nullptr;
}
StableId put(mgl::Project& p, const std::string& name, Tick start, int pitch, bool locked = false) {
    Note n;
    n.id = p.score.allocateId();
    n.start = start;
    n.duration = 48;
    n.pitch = pitch;
    n.locked = locked;
    Track* t = track(p.score, name);
    t->notes.push_back(n);
    t->sortEvents();
    return n.id;
}
std::set<Tick> kicks(const Composition& c) {
    std::set<Tick> out;
    for (const auto& n : track(c, "DRUMS")->notes)
        if (n.pitch == 35 || n.pitch == 36) out.insert(n.start);
    return out;
}
double round4(double x) { return std::round(x * 10000.0) / 10000.0; }
// Independent recount of flams among bass onsets in [s0, s1), rub onsets excluded.
int flamsOf(const Composition& c, const std::set<StableId>& rubs, Tick s0, Tick s1) {
    const auto ks = kicks(c);
    std::set<Tick> onsets, rubOnsets;
    for (const auto& n : track(c, "BASS")->notes)
        if (n.start >= s0 && n.start < s1) {
            onsets.insert(n.start);
            if (rubs.count(n.id)) rubOnsets.insert(n.start);
        }
    int f = 0;
    for (Tick t : onsets) {
        if (ks.count(t) || rubOnsets.count(t)) continue;
        for (Tick k : ks)
            if (k + kWindow >= t && k <= t + kWindow) {
                ++f;
                break;
            }
    }
    return f;
}
// Independent recount of syncopated kicks (off a quarter-note beat in 4/4) in [s0, s1) and those a bass start meets.
std::pair<int, int> syncopatedOf(const Composition& c, Tick s0, Tick s1) {
    std::set<Tick> onsets;
    for (const auto& n : track(c, "BASS")->notes) onsets.insert(n.start);
    int all = 0, met = 0;
    for (Tick k : kicks(c))
        if (k >= s0 && k < s1 && k % 96 != 0) {
            ++all;
            met += onsets.count(k) ? 1 : 0;
        }
    return {all, met};
}
int countCode(const orch::BassReview& r, const std::string& code) {
    return static_cast<int>(std::count_if(r.findings.begin(), r.findings.end(), [&](const orch::BassFinding& f) { return f.code == code; }));
}

using ReviewFn = std::function<orch::BassReview(const orch::Snapshot&, const orch::BassOptions&)>;
using ProposeFn = std::function<orch::BassResult(const orch::Snapshot&, const orch::BassRequest&)>;
orch::BassReview review(const orch::Snapshot& s, const orch::BassOptions& o) { return orch::analyseBass(s, o); }
orch::BassResult propose(const orch::Snapshot& s, const orch::BassRequest& r) { return orch::proposeBassLines(s, r); }
// Planted fault: MG-208 behaviour - the MG-2372 options are not honoured.
orch::BassReview review208(const orch::Snapshot& s, orch::BassOptions o) {
    o.deliberateRubs.clear();
    o.syncopatedKicks = false;
    return orch::analyseBass(s, o);
}
orch::BassResult propose208(const orch::Snapshot& s, orch::BassRequest r) {
    r.deliberateRubs.clear();
    r.syncopatedKicks = false;
    return orch::proposeBassLines(s, r);
}

int checkRub(const ReviewFn& rev, const ProposeFn& prop) {
    mgl::Project p;
    CHECK(projectFrom(kFixture, p));
    const Tick b0 = p.score.timeMap.barToTick(4), b1 = p.score.timeMap.barToTick(8);
    // A section-B kick with no bass start within the window: the rub goes 10 ticks after it.
    Tick kick = -1;
    for (Tick k : kicks(p.score)) {
        if (k < b0 || k >= b1 || kick >= 0) continue;
        bool free = true;
        for (const auto& n : track(p.score, "BASS")->notes) free = free && (n.start < k - 2 * kWindow || n.start > k + 2 * kWindow);
        if (free) kick = k;
    }
    if (kick < 0) kick = *kicks(p.score).lower_bound(b0);
    const StableId rubId = put(p, "BASS", kick + 10, 43, true);
    const StableId onKick = put(p, "BASS", *kicks(p.score).begin(), 31, true);
    auto st = orch::CompositionState::create(p);
    CHECK(st.ok());
    auto s = st.state->current();
    const Composition& c = s->project.score;
    // options off: no MG-2372 JSON key
    const std::string offJson = orch::bassReviewToJson(orch::analyseBass(*s)).dump();
    CHECK(offJson.find("deliberate_rubs") == std::string::npos && offJson.find("syncopated") == std::string::npos);
    // review
    orch::BassOptions o;
    o.deliberateRubs = {rubId, rubId};
    const auto r = rev(*s, o);
    CHECK(r.error.empty());
    CHECK(countCode(r, "bass.deliberate_rub") == 1 && r.measures.deliberateRubs == 1);
    CHECK(r.measures.flams == flamsOf(c, {rubId}, 0, c.endTick() + 1));
    CHECK(orch::bassReviewToJson(r).dump().find("\"deliberate_rubs\":1") != std::string::npos);
    // proposals for section B
    orch::BassRequest req;
    req.section = "B";
    req.deliberateRubs = {rubId};
    const auto res = prop(*s, req);
    CHECK(res.ok() && !res.candidates.empty());
    Note rubNote;
    for (const auto& n : track(c, "BASS")->notes)
        if (n.id == rubId) rubNote = n;
    for (const auto& cand : res.candidates) {
        CHECK((cand.keptRubs == std::vector<StableId>{rubId}));
        CHECK(cand.rationale.find("Deliberate rubs kept: 1") != std::string::npos);
        mgl::Project copy = s->project;
        CHECK(mgl::applyTransaction(copy, cand.transaction).ok);
        const auto& after = track(copy.score, "BASS")->notes;
        CHECK(std::find(after.begin(), after.end(), rubNote) != after.end());
        CHECK(cand.measures.flams == flamsOf(copy.score, {rubId}, b0, b1));
    }
    // staged preview and the person's approval
    auto staged = st.state->stage(orch::bassProposal(*s, res.candidates.front()));
    CHECK(staged.ok());
    const auto& d = staged.pending->preview.diff;
    for (const auto* v : {&d.notesAdded, &d.notesRemoved, &d.notesModified}) CHECK(std::find(v->begin(), v->end(), rubId) == v->end());
    CHECK(st.state->current().get() == s.get());  // nothing changes before approval
    auto done = st.state->approve({staged.pending->id, staged.pending->baseRevision, "user"});
    CHECK(done.ok());
    const auto& song = track(done.snapshot->project.score, "BASS")->notes;
    CHECK(std::find(song.begin(), song.end(), rubNote) != song.end());
    // refusals: unknown, on a kick, not locked (an unlocked helper note added to a copy of the song)
    const StableId unlocked = put(p, "BASS", kick + 9, 38, false);
    const auto rs = orch::buildSnapshot(p, {}, 1, 0);
    for (StableId bad : {StableId(999999), onKick, unlocked}) {
        orch::BassOptions bo;
        bo.deliberateRubs = {bad};
        CHECK(rev(rs, bo).error == "orch.bass.rub");
        orch::BassRequest br;
        br.section = "B";
        br.deliberateRubs = {bad};
        CHECK(prop(rs, br).error.code == "orch.bass.rub");
    }
    // no kick to rub against: a song without drums refuses the rub
    {
        mgl::Project nk;
        CHECK(projectFrom("MGL 1\nPPQ 96\nKEY G_MAJOR\nMETER 4/4\nSECTION A 2 BARS\nHARMONY { G | C }\nTRACK BASS { ROLE bass; REGISTER E1..G2 }\n", nk));
        orch::BassOptions no;
        no.deliberateRubs = {put(nk, "BASS", 10, 31, true)};
        CHECK(rev(orch::buildSnapshot(nk, {}, 1, 0), no).error == "orch.bass.rub");
    }
    return 0;
}

int checkSyncopation(const ReviewFn& rev, const ProposeFn& prop) {
    // Review on a hand-placed bar set: kicks on every downbeat plus 3 off-beat kicks; the bass meets 1 of them.
    mgl::Project h;
    CHECK(projectFrom(kHand, h));
    for (Tick t : {Tick(0), Tick(384), Tick(768), Tick(1152)}) {
        put(h, "DRUMS", t, 36);
        put(h, "BASS", t, 31);
    }
    for (Tick t : {Tick(144), Tick(528), Tick(1008)}) put(h, "DRUMS", t, 36);
    put(h, "BASS", 528, 38);
    const auto hs = orch::buildSnapshot(h, {}, 1, 0);
    orch::BassOptions o;
    o.syncopatedKicks = true;
    const auto r = rev(hs, o);
    CHECK(r.error.empty());
    const auto [all, met] = syncopatedOf(h.score, 0, h.score.endTick() + 1);
    CHECK(all == 3 && met == 1);
    CHECK(r.measures.syncopatedKicks == all && r.measures.syncopatedMet == met && r.measures.syncopatedAlignment == 0.3333);
    CHECK(countCode(r, "bass.syncopated_kick_missed") == 2);
    std::set<int> bars;
    for (const auto& f : r.findings)
        if (f.code == "bass.syncopated_kick_missed") bars.insert(f.bar);
    CHECK((bars == std::set<int>{1, 3}));
    CHECK(orch::bassReviewToJson(r).dump().find("\"syncopated_met\":1") != std::string::npos);
    // per-bar beat: in 6/8 the beat is an eighth (48 ticks), so a kick at 48 is on the beat and one at 72 is not
    {
        mgl::Project six;
        CHECK(projectFrom("MGL 1\nPPQ 96\nKEY G_MAJOR\nMETER 6/8\nSECTION A 2 BARS\nHARMONY { G | C }\nTRACK BASS { ROLE bass; REGISTER E1..G2 }\nTRACK DRUMS { ROLE drums; CHANNEL 10 }\n", six));
        for (Tick t : {Tick(0), Tick(48), Tick(72)}) put(six, "DRUMS", t, 36);
        put(six, "BASS", 0, 31);
        const auto r6 = rev(orch::buildSnapshot(six, {}, 1, 0), o);
        CHECK(r6.error.empty() && r6.measures.syncopatedKicks == 1 && r6.measures.syncopatedMet == 0);
    }
    // Proposals: the generated song plus one off-beat kick in section A.
    mgl::Project p;
    CHECK(projectFrom(kFixture, p));
    put(p, "DRUMS", 144, 36);
    const auto s = orch::buildSnapshot(p, {}, 1, 0);
    orch::BassRequest req;
    req.section = "A";
    req.syncopatedKicks = true;
    const auto res = prop(s, req);
    CHECK(res.ok() && !res.candidates.empty());
    const Tick s0 = 0, s1 = p.score.timeMap.barToTick(4);
    double last = 2;
    for (const auto& cand : res.candidates) {
        mgl::Project copy = s.project;
        CHECK(mgl::applyTransaction(copy, cand.transaction).ok);
        const auto [a, m] = syncopatedOf(copy.score, s0, s1);
        CHECK(a >= 1 && cand.measures.syncopatedKicks == a && cand.measures.syncopatedMet == m);
        const double share = round4(static_cast<double>(m) / a);
        const auto& x = cand.measures;
        const double base = round4(0.35 * x.chordToneShare + 0.15 * x.rootShare + 0.3 * (x.kickAlignment < 0 ? 0.5 : x.kickAlignment) + 0.2 / (1.0 + x.flams));
        CHECK(cand.score == round4(0.8 * base + 0.2 * share));
        CHECK(cand.rationale.find("Syncopated kicks met") != std::string::npos);
        CHECK(cand.score <= last);
        last = cand.score;
    }
    return 0;
}
}  // namespace

MG_TEST_MAIN_ARGS(bass_rub_syncopation_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    try {
        if (mode == "rub") {
            if (checkRub(ReviewFn(&review), ProposeFn(&propose)) != 0) return 1;
            std::printf("bass_rub_syncopation_check: OK rub (reported as deliberate, kept by every proposal and after approval, 3 refusals)\n");
            return 0;
        }
        if (mode == "syncopation") {
            if (checkSyncopation(ReviewFn(&review), ProposeFn(&propose)) != 0) return 1;
            std::printf("bass_rub_syncopation_check: OK syncopation (3 off-beat kicks, 1 met, every score recomputed)\n");
            return 0;
        }
        if (mode == "rub-planted" || mode == "syncopation-planted") {
            std::fprintf(stderr, "planted run: the CHECK failure below is expected\n");
            const int rc = mode == "rub-planted" ? checkRub(ReviewFn(&review208), ProposeFn(&propose208))
                                                 : checkSyncopation(ReviewFn(&review208), ProposeFn(&propose208));
            CHECK(rc != 0);
            std::printf("bass_rub_syncopation_check: OK planted (%s caught)\n", mode.c_str());
            return 0;
        }
    } catch (const std::exception& e) {
        std::fprintf(stderr, "exception: %s\n", e.what());
        return 1;
    }
    std::fprintf(stderr, "usage: bass_rub_syncopation_check rub|rub-planted|syncopation|syncopation-planted\n");
    return 2;
}
