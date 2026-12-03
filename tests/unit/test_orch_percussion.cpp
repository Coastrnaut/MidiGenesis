// MG-209 percussion specialist: playability review (GM channel 10, keys 35..81, grid timing with tolerance,
// duplicates, limbs, hi-hat), hits per bar and fills, genre-sensitive candidates with density control and fills,
// locks, proposals through the MG-202 state and provider commentary. Fixtures are original inline MGL plans (PPQ 96,
// 4/4 = 384 ticks per bar). Oracles recount keys, channel, grid offsets, limbs and hits per bar from note lists.
#include "mg_test_main.h"
#include <QtTest>

#include <algorithm>
#include <cmath>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/ai/provider.h"
#include "midigenesis/generators/genre_profiles.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/orchestration/percussion_specialist.h"
#include "midigenesis/orchestration/role.h"
#include "midigenesis/orchestration/state.h"

using namespace mg;
namespace mgl = mg::mgl;
namespace orch = mg::orch;

namespace {
std::string describe(const std::vector<mgl::Diagnostic>& ds) {
    std::string s;
    for (const auto& d : ds) s += mgl::formatDiagnostic(d) + " [" + d.path + "]\n";
    return s;
}
mgl::Project projectFrom(const std::string& text) {
    auto r = mgl::parseText(text);
    if (!r.ok()) qFatal("parse: %s", describe(r.diagnostics).c_str());
    mgl::Project p;
    p.plan = *r.document;
    auto c = mgl::compile(p.plan);
    if (!c.ok()) qFatal("compile: %s", describe(c.diagnostics).c_str());
    p.score = *c.composition;
    return p;
}
const char* kFixture =
    "MGL 1\nCOMPOSITION \"Percussion fixture\"\nPPQ 96\nTEMPO 120\nKEY G_MAJOR\nMETER 4/4\nSECTION A 4 BARS\nSECTION B 4 BARS\n"
    "HARMONY { G | Em | C | D }\nTRACK DRUMS { ENGINE drums_rock; ROLE drums; CHANNEL 10 }\n"
    "TRACK BASS { ENGINE bass_root_fifth; ROLE bass }\nTRACK PADS { ENGINE pad_voice_led; ROLE pad }\n";
const char* kHand = "MGL 1\nPPQ 96\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS\nTRACK DRUMS { ROLE drums; CHANNEL 10 }\nTRACK PERC { ROLE percussion; CHANNEL 10 }\n";
std::unique_ptr<orch::CompositionState> makeState(mgl::Project p) {
    auto r = orch::CompositionState::create(std::move(p));
    if (!r.ok()) qFatal("create: %s", r.error.message.c_str());
    return std::move(r.state);
}
void approveLock(orch::CompositionState& st, const orch::LockEdit& e) {
    auto req = orch::requestOn(*st.current(), "user", orch::ChangeKind::LockUpdate);
    req.lockEdits = {e};
    auto s = st.stage(req);
    if (!s.ok()) qFatal("lock: %s", s.error.message.c_str());
    if (!st.approve({s.pending->id, s.pending->baseRevision, "user"}).ok()) qFatal("lock approve");
}
Track* trackOf(Composition& c, const std::string& name) {
    for (auto& t : c.tracks)
        if (t.name == name) return &t;
    return nullptr;
}
const Track* track(const Composition& c, const std::string& name) {
    for (const auto& t : c.tracks)
        if (t.name == name) return &t;
    return nullptr;
}
void put(mgl::Project& p, const std::string& name, Tick start, int key, Tick dur = 24) {
    Track* t = trackOf(p.score, name);
    if (!t) qFatal("no track %s", name.c_str());
    Note n;
    n.id = p.score.allocateId();
    n.start = start;
    n.duration = dur;
    n.pitch = key;
    t->notes.push_back(n);
    t->sortEvents();
}
orch::Snapshot snap(const mgl::Project& p) { return orch::buildSnapshot(p, {}, 1, 0); }
const orch::PercFinding* find(const orch::PercReview& r, const std::string& code, int bar = -1) {
    for (const auto& f : r.findings)
        if (f.code == code && (bar < 0 || f.bar == bar)) return &f;
    return nullptr;
}
std::vector<Note> sectionHits(const Composition& c, const std::string& name, Tick s0, Tick s1) {
    std::vector<Note> out;
    for (const auto& n : track(c, name)->notes)
        if (n.start >= s0 && n.start < s1) out.push_back(n);
    return out;
}
// Independent playability oracle (spec FR-001, Clarifications).
std::string oracleProblem(const std::vector<Note>& hits, int ppq) {
    std::map<Tick, std::vector<int>> at;
    for (const auto& n : hits) {
        if (n.pitch < 35 || n.pitch > 81) return "key " + std::to_string(n.pitch);
        const Tick s = ppq / 4, t3 = ppq / 6;
        const Tick off = std::min({n.start % s, s - n.start % s, n.start % t3, t3 - n.start % t3});
        if (off > ppq / 24) return "timing at " + std::to_string(n.start);
        at[n.start].push_back(n.pitch);
    }
    for (auto& [t, keys] : at) {
        std::set<int> u(keys.begin(), keys.end());
        if (u.size() != keys.size()) return "duplicate at " + std::to_string(t);
        int hands = 0, feet = 0;
        for (int k : u) (k == 35 || k == 36 || k == 44 ? feet : hands)++;
        if (hands > 2 || feet > 2) return "limbs at " + std::to_string(t);
        if ((u.count(42) || u.count(44)) && u.count(46)) return "hihat at " + std::to_string(t);
    }
    return {};
}
std::string genreDrumStrategy(const std::string& genre) {
    auto p = gen::findGenreProfile(genre);
    if (!p.ok()) return {};
    for (const auto& r : p.value().preset.roles)
        if (r.role == TrackRole::Drums) return r.strategy;
    return {};
}
ai::ProviderCapabilities mockCaps() {
    auto c = ai::claudeCapabilities();
    c.kind = ai::ProviderKind::Mock;
    c.remote = false;
    return c;
}
ai::StructuredResponse okText(std::string t) {
    ai::StructuredResponse r;
    r.ok = true;
    r.text = std::move(t);
    r.stopReason = ai::StopReason::EndTurn;
    return r;
}
}  // namespace

