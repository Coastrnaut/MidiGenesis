// MG-210 counterpoint specialist: voice-pair review (crossings, parallel perfects, dissonance treatment and share,
// spacing, similar motion), configurable styles, continuity voice split, style-constrained candidates from the
// catalog counterpoint and canon strategies, locks, proposals through the MG-202 state and provider commentary.
// Fixtures are original inline MGL plans and hand-built notes (PPQ 96, 4/4 = 384 ticks per bar). The oracle in this
// file re-splits voices and recounts crossings, parallel perfects and dissonance share from note lists.
#include "mg_test_main.h"
#include <QtTest>

#include <algorithm>
#include <cmath>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/ai/provider.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/orchestration/counterpoint_specialist.h"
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
    "MGL 1\nCOMPOSITION \"Counterpoint fixture\"\nPPQ 96\nTEMPO 90\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS\nSECTION B 4 BARS\n"
    "HARMONY { C | Am | F | G }\nTRACK STRINGS { ENGINE cpx_second_species; ROLE strings; REGISTER C3..C6 }\n"
    "TRACK DRUMS { ENGINE drums_rock; ROLE drums; CHANNEL 10 }\n";
const char* kHand = "MGL 1\nPPQ 96\nKEY C_MAJOR\nMETER 4/4\nSECTION A 8 BARS\nTRACK UP { ROLE lead }\nTRACK LO { ROLE bass }\n";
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
void put(mgl::Project& p, const std::string& name, Tick start, int pitch, Tick dur = 384) {
    Track* t = trackOf(p.score, name);
    if (!t) qFatal("no track %s", name.c_str());
    Note n;
    n.id = p.score.allocateId();
    n.start = start;
    n.duration = dur;
    n.pitch = pitch;
    t->notes.push_back(n);
    t->sortEvents();
}
// Whole notes, one per bar from bar 1.
void line(mgl::Project& p, const std::string& name, const std::vector<int>& pitches) {
    for (std::size_t i = 0; i < pitches.size(); ++i) put(p, name, static_cast<Tick>(i) * 384, pitches[i]);
}
orch::Snapshot snap(const mgl::Project& p) { return orch::buildSnapshot(p, {}, 1, 0); }
const orch::CpFinding* find(const orch::CpReview& r, const std::string& code, int bar = -1) {
    for (const auto& f : r.findings)
        if (f.code == code && (bar < 0 || f.bar == bar)) return &f;
    return nullptr;
}
int warnings(const orch::CpReview& r) {
    return static_cast<int>(std::count_if(r.findings.begin(), r.findings.end(), [](const orch::CpFinding& f) { return f.severity != orch::FindingSeverity::Info; }));
}
orch::CpStyle species() { return *orch::counterpointStyle("species"); }