class TestOrchPercussion : public QObject {
    Q_OBJECT
private slots:
    void roleProfile();
    void gmKeyPredicate();
    void reviewFindsEachProblem();
    void cleanGroovePlayable();
    void gridToleranceAndTriplets();
    void barProfilesAndFill();
    void noDrums();
    void genreOrdersStrategies();
    void candidatesPlayable();
    void densityRange();
    void fillRequested();
    void channelFixed();
    void deterministicDistinct();
    void badRequests();
    void lockedHitsSurvive();
    void lockedRefused();
    void proposalThroughState();
    void providerCommentary();
};

void TestOrchPercussion::roleProfile() {
    const auto* p = orch::findRoleProfile("percussion_specialist");
    QVERIFY(p && p->proposesChanges);
}

void TestOrchPercussion::gmKeyPredicate() {
    QVERIFY(!orch::isGmPercussionKey(34));
    QVERIFY(orch::isGmPercussionKey(35));
    QVERIFY(orch::isGmPercussionKey(81));
    QVERIFY(!orch::isGmPercussionKey(82));
}

void TestOrchPercussion::reviewFindsEachProblem() {
    auto p = projectFrom(kHand);
    trackOf(p.score, "PERC")->channel = 0;  // channel 1
    put(p, "PERC", 0, 39);
    put(p, "DRUMS", 96, 30);               // bar 1: unmapped key
    put(p, "DRUMS", 384 + 96 + 7, 38);     // bar 2: 7 ticks off the grid
    put(p, "DRUMS", 768, 38);              // bar 3: double snare
    put(p, "DRUMS", 768, 38, 12);
    put(p, "DRUMS", 1152, 38);             // bar 4: three hands
    put(p, "DRUMS", 1152, 49);
    put(p, "DRUMS", 1152, 51);
    put(p, "DRUMS", 1152 + 96, 42);        // bar 4: closed and open hi-hat together
    put(p, "DRUMS", 1152 + 96, 46);
    const auto r = orch::analysePercussion(snap(p));
    QVERIFY(r.error.empty());
    QVERIFY(!r.playable);
    const auto* ch = find(r, "perc.channel", 1);
    QVERIFY(ch && ch->track == "PERC");
    const auto* key = find(r, "perc.unmapped_key", 1);
    QVERIFY(key && key->keys == std::vector<int>{30} && key->track == "DRUMS");
    const auto* tm = find(r, "perc.timing", 2);
    QVERIFY(tm && tm->tick == 384 + 96 + 7);
    QVERIFY(tm->explanation.find("7") != std::string::npos);
    QVERIFY(find(r, "perc.duplicate", 3));
    const auto* limbs = find(r, "perc.limbs", 4);
    QVERIFY(limbs && limbs->keys.size() == 3);
    QVERIFY(find(r, "perc.hihat", 4));
    for (const auto& f : r.findings) QVERIFY(f.explanation.find("Bar " + std::to_string(f.bar)) != std::string::npos);
}