// ---------- independent oracle (spec Clarifications) ----------
struct OVoice { std::vector<Note> notes; };
// Continuity split; false when three notes sound at once.
bool oracleSplit(std::vector<Note> notes, std::vector<Note>& up, std::vector<Note>& lo) {
    std::sort(notes.begin(), notes.end(), [](const Note& a, const Note& b) { return a.start != b.start ? a.start < b.start : a.pitch < b.pitch; });
    OVoice v[2];
    auto freeAt = [&](int i, Tick t) { return v[i].notes.empty() || v[i].notes.back().end() <= t; };
    auto last = [&](int i) { return v[i].notes.back().pitch; };
    std::size_t k = 0;
    while (k < notes.size()) {
        std::size_t j = k;
        while (j < notes.size() && notes[j].start == notes[k].start) ++j;
        const Tick t = notes[k].start;
        if (j - k > 2) return false;
        if (j - k == 2) {
            if (!freeAt(0, t) || !freeAt(1, t)) return false;
            const Note& a = notes[k + 1];  // higher
            const Note& b = notes[k];
            auto cost = [&](int i, int p) { return v[i].notes.empty() ? 0 : std::abs(last(i) - p); };
            const int straight = cost(0, a.pitch) + cost(1, b.pitch), swapped = cost(1, a.pitch) + cost(0, b.pitch);
            bool aTo0 = straight < swapped;
            if (straight == swapped) {
                const int l0 = v[0].notes.empty() ? -1 : last(0), l1 = v[1].notes.empty() ? -1 : last(1);
                aTo0 = l0 >= l1;
            }
            v[aTo0 ? 0 : 1].notes.push_back(a);
            v[aTo0 ? 1 : 0].notes.push_back(b);
        } else {
            const Note& n = notes[k];
            const bool f0 = freeAt(0, t), f1 = freeAt(1, t);
            int to = -1;
            if (f0 && !f1) to = 0;
            else if (f1 && !f0) to = 1;
            else if (!f0 && !f1) return false;
            else if (v[0].notes.empty() && v[1].notes.empty()) to = 0;
            else if (v[0].notes.empty() || v[1].notes.empty()) {
                const int full = v[0].notes.empty() ? 1 : 0;
                to = std::abs(last(full) - n.pitch) > 7 ? 1 - full : full;
            } else {
                const int d0 = std::abs(last(0) - n.pitch), d1 = std::abs(last(1) - n.pitch);
                to = d0 <= d1 ? 0 : 1;
            }
            v[to].notes.push_back(n);
        }
        k = j;
    }
    auto mean = [](const std::vector<Note>& ns) {
        double s = 0;
        for (const auto& n : ns) s += n.pitch;
        return ns.empty() ? 0.0 : s / static_cast<double>(ns.size());
    };
    const bool zeroUp = mean(v[0].notes) >= mean(v[1].notes);
    up = v[zeroUp ? 0 : 1].notes;
    lo = v[zeroUp ? 1 : 0].notes;
    return true;
}
struct OCount { int sims = 0, crossings = 0, parallels = 0, dissonances = 0; };
OCount oracleCount(const std::vector<Note>& up, const std::vector<Note>& lo) {
    std::set<Tick> onsets;
    for (const auto& n : up) onsets.insert(n.start);
    for (const auto& n : lo) onsets.insert(n.start);
    auto at = [](const std::vector<Note>& v, Tick t) -> const Note* {
        for (const auto& n : v)
            if (n.start <= t && n.end() > t) return &n;
        return nullptr;
    };
    OCount c;
    const Note *pu = nullptr, *pl = nullptr;
    for (Tick t : onsets) {
        const Note* u = at(up, t);
        const Note* l = at(lo, t);
        if (!u || !l) continue;
        ++c.sims;
        const int iv = u->pitch - l->pitch;
        if (iv < 0) ++c.crossings;
        const int ic = std::abs(iv) % 12;
        if (ic == 1 || ic == 2 || ic == 5 || ic == 6 || ic == 10 || ic == 11) ++c.dissonances;
        if (pu && pl) {
            const int du = u->pitch - pu->pitch, dl = l->pitch - pl->pitch;
            const int pic = std::abs(pu->pitch - pl->pitch) % 12;
            if (du != 0 && dl != 0 && (du > 0) == (dl > 0) && pic == ic && (ic == 0 || ic == 7)) ++c.parallels;
        }
        pu = u;
        pl = l;
    }
    return c;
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
std::string why(const orch::CpResult& r) {
    std::string s = r.error.code + " " + r.error.message;
    for (const auto& d : r.dropped) s += "\n  " + d;
    return s;
}
}  // namespace

class TestOrchCounterpoint : public QObject {
    Q_OBJECT
private slots:
    void roleProfile();
    void stylePresets();
    void reviewFindsEachProblem();
    void cleanPassage();
    void allowedCrossing();
    void preparedSuspension();
    void twoVoiceSplit();
    void noVoices();
    void candidatesSatisfyStyle();
    void ceilingControlsDissonance();
    void overrideChangesSurvivors();
    void metricsReported();
    void deterministicDistinct();
    void badRequests();
    void lockedNotesSurvive();
    void lockedRefused();
    void proposalThroughState();
    void providerCommentary();
};

void TestOrchCounterpoint::roleProfile() {
    const auto* p = orch::findRoleProfile("counterpoint_specialist");
    QVERIFY(p && p->proposesChanges);
}

void TestOrchCounterpoint::stylePresets() {
    const auto s = orch::counterpointStyle("species");
    QVERIFY(s.has_value());
    QVERIFY(!s->allowCrossings && s->forbidParallelPerfects && s->weakStepwise);
    QCOMPARE(s->strongDissonance, orch::StrongDissonance::Prepared);
    QCOMPARE(s->maxDissonance, 0.35);
    QCOMPARE(s->maxSpacing, 19);
    QCOMPARE(s->maxSimilarRun, 3);
    const auto f = orch::counterpointStyle("free");
    QVERIFY(f.has_value());
    QCOMPARE(f->strongDissonance, orch::StrongDissonance::Free);
    QVERIFY(!f->weakStepwise && !f->allowCrossings && f->forbidParallelPerfects);
    QCOMPARE(f->maxDissonance, 0.5);
    QCOMPARE(f->maxSpacing, 24);
    QCOMPARE(f->maxSimilarRun, 5);
    QVERIFY(!orch::counterpointStyle("baroque").has_value());
    QVERIFY(orch::validateStyle(*s).empty());
    auto bad = *s;
    bad.maxDissonance = 1.5;
    QVERIFY(!orch::validateStyle(bad).empty());
    bad = *s;
    bad.maxSpacing = 0;
    QVERIFY(!orch::validateStyle(bad).empty());
    bad = *s;
    bad.maxSimilarRun = 65;
    QVERIFY(!orch::validateStyle(bad).empty());
    QVERIFY(orch::isCpDissonant(5) && orch::isCpDissonant(14) && !orch::isCpDissonant(7) && !orch::isCpDissonant(-9) && !orch::isCpDissonant(12));
}

void TestOrchCounterpoint::reviewFindsEachProblem() {
    struct Case { const char* code; std::vector<int> up, lo; int bar; };
    const std::vector<Case> cases = {
        {"cp.crossing", {67, 64, 72}, {60, 67, 60}, 2},
        {"cp.parallel_perfect", {67, 69}, {60, 62}, 2},   // fifths
        {"cp.parallel_perfect", {72, 74}, {60, 62}, 2},   // octaves
        {"cp.strong_dissonance", {64, 65}, {60, 60}, 2},  // fourth struck on the downbeat
        {"cp.spacing", {64, 84}, {60, 60}, 2},
        {"cp.similar_run", {64, 65, 67, 69, 71}, {60, 62, 64, 65, 67}, 5},
    };
    for (const auto& k : cases) {
        auto p = projectFrom(kHand);
        line(p, "UP", k.up);
        line(p, "LO", k.lo);
        const auto r = orch::analyseCounterpoint(snap(p));
        QVERIFY2(r.error.empty(), r.error.c_str());
        QCOMPARE(r.pairs.size(), std::size_t(1));
        QCOMPARE(r.pairs.front().upper, std::string("UP"));
        QCOMPARE(r.pairs.front().lower, std::string("LO"));
        const auto* f = find(r, k.code, k.bar);
        QVERIFY2(f, (std::string(k.code) + " not found in its bar; " + r.summary).c_str());
        QCOMPARE(f->upper, std::string("UP"));
        QCOMPARE(f->lower, std::string("LO"));
        QVERIFY(f->explanation.find("Bar " + std::to_string(f->bar)) != std::string::npos);
        QCOMPARE(f->severity, orch::FindingSeverity::Warning);
    }
    // weak-beat dissonance entered by leap (bar 1, beat 2: D6 against C4)
    {
        auto p = projectFrom(kHand);
        put(p, "LO", 0, 60);
        put(p, "UP", 0, 64, 96);
        put(p, "UP", 96, 74, 96);
        put(p, "UP", 192, 72, 96);
        put(p, "UP", 288, 67, 96);
        const auto r = orch::analyseCounterpoint(snap(p));
        const auto* f = find(r, "cp.weak_dissonance", 1);
        QVERIFY(f && f->tick == 96);
    }
    // dissonance share over the ceiling (free style, ceiling 0.3; 2 of 4 simultaneities dissonant)
    {
        auto p = projectFrom(kHand);
        line(p, "UP", {64, 65, 67, 69});
        line(p, "LO", {62, 60, 60, 62});
        orch::CpOptions o;
        o.style = *orch::counterpointStyle("free");
        o.style.maxDissonance = 0.3;
        const auto r = orch::analyseCounterpoint(snap(p), o);
        QVERIFY(find(r, "cp.dissonance_share"));
        QCOMPARE(r.pairs.front().measures.dissonances, 2);
        QCOMPARE(r.pairs.front().measures.dissonanceShare, 0.5);
        o.style.maxDissonance = 0.5;
        QVERIFY(!find(orch::analyseCounterpoint(snap(p), o), "cp.dissonance_share"));
    }
}