void TestOrchPercussion::cleanGroovePlayable() {
    auto p = projectFrom(kHand);
    for (int b = 0; b < 4; ++b)
        for (int e = 0; e < 8; ++e) {
            const Tick t = b * 384 + e * 48;
            put(p, "DRUMS", t, 42);
            if (e == 0 || e == 4) put(p, "DRUMS", t, 36);
            if (e == 2 || e == 6) put(p, "DRUMS", t, 38);
        }
    const auto r = orch::analysePercussion(snap(p));
    QVERIFY2(r.playable, r.findings.empty() ? "" : r.findings.front().explanation.c_str());
    QVERIFY(r.findings.empty());
    QVERIFY(oracleProblem(track(p.score, "DRUMS")->notes, 96).empty());
}

void TestOrchPercussion::gridToleranceAndTriplets() {
    auto p = projectFrom(kHand);
    put(p, "DRUMS", 4, 36);    // 4 ticks late: within tolerance
    put(p, "DRUMS", 32, 42);   // eighth-triplet position (multiple of PPQ/6)
    put(p, "DRUMS", 64, 42);
    put(p, "DRUMS", 389, 38);  // 5 ticks late: off
    const auto r = orch::analysePercussion(snap(p));
    QVERIFY(!find(r, "perc.timing", 1));
    QVERIFY(find(r, "perc.timing", 2));
}

void TestOrchPercussion::barProfilesAndFill() {
    auto p = projectFrom(kHand);
    for (int b = 0; b < 3; ++b)
        for (int k = 0; k < 4; ++k) put(p, "DRUMS", b * 384 + k * 96, 36);
    for (int k = 0; k < 8; ++k) put(p, "DRUMS", 1152 + k * 48, 38);
    const auto r = orch::analysePercussion(snap(p));
    int seen = 0;
    for (const auto& b : r.bars)
        if (b.track == "DRUMS") {
            ++seen;
            QCOMPARE(b.hits, b.bar == 4 ? 8 : 4);
            QCOMPARE(b.sectionEnd, b.bar == 4);
            QCOMPARE(b.fill, b.bar == 4);
        }
    QCOMPARE(seen, 4);
    // a tom in the last bar is a fill at equal density
    auto q = projectFrom(kHand);
    for (int b = 0; b < 4; ++b)
        for (int k = 0; k < 4; ++k) put(q, "DRUMS", b * 384 + k * 96, b == 3 && k == 3 ? 45 : 36);
    const auto r2 = orch::analysePercussion(snap(q));
    for (const auto& b : r2.bars)
        if (b.track == "DRUMS" && b.bar == 4) QVERIFY(b.fill);
}

void TestOrchPercussion::noDrums() {
    const auto r = orch::analysePercussion(snap(projectFrom("MGL 1\nPPQ 96\nKEY C_MAJOR\nSECTION A 2 BARS\nTRACK PADS { ENGINE pad_voice_led; ROLE pad }\n")));
    QCOMPARE(r.error, std::string("orch.perc.no_drums"));
}