void TestOrchCounterpoint::cleanPassage() {
    auto p = projectFrom(kHand);
    line(p, "UP", {64, 65, 67, 72});
    line(p, "LO", {60, 62, 59, 60});
    const auto r = orch::analyseCounterpoint(snap(p));
    QVERIFY2(r.findings.empty(), r.findings.empty() ? "" : r.findings.front().explanation.c_str());
    const auto& m = r.pairs.front().measures;
    QCOMPARE(m.simultaneities, 4);
    QCOMPARE(m.violations, 0);
    QCOMPARE(m.crossings, 0);
    QVERIFY(m.contraryShare > 0.3 && m.contraryShare < 0.34);  // 1 of 3 moving transitions
}

void TestOrchCounterpoint::allowedCrossing() {
    auto p = projectFrom(kHand);
    line(p, "UP", {67, 64, 72});
    line(p, "LO", {60, 67, 60});
    orch::CpOptions o;
    o.style = species();
    o.style.allowCrossings = true;
    const auto r = orch::analyseCounterpoint(snap(p), o);
    const auto* f = find(r, "cp.crossing", 2);
    QVERIFY(f);
    QVERIFY(f->allowed);
    QCOMPARE(f->severity, orch::FindingSeverity::Info);
    QCOMPARE(warnings(r), 0);
    QCOMPARE(r.pairs.front().measures.violations, 0);
    QCOMPARE(r.pairs.front().measures.crossings, 1);
}

void TestOrchCounterpoint::preparedSuspension() {
    auto p = projectFrom(kHand);
    line(p, "LO", {57, 60});
    put(p, "UP", 0, 64, 192);
    put(p, "UP", 192, 65, 384);  // held across the bar line: prepared fourth
    put(p, "UP", 576, 64, 192);  // resolves down by step
    const auto r = orch::analyseCounterpoint(snap(p));
    QVERIFY2(!find(r, "cp.strong_dissonance"), r.summary.c_str());
    QCOMPARE(r.pairs.front().measures.dissonances, 1);
    // the same fourth re-struck on the downbeat is unprepared
    auto q = projectFrom(kHand);
    line(q, "LO", {57, 60});
    put(q, "UP", 0, 64, 192);
    put(q, "UP", 192, 65, 192);
    put(q, "UP", 384, 65, 192);
    put(q, "UP", 576, 64, 192);
    QVERIFY(find(orch::analyseCounterpoint(snap(q)), "cp.strong_dissonance", 2));
    // and with strong-beat dissonance "none" even the suspension is reported
    orch::CpOptions o;
    o.style = species();
    o.style.strongDissonance = orch::StrongDissonance::None;
    QVERIFY(find(orch::analyseCounterpoint(snap(p), o), "cp.strong_dissonance", 2));
}