void TestOrchPercussion::genreOrdersStrategies() {
    auto st = makeState(projectFrom(kFixture));
    const std::string synth = genreDrumStrategy("synthwave"), dnb = genreDrumStrategy("drum_and_bass"), techno = genreDrumStrategy("techno");
    QVERIFY(!synth.empty() && !dnb.empty() && !techno.empty());
    QVERIFY(synth != dnb);
    orch::PercRequest req;
    req.section = "B";
    req.genre = "synthwave";
    const auto a = orch::proposeGrooves(*st->current(), req);
    QVERIFY2(a.ok() && !a.candidates.empty(), (a.error.message + (a.dropped.empty() ? "" : " | " + a.dropped.front())).c_str());
    QCOMPARE(a.genreStrategy, synth);
    QCOMPARE(a.candidates.front().strategy, synth);
    QVERIFY(a.candidates.front().genreMatch);
    req.genre = "drum_and_bass";
    const auto b = orch::proposeGrooves(*st->current(), req);
    QVERIFY2(b.ok() && !b.candidates.empty(), (b.error.message + (b.dropped.empty() ? "" : " | " + b.dropped.front())).c_str());
    QCOMPARE(b.genreStrategy, dnb);
    QCOMPARE(b.candidates.front().strategy, dnb);
    QVERIFY(a.candidates.front().strategy != b.candidates.front().strategy);
    // the techno profile's strategy is tried first; when its part is not playable it is dropped with the reason
    req.genre = "techno";
    const auto t = orch::proposeGrooves(*st->current(), req);
    QCOMPARE(t.genreStrategy, techno);
    const bool triedFirst = !t.dropped.empty() && t.dropped.front().rfind(techno, 0) == 0;
    const bool keptFirst = t.ok() && !t.candidates.empty() && t.candidates.front().strategy == techno;
    QVERIFY(triedFirst || keptFirst);
    for (const auto& cand : t.candidates)
        if (cand.strategy == techno) QVERIFY(cand.genreMatch);
    // a genre without drums falls back to the catalog and says so
    req.genre = "ambient";
    const auto c = orch::proposeGrooves(*st->current(), req);
    QVERIFY(c.ok() && !c.candidates.empty());
    QVERIFY(c.genreStrategy.empty());
    QVERIFY(c.candidates.front().rationale.find("no drum strategy") != std::string::npos);
}

void TestOrchPercussion::candidatesPlayable() {
    auto st = makeState(projectFrom(kFixture));
    const auto s = st->current();
    const auto& c = s->project.score;
    const Tick s0 = c.timeMap.barToTick(4), s1 = c.timeMap.barToTick(8);
    orch::PercRequest req;
    req.section = "B";
    req.candidates = 6;
    const auto res = orch::proposeGrooves(*s, req);
    QVERIFY2(res.ok() && !res.candidates.empty(), res.error.message.c_str());
    for (const auto& cand : res.candidates) {
        mgl::Project copy = s->project;
        auto rec = mgl::applyTransaction(copy, cand.transaction);
        QVERIFY2(rec.ok, describe(rec.diagnostics).c_str());
        const auto hits = sectionHits(copy.score, "DRUMS", s0, s1);
        QVERIFY(!hits.empty());
        QCOMPARE(hits.size(), cand.hits.size());
        const auto problem = oracleProblem(hits, 96);
        QVERIFY2(problem.empty(), (cand.strategy + ": " + problem).c_str());
        QCOMPARE(track(copy.score, "DRUMS")->channel, kPercussionChannel);
        QVERIFY(std::abs(cand.meanHitsPerBar - static_cast<double>(hits.size()) / 4.0) < 1e-4);
    }
}

void TestOrchPercussion::densityRange() {
    auto st = makeState(projectFrom(kFixture));
    orch::PercRequest req;
    req.section = "A";
    req.candidates = 4;
    req.minHitsPerBar = 4;
    req.maxHitsPerBar = 24;
    const auto res = orch::proposeGrooves(*st->current(), req);
    QVERIFY2(res.ok() && !res.candidates.empty(), res.error.message.c_str());
    for (const auto& cand : res.candidates) QVERIFY(cand.meanHitsPerBar >= 4 && cand.meanHitsPerBar <= 24);
    req.minHitsPerBar = 200;
    req.maxHitsPerBar = 300;
    const auto none = orch::proposeGrooves(*st->current(), req);
    QCOMPARE(none.error.code, std::string("orch.perc.infeasible"));
    QVERIFY(none.candidates.empty());
    QVERIFY(!none.dropped.empty());
}

void TestOrchPercussion::fillRequested() {
    auto st = makeState(projectFrom(kFixture));
    const auto s = st->current();
    orch::PercRequest req;
    req.section = "A";
    req.fill = true;
    const auto res = orch::proposeGrooves(*s, req);
    QVERIFY2(res.ok() && !res.candidates.empty(), res.error.message.c_str());
    for (const auto& cand : res.candidates) {
        QVERIFY(cand.fill);
        // oracle: last bar hits >= 1.5 x mean of the other bars, or a tom
        std::map<int, int> perBar;
        bool tom = false;
        for (const auto& n : cand.hits) {
            const int b = static_cast<int>(n.start / 384);
            ++perBar[b];
            if (b == 3 && (n.pitch == 41 || n.pitch == 43 || n.pitch == 45 || n.pitch == 47 || n.pitch == 48 || n.pitch == 50)) tom = true;
        }
        const double others = (perBar[0] + perBar[1] + perBar[2]) / 3.0;
        QVERIFY(tom || (perBar[3] > 0 && perBar[3] >= 1.5 * others));
    }
}