void TestOrchCounterpoint::twoVoiceSplit() {
    auto p = projectFrom("MGL 1\nPPQ 96\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS\nTRACK PNO { ROLE piano }\nTRACK CH { ROLE pad }\n");
    line(p, "PNO", {60, 62, 64, 65});
    put(p, "PNO", 576, 69, 192);  // late entry while the lower voice sounds
    put(p, "PNO", 768, 72, 384);
    put(p, "PNO", 1152, 69, 384);
    put(p, "CH", 0, 60);
    put(p, "CH", 0, 64);
    put(p, "CH", 0, 67);
    const auto r = orch::analyseCounterpoint(snap(p));
    QVERIFY2(r.error.empty(), r.error.c_str());
    QCOMPARE(r.pairs.size(), std::size_t(4));  // MG-2035: the three-voice CH is reviewed as three pairs
    QCOMPARE(r.pairs[1].id, std::string("CH:upper/CH:middle"));
    const auto& pair = r.pairs.front();
    QVERIFY(pair.split);
    QCOMPARE(pair.id, std::string("PNO:upper/PNO:lower"));
    QCOMPARE(pair.measures.simultaneities, 3);
    QCOMPARE(pair.measures.crossings, 0);
    put(p, "CH", 0, 71);  // a fourth simultaneous voice: beyond the review, a texture note when named
    orch::CpOptions o;
    o.tracks = {"CH"};
    const auto named = orch::analyseCounterpoint(snap(p), o);
    QVERIFY(find(named, "cp.texture", 1));
}

void TestOrchCounterpoint::noVoices() {
    const auto r = orch::analyseCounterpoint(snap(projectFrom("MGL 1\nPPQ 96\nKEY C_MAJOR\nSECTION A 2 BARS\nTRACK DRUMS { ENGINE drums_rock; ROLE drums; CHANNEL 10 }\n")));
    QCOMPARE(r.error, std::string("orch.cp.no_voices"));
}

void TestOrchCounterpoint::candidatesSatisfyStyle() {
    auto st = makeState(projectFrom(kFixture));
    const auto s = st->current();
    const auto& c = s->project.score;
    const Tick s0 = c.timeMap.barToTick(4), s1 = c.timeMap.barToTick(8);
    orch::CpRequest req;
    req.track = "STRINGS";
    req.section = "B";
    req.candidates = 6;
    const auto res = orch::proposeCounterpoint(*s, req);
    QVERIFY2(res.ok() && !res.candidates.empty(), why(res).c_str());
    for (const auto& cand : res.candidates) {
        mgl::Project copy = s->project;
        auto rec = mgl::applyTransaction(copy, cand.transaction);
        QVERIFY2(rec.ok, describe(rec.diagnostics).c_str());
        std::vector<Note> notes;
        for (const auto& n : track(copy.score, "STRINGS")->notes)
            if (n.start >= s0 && n.start < s1) notes.push_back(n);
        QCOMPARE(notes.size(), cand.notes.size());
        std::vector<Note> up, lo;
        QVERIFY2(oracleSplit(notes, up, lo), cand.strategy.c_str());
        const auto o = oracleCount(up, lo);
        QVERIFY(o.sims >= orch::kMinCpSimultaneities);
        QCOMPARE(o.sims, cand.measures.simultaneities);
        QCOMPARE(o.crossings, 0);
        QCOMPARE(o.parallels, 0);
        QCOMPARE(o.dissonances, cand.measures.dissonances);
        QVERIFY(static_cast<double>(o.dissonances) / o.sims <= req.style.maxDissonance + 1e-9);
        QCOMPARE(cand.measures.violations, 0);
        QVERIFY(cand.score >= 0 && cand.score <= 1);
    }
}