void TestOrchPercussion::channelFixed() {
    auto p = projectFrom(kFixture);
    for (auto& t : p.plan.tracks)
        if (t.name == "DRUMS") t.channel = 1;
    trackOf(p.score, "DRUMS")->channel = 0;
    auto st = makeState(p);
    const auto review = orch::analysePercussion(*st->current());
    QVERIFY(find(review, "perc.channel"));
    orch::PercRequest req;
    req.section = "A";
    const auto res = orch::proposeGrooves(*st->current(), req);
    QVERIFY2(res.ok() && !res.candidates.empty(), res.error.message.c_str());
    const auto& ops = res.candidates.front().transaction.ops;
    QVERIFY(std::any_of(ops.begin(), ops.end(), [](const mgl::TxOp& o) { return o.kind == mgl::TxOpKind::AdjustTrack && o.channel && *o.channel == 10; }));
}

void TestOrchPercussion::deterministicDistinct() {
    auto st = makeState(projectFrom(kFixture));
    orch::PercRequest req;
    req.section = "B";
    req.candidates = 4;
    const auto a = orch::proposeGrooves(*st->current(), req);
    const auto b = orch::proposeGrooves(*st->current(), req);
    QVERIFY(a.ok() && a.candidates.size() >= 2);
    QCOMPARE(a.candidates.size(), b.candidates.size());
    auto events = [](const std::vector<Note>& v) {
        std::set<std::pair<Tick, int>> s;
        for (const auto& n : v) s.insert({n.start, n.pitch});
        return s;
    };
    for (std::size_t i = 0; i < a.candidates.size(); ++i) {
        QCOMPARE(a.candidates[i].id, b.candidates[i].id);
        for (std::size_t j = 0; j < i; ++j) {
            const auto x = events(a.candidates[i].hits), y = events(a.candidates[j].hits);
            std::set<std::pair<Tick, int>> u = x;
            u.insert(y.begin(), y.end());
            std::size_t inter = 0;
            for (const auto& e : x) inter += y.count(e);
            QVERIFY(1.0 - static_cast<double>(inter) / u.size() >= orch::kMinPercDistance - 1e-9);
        }
    }
}

void TestOrchPercussion::badRequests() {
    auto st = makeState(projectFrom(kFixture));
    const auto s = st->current();
    auto code = [&](orch::PercRequest r) { return orch::proposeGrooves(*s, r).error.code; };
    orch::PercRequest ok;
    ok.section = "A";
    auto r = ok;
    r.track = "BASS";
    QCOMPARE(code(r), std::string("orch.perc.bad_request"));
    r = ok;
    r.section = "Z";
    QCOMPARE(code(r), std::string("orch.perc.bad_request"));
    r = ok;
    r.genre = "no_such_genre";
    QCOMPARE(code(r), std::string("orch.perc.bad_request"));
    r = ok;
    r.minHitsPerBar = 10;
    r.maxHitsPerBar = 5;
    QCOMPARE(code(r), std::string("orch.perc.bad_request"));
    r = ok;
    r.candidates = 0;
    QCOMPARE(code(r), std::string("orch.perc.bad_request"));
    r.candidates = 9;
    QCOMPARE(code(r), std::string("orch.perc.bad_request"));
    r = ok;
    r.strategies = {"bass_walking"};
    QCOMPARE(code(r), std::string("orch.perc.bad_request"));
}

void TestOrchPercussion::lockedHitsSurvive() {
    auto st = makeState(projectFrom(kFixture));
    const auto& c0 = st->current()->project.score;
    const Tick b5 = c0.timeMap.barToTick(4), b6 = c0.timeMap.barToTick(5);
    std::vector<StableId> ids;
    for (const auto& n : track(c0, "DRUMS")->notes)
        if (n.start >= b5 && n.start < b6 && (n.pitch == 35 || n.pitch == 36)) ids.push_back(n.id);
    QVERIFY(!ids.empty());
    for (auto id : ids) {
        orch::LockEdit e;
        e.target = orch::LockTarget::Note;
        e.noteId = id;
        approveLock(*st, e);
    }
    const auto s = st->current();
    std::vector<Note> locked;
    for (const auto& n : track(s->project.score, "DRUMS")->notes)
        if (n.locked) locked.push_back(n);
    orch::PercRequest req;
    req.section = "B";
    const auto res = orch::proposeGrooves(*s, req);
    std::string why = res.error.message;
    for (const auto& d : res.dropped) why += "\n" + d;
    QVERIFY2(res.ok() && !res.candidates.empty(), why.c_str());
    for (const auto& cand : res.candidates) {
        mgl::Project copy = s->project;
        QVERIFY(mgl::applyTransaction(copy, cand.transaction).ok);
        const auto& notes = track(copy.score, "DRUMS")->notes;
        for (const auto& n : locked) QVERIFY(std::find(notes.begin(), notes.end(), n) != notes.end());
        QVERIFY(orch::lockViolations(s->project.score, copy.score).empty());
    }
    auto staged = st->stage(orch::percussionProposal(*s, res.candidates.front()));
    QVERIFY(staged.ok());
    auto c = st->approve({staged.pending->id, staged.pending->baseRevision, "user"});
    QVERIFY(c.ok());
    const auto& after = track(c.snapshot->project.score, "DRUMS")->notes;
    for (const auto& n : locked) QVERIFY(std::find(after.begin(), after.end(), n) != after.end());
}