void TestOrchCounterpoint::ceilingControlsDissonance() {
    auto st = makeState(projectFrom(kFixture));
    orch::CpRequest req;
    req.track = "STRINGS";
    req.section = "A";
    req.candidates = 4;
    req.style = *orch::counterpointStyle("free");
    for (double ceiling : {0.5, 0.2}) {
        req.style.maxDissonance = ceiling;
        const auto res = orch::proposeCounterpoint(*st->current(), req);
        for (const auto& cand : res.candidates) QVERIFY(cand.measures.dissonanceShare <= ceiling + 1e-9);
        if (!res.ok()) QCOMPARE(res.error.code, std::string("orch.cp.infeasible"));
    }
    // an impossible style: no dissonance at all, but only strategies whose rules require passing or suspended dissonance
    req.style = species();
    req.style.maxDissonance = 0;
    req.strategies = {"cpx_fourth_species", "cpx_third_species"};
    const auto none = orch::proposeCounterpoint(*st->current(), req);
    QCOMPARE(none.error.code, std::string("orch.cp.infeasible"));
    QVERIFY(none.candidates.empty());
    QVERIFY(!none.dropped.empty());
}

void TestOrchCounterpoint::overrideChangesSurvivors() {
    auto st = makeState(projectFrom(kFixture));
    orch::CpRequest req;
    req.track = "STRINGS";
    req.section = "A";
    req.candidates = 8;
    const auto strict = orch::proposeCounterpoint(*st->current(), req);
    req.style = *orch::counterpointStyle("free");
    const auto loose = orch::proposeCounterpoint(*st->current(), req);
    QVERIFY2(loose.ok(), why(loose).c_str());
    QVERIFY(loose.candidates.size() >= strict.candidates.size());
    // every species survivor (strategy, seed) also survives the looser style unless the candidate cap was reached first
    if (loose.candidates.size() < req.candidates) {
        std::set<std::pair<std::string, std::uint64_t>> l;
        for (const auto& c : loose.candidates) l.insert({c.strategy, c.seed});
        for (const auto& c : strict.candidates) QVERIFY(l.count({c.strategy, c.seed}));
    }
}

void TestOrchCounterpoint::metricsReported() {
    auto st = makeState(projectFrom(kFixture));
    orch::CpRequest req;
    req.track = "STRINGS";
    req.section = "A";
    req.candidates = 1;
    req.style = *orch::counterpointStyle("free");
    const auto res = orch::proposeCounterpoint(*st->current(), req);
    QVERIFY2(res.ok(), why(res).c_str());
    const auto& m = res.candidates.front().metrics;
    QVERIFY(m.count("voice.crossing_rate"));
    QVERIFY(m.count("voice.parallel_perfect_rate"));
    for (const auto& [id, v] : m) QVERIFY(v >= 0 && v <= 1);
}

void TestOrchCounterpoint::deterministicDistinct() {
    auto st = makeState(projectFrom(kFixture));
    orch::CpRequest req;
    req.track = "STRINGS";
    req.section = "B";
    req.candidates = 4;
    req.style = *orch::counterpointStyle("free");
    const auto a = orch::proposeCounterpoint(*st->current(), req);
    const auto b = orch::proposeCounterpoint(*st->current(), req);
    QVERIFY2(a.ok() && a.candidates.size() >= 2, why(a).c_str());
    QCOMPARE(a.candidates.size(), b.candidates.size());
    auto events = [](const std::vector<Note>& v) {
        std::set<std::pair<Tick, int>> s;
        for (const auto& n : v) s.insert({n.start, n.pitch});
        return s;
    };
    for (std::size_t i = 0; i < a.candidates.size(); ++i) {
        QCOMPARE(a.candidates[i].id, b.candidates[i].id);
        QVERIFY(a.candidates[i].notes == b.candidates[i].notes);
        for (std::size_t j = 0; j < i; ++j) {
            const auto x = events(a.candidates[i].notes), y = events(a.candidates[j].notes);
            std::set<std::pair<Tick, int>> u = x;
            u.insert(y.begin(), y.end());
            std::size_t inter = 0;
            for (const auto& e : x) inter += y.count(e);
            QVERIFY(1.0 - static_cast<double>(inter) / u.size() >= orch::kMinCpDistance - 1e-9);
        }
    }
}

void TestOrchCounterpoint::badRequests() {
    auto st = makeState(projectFrom(kFixture));
    const auto s = st->current();
    auto code = [&](orch::CpRequest r) { return orch::proposeCounterpoint(*s, r).error.code; };
    orch::CpRequest ok;
    ok.track = "STRINGS";
    ok.section = "A";
    auto r = ok;
    r.track = "NOPE";
    QCOMPARE(code(r), std::string("orch.cp.bad_request"));
    r = ok;
    r.track = "DRUMS";
    QCOMPARE(code(r), std::string("orch.cp.bad_request"));
    r = ok;
    r.section = "Z";
    QCOMPARE(code(r), std::string("orch.cp.bad_request"));
    r = ok;
    r.candidates = 0;
    QCOMPARE(code(r), std::string("orch.cp.bad_request"));
    r.candidates = 9;
    QCOMPARE(code(r), std::string("orch.cp.bad_request"));
    r = ok;
    r.strategies = {"bass_walking"};
    QCOMPARE(code(r), std::string("orch.cp.bad_request"));
    r = ok;
    r.style.maxDissonance = 1.5;
    QCOMPARE(code(r), std::string("orch.cp.bad_request"));
    orch::CpOptions o;
    o.style.maxSpacing = -1;
    QCOMPARE(orch::analyseCounterpoint(*s, o).error, std::string("orch.cp.bad_request"));
}

void TestOrchCounterpoint::lockedNotesSurvive() {
    auto st = makeState(projectFrom(kFixture));
    const auto& c0 = st->current()->project.score;
    const Tick b5 = c0.timeMap.barToTick(4), b6 = c0.timeMap.barToTick(5);
    std::vector<StableId> ids;
    for (const auto& n : track(c0, "STRINGS")->notes)
        if (n.start >= b5 && n.start < b6) ids.push_back(n.id);
    QVERIFY(!ids.empty());
    for (auto id : ids) {
        orch::LockEdit e;
        e.target = orch::LockTarget::Note;
        e.noteId = id;
        approveLock(*st, e);
    }
    const auto s = st->current();
    std::vector<Note> locked;
    for (const auto& n : track(s->project.score, "STRINGS")->notes)
        if (n.locked) locked.push_back(n);
    orch::CpRequest req;
    req.track = "STRINGS";
    req.section = "B";
    req.style = *orch::counterpointStyle("free");
    const auto res = orch::proposeCounterpoint(*s, req);
    QVERIFY2(res.ok() && !res.candidates.empty(), why(res).c_str());
    for (const auto& cand : res.candidates) {
        mgl::Project copy = s->project;
        QVERIFY(mgl::applyTransaction(copy, cand.transaction).ok);
        const auto& notes = track(copy.score, "STRINGS")->notes;
        for (const auto& n : locked) QVERIFY(std::find(notes.begin(), notes.end(), n) != notes.end());
        QVERIFY(orch::lockViolations(s->project.score, copy.score).empty());
    }
    auto staged = st->stage(orch::counterpointProposal(*s, res.candidates.front()));
    QVERIFY(staged.ok());
    auto c = st->approve({staged.pending->id, staged.pending->baseRevision, "user"});
    QVERIFY(c.ok());
    const auto& after = track(c.snapshot->project.score, "STRINGS")->notes;
    for (const auto& n : locked) QVERIFY(std::find(after.begin(), after.end(), n) != after.end());
}