void TestOrchPercussion::lockedRefused() {
    for (const auto target : {orch::LockTarget::Track, orch::LockTarget::Section}) {
        auto st = makeState(projectFrom(kFixture));
        orch::LockEdit e;
        e.target = target;
        e.name = target == orch::LockTarget::Track ? "DRUMS" : "A";
        approveLock(*st, e);
        orch::PercRequest req;
        req.section = "A";
        const auto r = orch::proposeGrooves(*st->current(), req);
        QCOMPARE(r.error.code, std::string("orch.perc.locked"));
        QVERIFY(r.candidates.empty());
    }
}

void TestOrchPercussion::proposalThroughState() {
    auto st = makeState(projectFrom(kFixture));
    const auto before = st->current();
    orch::PercRequest req;
    req.section = "A";
    req.genre = "synthwave";
    const auto res = orch::proposeGrooves(*before, req);
    QVERIFY(res.ok() && !res.candidates.empty());
    const auto& cand = res.candidates.front();
    const auto prop = orch::percussionProposal(*before, cand);
    QCOMPARE(prop.author, std::string("percussion_specialist"));
    QVERIFY(!prop.rationale.empty());
    auto s = st->stage(prop);
    QVERIFY2(s.ok(), (s.error.code + " " + s.error.message).c_str());
    QCOMPARE(st->current().get(), before.get());
    auto c = st->approve({s.pending->id, s.pending->baseRevision, "user"});
    QVERIFY(c.ok());
    const auto& sc = c.snapshot->project.score;
    const auto after = sectionHits(sc, "DRUMS", 0, sc.timeMap.barToTick(4));
    QCOMPARE(after.size(), cand.hits.size());
    for (std::size_t i = 0; i < after.size(); ++i) {
        QCOMPARE(after[i].start, cand.hits[i].start);
        QCOMPARE(after[i].pitch, cand.hits[i].pitch);
    }
}

void TestOrchPercussion::providerCommentary() {
    auto st = makeState(projectFrom(kFixture));
    const auto offline = orch::analysePercussion(*st->current());
    {
        ai::ScriptedModelProvider mock("scripted-perc", mockCaps(), {okText(R"({"commentary":"Playable kit part with a fill at each section end."})")});
        orch::RoleContext ctx;
        ctx.provider = &mock;
        const auto r = orch::analysePercussion(*st->current(), {}, ctx);
        QCOMPARE(r.commentary, std::string("Playable kit part with a fill at each section end."));
        QCOMPARE(r.provenance.source, orch::ProvenanceSource::Mock);
        QVERIFY(r.provenance.label().find("not a real model") != std::string::npos);
        QVERIFY(!orch::promptMinimizationViolation(mock.lastRequest(), ctx.budget).has_value());
        QCOMPARE(r.findings.size(), offline.findings.size());
    }
    {
        ai::ScriptedModelProvider mock("scripted-perc", mockCaps(), {okText("not json")});
        orch::RoleContext ctx;
        ctx.provider = &mock;
        const auto r = orch::analysePercussion(*st->current(), {}, ctx);
        QVERIFY(r.commentary.empty());
        QCOMPARE(r.provenance.source, orch::ProvenanceSource::Offline);
    }
    QCOMPARE(orch::percussionReviewToJson(offline).dump(), orch::percussionReviewToJson(orch::analysePercussion(*st->current())).dump());
}

MG_QTEST_GUILESS_MAIN(test_orch_percussion, TestOrchPercussion)
#include "test_orch_percussion.moc"