void TestOrchCounterpoint::lockedRefused() {
    for (const auto target : {orch::LockTarget::Track, orch::LockTarget::Section}) {
        auto st = makeState(projectFrom(kFixture));
        orch::LockEdit e;
        e.target = target;
        e.name = target == orch::LockTarget::Track ? "STRINGS" : "A";
        approveLock(*st, e);
        orch::CpRequest req;
        req.track = "STRINGS";
        req.section = "A";
        const auto r = orch::proposeCounterpoint(*st->current(), req);
        QCOMPARE(r.error.code, std::string("orch.cp.locked"));
        QVERIFY(r.candidates.empty());
    }
}

void TestOrchCounterpoint::proposalThroughState() {
    auto st = makeState(projectFrom(kFixture));
    const auto before = st->current();
    orch::CpRequest req;
    req.track = "STRINGS";
    req.section = "A";
    req.style = *orch::counterpointStyle("free");
    const auto res = orch::proposeCounterpoint(*before, req);
    QVERIFY2(res.ok() && !res.candidates.empty(), why(res).c_str());
    const auto& cand = res.candidates.front();
    const auto prop = orch::counterpointProposal(*before, cand);
    QCOMPARE(prop.author, std::string("counterpoint_specialist"));
    QVERIFY(!prop.rationale.empty());
    auto s = st->stage(prop);
    QVERIFY2(s.ok(), (s.error.code + " " + s.error.message).c_str());
    QCOMPARE(st->current().get(), before.get());
    auto c = st->approve({s.pending->id, s.pending->baseRevision, "user"});
    QVERIFY(c.ok());
    const auto& sc = c.snapshot->project.score;
    std::vector<Note> after;
    for (const auto& n : track(sc, "STRINGS")->notes)
        if (n.start < sc.timeMap.barToTick(4)) after.push_back(n);
    QCOMPARE(after.size(), cand.notes.size());
    for (std::size_t i = 0; i < after.size(); ++i) {
        QCOMPARE(after[i].start, cand.notes[i].start);
        QCOMPARE(after[i].pitch, cand.notes[i].pitch);
    }
}

void TestOrchCounterpoint::providerCommentary() {
    auto st = makeState(projectFrom(kFixture));
    const auto offline = orch::analyseCounterpoint(*st->current());
    QVERIFY(offline.error.empty());
    {
        ai::ScriptedModelProvider mock("scripted-cp", mockCaps(), {okText(R"({"commentary":"Two independent lines with treated dissonance."})")});
        orch::RoleContext ctx;
        ctx.provider = &mock;
        const auto r = orch::analyseCounterpoint(*st->current(), {}, ctx);
        QCOMPARE(r.commentary, std::string("Two independent lines with treated dissonance."));
        QCOMPARE(r.provenance.source, orch::ProvenanceSource::Mock);
        QVERIFY(r.provenance.label().find("not a real model") != std::string::npos);
        QVERIFY(!orch::promptMinimizationViolation(mock.lastRequest(), ctx.budget).has_value());
        QCOMPARE(r.findings.size(), offline.findings.size());
    }
    {
        ai::ScriptedModelProvider mock("scripted-cp", mockCaps(), {okText("not json")});
        orch::RoleContext ctx;
        ctx.provider = &mock;
        const auto r = orch::analyseCounterpoint(*st->current(), {}, ctx);
        QVERIFY(r.commentary.empty());
        QCOMPARE(r.provenance.source, orch::ProvenanceSource::Offline);
    }
    QCOMPARE(orch::counterpointReviewToJson(offline).dump(), orch::counterpointReviewToJson(orch::analyseCounterpoint(*st->current())).dump());
}

MG_QTEST_GUILESS_MAIN(test_orch_counterpoint, TestOrchCounterpoint)
#include "test_orch_counterpoint.moc"
