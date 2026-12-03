// MG-207 rhythm specialist: meter-aware grid (hand-written weight tables), bar/track-linked review, distinct
// meter-aware candidate rhythms evaluated by dry runs, locks, proposals through the MG-202 state, provider commentary.
// Fixtures are original inline MGL plans in 4/4, 3/4, 6/8 and 7/8 (PPQ 96). Oracles are independent of the
// specialist: onset sets recomputed from note start ticks and Jaccard distances recomputed here.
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
#include "midigenesis/orchestration/rhythm_specialist.h"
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
std::string meterPlan(const std::string& meter) {
    return "MGL 1\nCOMPOSITION \"Rhythm fixture " + meter + "\"\nPPQ 96\nTEMPO 104\nKEY C_MAJOR\nMETER " + meter +
           "\nSECTION A 4 BARS\nSECTION B 4 BARS\nHARMONY { C | F | G | C }\n"
           "TRACK LEAD { ENGINE rg_additive_grouping; ROLE lead; REGISTER C4..C6 }\n"
           "TRACK DRUMS { ENGINE drums_rock; ROLE drums; CHANNEL 10 }\n";
}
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
const Track* track(const Composition& c, const std::string& name) {
    for (const auto& t : c.tracks)
        if (t.name == name) return &t;
    return nullptr;
}
// Hand-built project: plan without engines, notes written directly (no generator involved).
mgl::Project handBuilt(const std::string& meter, int bars, const std::vector<std::string>& tracks) {
    std::string text = "MGL 1\nPPQ 96\nKEY C_MAJOR\nMETER " + meter + "\nSECTION A " + std::to_string(bars) + " BARS\n";
    for (const auto& t : tracks) text += "TRACK " + t + " { ROLE " + (t == "DRUMS" ? "drums" : t == "BASS" ? "bass" : "lead") + " }\n";
    return projectFrom(text);
}
void put(mgl::Project& p, const std::string& name, Tick start, int pitch, int velocity = 90, Tick dur = 12) {
    for (auto& t : p.score.tracks)
        if (t.name == name) {
            Note n;
            n.id = p.score.allocateId();
            n.start = start;
            n.duration = dur;
            n.pitch = pitch;
            n.velocity = velocity;
            t.notes.push_back(n);
            t.sortEvents();
            return;
        }
    qFatal("no track %s", name.c_str());
}
orch::Snapshot snap(const mgl::Project& p) { return orch::buildSnapshot(p, {}, 1, 0); }
const orch::BarProfile* profile(const orch::RhythmReview& r, const std::string& t, int bar) {
    for (const auto& b : r.profiles)
        if (b.track == t && b.bar == bar) return &b;
    return nullptr;
}
bool hasFinding(const orch::RhythmReview& r, const std::string& code, const std::string& t = "", int bar = -1) {
    return std::any_of(r.findings.begin(), r.findings.end(),
                       [&](const orch::RhythmFinding& f) { return f.code == code && (t.empty() || f.track == t) && (bar < 0 || f.bar == bar); });
}
// Independent onset set of a track inside [s0, s1): (1-based bar, nearest sixteenth) from start ticks.
std::vector<orch::Onset> onsetsOf(const Composition& c, const std::string& name, Tick s0, Tick s1) {
    std::set<orch::Onset> out;
    const Tick unit = c.timeMap.ppq() / 4;
    for (const auto& n : track(c, name)->notes) {
        if (n.start < s0 || n.start >= s1) continue;
        const auto bp = c.timeMap.tickToBar(n.start);
        const int positions = static_cast<int>(c.timeMap.ticksPerBar(bp.bar) / unit);
        const int pos = std::min(positions - 1, static_cast<int>((bp.tickInBar + unit / 2) / unit));
        out.insert({bp.bar + 1, pos});
    }
    return {out.begin(), out.end()};
}
double jaccard(const std::vector<orch::Onset>& a, const std::vector<orch::Onset>& b) {
    std::set<orch::Onset> sa(a.begin(), a.end()), sb(b.begin(), b.end()), u = sa;
    u.insert(sb.begin(), sb.end());
    if (u.empty()) return 0;
    std::size_t inter = 0;
    for (const auto& x : sa) inter += sb.count(x);
    return 1.0 - static_cast<double>(inter) / static_cast<double>(u.size());
}
const std::vector<std::string> kGrammar = {"rg_additive_grouping", "rg_metric_displacement", "rg_complementary", "rg_hocket",
                                           "rg_hemiola", "rg_cross_rhythm", "rg_alternating_density"};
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

class TestOrchRhythm : public QObject {
    Q_OBJECT
private slots:
    void roleProfile();
    void gridWeightTables();
    void meterChangeBarByBar();
    void syncopationAndCoincidence();
    void accentsAgainstMeter();
    void unisonReported();
    void missingDownbeat();
    void profilesLinked();
    void distinctCandidatesPerMeter_data();
    void distinctCandidatesPerMeter();
    void partnerCoincidence();
    void lockedRefused();
    void lockedNotesKept();
    void badRequests();
    void proposalThroughState();
    void providerCommentary();
};

void TestOrchRhythm::roleProfile() {
    const auto* p = orch::findRoleProfile("rhythm_specialist");
    QVERIFY(p && p->proposesChanges);
}

void TestOrchRhythm::gridWeightTables() {
    const std::vector<int> w44 = {4, 0, 1, 0, 2, 0, 1, 0, 3, 0, 1, 0, 2, 0, 1, 0};
    const std::vector<int> w34 = {4, 0, 1, 0, 2, 0, 1, 0, 2, 0, 1, 0};
    const std::vector<int> w68 = {4, 0, 1, 0, 1, 0, 2, 0, 1, 0, 1, 0};
    const std::vector<int> w78 = {4, 0, 1, 0, 2, 0, 1, 0, 2, 0, 1, 0, 1, 0};
    QCOMPARE(orch::metricGrid(4, 4, 96).weights, w44);
    QCOMPARE(orch::metricGrid(3, 4, 96).weights, w34);
    QCOMPARE(orch::metricGrid(6, 8, 96).weights, w68);
    QCOMPARE(orch::metricGrid(7, 8, 96).weights, w78);
    QCOMPARE(orch::metricGrid(7, 8, 96).groups, (std::vector<int>{2, 2, 3}));
    QCOMPARE(orch::metricGrid(6, 8, 96).groups, (std::vector<int>{3, 3}));
    QCOMPARE(orch::metricGrid(4, 4, 96).unit, Tick(24));
    const auto g128 = orch::metricGrid(12, 8, 96);
    QCOMPARE(g128.positions, 24);
    QCOMPARE(g128.weights[12], 3);
    QCOMPARE(g128.weights[6], 2);
    QCOMPARE(orch::metricGrid(5, 8, 96).groups, (std::vector<int>{2, 3}));
    QVERIFY(orch::metricGrid(4, 3, 96).weights.empty());
}

void TestOrchRhythm::meterChangeBarByBar() {
    auto p = projectFrom("MGL 1\nPPQ 96\nKEY C_MAJOR\nMETER 4/4\nMETER 7/8 AT BAR 3\nSECTION A 4 BARS\nTRACK LEAD { ROLE lead }\n");
    // one onset on each downbeat
    for (int b = 0; b < 4; ++b) put(p, "LEAD", p.score.timeMap.barToTick(b), 60);
    const auto r = orch::reviewRhythm(snap(p));
    QCOMPARE(profile(r, "LEAD", 1)->meter, std::string("4/4"));
    QCOMPARE(profile(r, "LEAD", 3)->meter, std::string("7/8"));
    QCOMPARE(profile(r, "LEAD", 4)->meter, std::string("7/8"));
    QCOMPARE(profile(r, "LEAD", 3)->positions, std::vector<int>{0});
    QCOMPARE(orch::metricGrid(7, 8, 96).positions, 14);
}

void TestOrchRhythm::syncopationAndCoincidence() {
    auto p = handBuilt("4/4", 2, {"DRUMS", "LEAD"});
    for (int b = 0; b < 2; ++b)
        for (int k = 0; k < 4; ++k) {
            put(p, "DRUMS", b * 384 + k * 96, 36);
            put(p, "LEAD", b * 384 + k * 96 + 48, 72);
        }
    const auto r = orch::reviewRhythm(snap(p));
    const auto* d = profile(r, "DRUMS", 1);
    const auto* l = profile(r, "LEAD", 1);
    QVERIFY(d && l);
    QCOMPARE(d->onsets, 4);
    QCOMPARE(l->positions, (std::vector<int>{2, 6, 10, 14}));
    QCOMPARE(d->density, 1.0);
    QVERIFY(l->syncopation > d->syncopation);
    QCOMPARE(d->syncopation, 0.0);
    QCOMPARE(d->offGrid, 0);
    QCOMPARE(r.pairs.size(), std::size_t(1));
    QCOMPARE(r.pairs.front().coincidence, 0.0);
    QVERIFY(!hasFinding(r, "rhythm.unison"));
}

void TestOrchRhythm::accentsAgainstMeter() {
    auto p = handBuilt("3/4", 1, {"LEAD"});
    for (int k = 0; k < 6; ++k) put(p, "LEAD", k * 48, 60, k % 2 ? 115 : 50);
    put(p, "LEAD", 7, 64);  // one off-grid onset
    const auto r = orch::reviewRhythm(snap(p));
    QVERIFY(hasFinding(r, "rhythm.accent_against_meter", "LEAD", 1));
    QVERIFY(profile(r, "LEAD", 1)->accentAlignment < -10);
    QCOMPARE(profile(r, "LEAD", 1)->offGrid, 1);
    QVERIFY(hasFinding(r, "rhythm.off_grid", "LEAD", 1));
}

void TestOrchRhythm::unisonReported() {
    auto p = handBuilt("4/4", 2, {"LEAD", "BASS"});
    for (int b = 0; b < 2; ++b)
        for (Tick t : {0, 96, 144, 288}) {
            put(p, "LEAD", b * 384 + t, 72);
            put(p, "BASS", b * 384 + t, 36);
        }
    const auto r = orch::reviewRhythm(snap(p));
    const auto it = std::find_if(r.findings.begin(), r.findings.end(), [](const orch::RhythmFinding& f) { return f.code == "rhythm.unison"; });
    QVERIFY(it != r.findings.end());
    QCOMPARE(it->section, std::string("A"));
    QVERIFY(it->explanation.find("LEAD") != std::string::npos && it->explanation.find("BASS") != std::string::npos);
    QCOMPARE(r.pairs.front().coincidence, 1.0);
}

void TestOrchRhythm::missingDownbeat() {
    auto p = handBuilt("4/4", 2, {"BASS"});
    put(p, "BASS", 0, 36);
    put(p, "BASS", 384 + 96, 36);  // bar 2 starts late
    const auto r = orch::reviewRhythm(snap(p));
    QVERIFY(hasFinding(r, "rhythm.missing_downbeat", "BASS", 2));
    QVERIFY(!hasFinding(r, "rhythm.missing_downbeat", "BASS", 1));
}

void TestOrchRhythm::profilesLinked() {
    auto st = makeState(projectFrom(meterPlan("6/8")));
    const auto s = st->current();
    const auto r = orch::reviewRhythm(*s);
    QVERIFY(!r.profiles.empty());
    for (const auto& b : r.profiles) {
        QVERIFY(track(s->project.score, b.track));
        QVERIFY(b.bar >= 1 && b.bar <= 8);
        QCOMPARE(b.meter, std::string("6/8"));
        for (int pos : b.positions) QVERIFY(pos >= 0 && pos < 12);
    }
    for (const auto& f : r.findings) {
        QVERIFY(f.explanation.find(std::to_string(f.bar)) != std::string::npos);
        QVERIFY(f.section == "A" || f.section == "B");
    }
    for (std::size_t i = 1; i < r.findings.size(); ++i) QVERIFY(r.findings[i - 1].bar <= r.findings[i].bar);
}

void TestOrchRhythm::distinctCandidatesPerMeter_data() {
    QTest::addColumn<QString>("meter");
    QTest::newRow("4/4") << "4/4";
    QTest::newRow("3/4") << "3/4";
    QTest::newRow("6/8") << "6/8";
    QTest::newRow("7/8") << "7/8";
}

void TestOrchRhythm::distinctCandidatesPerMeter() {
    QFETCH(QString, meter);
    auto st = makeState(projectFrom(meterPlan(meter.toStdString())));
    const auto s = st->current();
    const Composition& c = s->project.score;
    const Tick s0 = c.timeMap.barToTick(4), s1 = c.timeMap.barToTick(8);
    orch::RhythmRequest req;
    req.track = "LEAD";
    req.section = "B";
    req.candidates = 4;
    req.strategies = kGrammar;
    const auto a = orch::proposeRhythms(*s, req);
    QVERIFY2(a.ok(), (a.error.code + " " + a.error.message).c_str());
    QVERIFY(a.candidates.size() >= 2);
    const auto b = orch::proposeRhythms(*s, req);
    QCOMPARE(a.candidates.size(), b.candidates.size());
    const auto current = onsetsOf(c, "LEAD", s0, s1);
    for (std::size_t i = 0; i < a.candidates.size(); ++i) {
        const auto& cand = a.candidates[i];
        QCOMPARE(cand.onsets, b.candidates[i].onsets);
        QVERIFY(std::find(kGrammar.begin(), kGrammar.end(), cand.strategy) != kGrammar.end());
        // hemiola and cross-rhythm place onsets between sixteenths on purpose; they report their on-grid share
        if (cand.strategy != "rg_hemiola" && cand.strategy != "rg_cross_rhythm")
            QVERIFY2(cand.onGridShare >= 0.95, (cand.strategy + " " + std::to_string(cand.onGridShare)).c_str());
        QVERIFY(cand.onGridShare > 0 && cand.onGridShare <= 1);
        // independent dry run and onset extraction
        mgl::Project copy = s->project;
        auto rec = mgl::applyTransaction(copy, cand.transaction);
        QVERIFY2(rec.ok, describe(rec.diagnostics).c_str());
        const auto mine = onsetsOf(copy.score, "LEAD", s0, s1);
        QCOMPARE(mine, cand.onsets);
        for (const auto& [bar, pos] : mine) QVERIFY(bar >= 5 && bar <= 8);
        QVERIFY(jaccard(mine, current) >= orch::kMinRhythmDistance - 1e-9);
        QVERIFY(std::abs(orch::onsetDistance(mine, current) - jaccard(mine, current)) < 1e-9);
        // notes outside the section are unchanged
        QCOMPARE(onsetsOf(copy.score, "LEAD", 0, s0), onsetsOf(c, "LEAD", 0, s0));
        for (std::size_t j = 0; j < i; ++j) QVERIFY(jaccard(mine, a.candidates[j].onsets) >= orch::kMinRhythmDistance - 1e-9);
    }
}

void TestOrchRhythm::partnerCoincidence() {
    auto st = makeState(projectFrom(meterPlan("4/4")));
    orch::RhythmRequest req;
    req.track = "LEAD";
    req.section = "A";
    req.candidates = 4;
    req.strategies = kGrammar;
    req.partner = "DRUMS";
    const auto res = orch::proposeRhythms(*st->current(), req);
    QVERIFY(res.ok() && !res.candidates.empty());
    const Composition& c = st->current()->project.score;
    const auto drums = onsetsOf(c, "DRUMS", 0, c.timeMap.barToTick(4));
    for (std::size_t i = 0; i < res.candidates.size(); ++i) {
        const auto& cand = res.candidates[i];
        QVERIFY(cand.partnerCoincidence >= 0 && cand.partnerCoincidence <= 1);
        QVERIFY(std::abs(cand.partnerCoincidence - (1.0 - jaccard(cand.onsets, drums))) < 1e-4);
        if (i > 0) QVERIFY(res.candidates[i - 1].score >= cand.score);
    }
}

void TestOrchRhythm::lockedRefused() {
    {
        auto st = makeState(projectFrom(meterPlan("4/4")));
        orch::LockEdit e;
        e.target = orch::LockTarget::Track;
        e.name = "LEAD";
        approveLock(*st, e);
        orch::RhythmRequest req;
        req.track = "LEAD";
        req.section = "A";
        const auto r = orch::proposeRhythms(*st->current(), req);
        QCOMPARE(r.error.code, std::string("orch.rhythm.locked"));
        QVERIFY(r.candidates.empty());
    }
    {
        auto st = makeState(projectFrom(meterPlan("4/4")));
        orch::LockEdit e;
        e.target = orch::LockTarget::Section;
        e.name = "B";
        approveLock(*st, e);
        orch::RhythmRequest req;
        req.track = "LEAD";
        req.section = "B";
        QCOMPARE(orch::proposeRhythms(*st->current(), req).error.code, std::string("orch.rhythm.locked"));
        req.section = "A";
        QVERIFY(orch::proposeRhythms(*st->current(), req).ok());
    }
}

void TestOrchRhythm::lockedNotesKept() {
    auto st = makeState(projectFrom(meterPlan("6/8")));
    const Composition& c0 = st->current()->project.score;
    const Tick s0 = c0.timeMap.barToTick(0), s1 = c0.timeMap.barToTick(4);
    std::vector<StableId> ids;
    for (const auto& n : track(c0, "LEAD")->notes)
        if (n.start >= s0 && n.start < s1 && ids.size() < 3) ids.push_back(n.id);
    QVERIFY(!ids.empty());
    for (auto id : ids) {
        orch::LockEdit e;
        e.target = orch::LockTarget::Note;
        e.noteId = id;
        approveLock(*st, e);
    }
    const auto s = st->current();
    std::vector<Note> locked;
    for (const auto& n : track(s->project.score, "LEAD")->notes)
        if (n.locked) locked.push_back(n);
    orch::RhythmRequest req;
    req.track = "LEAD";
    req.section = "A";
    req.strategies = kGrammar;
    const auto res = orch::proposeRhythms(*s, req);
    QVERIFY(res.ok() && !res.candidates.empty());
    for (const auto& cand : res.candidates) {
        mgl::Project copy = s->project;
        QVERIFY(mgl::applyTransaction(copy, cand.transaction).ok);
        const auto& notes = track(copy.score, "LEAD")->notes;
        for (const auto& n : locked) QVERIFY(std::find(notes.begin(), notes.end(), n) != notes.end());
        QVERIFY(orch::lockViolations(s->project.score, copy.score).empty());
    }
}

void TestOrchRhythm::badRequests() {
    auto st = makeState(projectFrom(meterPlan("4/4")));
    const auto s = st->current();
    auto code = [&](orch::RhythmRequest r) { return orch::proposeRhythms(*s, r).error.code; };
    orch::RhythmRequest ok;
    ok.track = "LEAD";
    ok.section = "A";
    auto r = ok;
    r.track = "NOPE";
    QCOMPARE(code(r), std::string("orch.rhythm.bad_request"));
    r = ok;
    r.section = "Z";
    QCOMPARE(code(r), std::string("orch.rhythm.bad_request"));
    r = ok;
    r.candidates = 0;
    QCOMPARE(code(r), std::string("orch.rhythm.bad_request"));
    r.candidates = 9;
    QCOMPARE(code(r), std::string("orch.rhythm.bad_request"));
    r = ok;
    r.strategies = {"bass_walking"};
    QCOMPARE(code(r), std::string("orch.rhythm.bad_request"));
    r = ok;
    r.partner = "GHOST";
    QCOMPARE(code(r), std::string("orch.rhythm.bad_request"));
    QVERIFY(orch::proposeRhythms(*s, ok).ok());
}

void TestOrchRhythm::proposalThroughState() {
    auto st = makeState(projectFrom(meterPlan("7/8")));
    const auto before = st->current();
    orch::RhythmRequest req;
    req.track = "LEAD";
    req.section = "B";
    req.strategies = kGrammar;
    const auto res = orch::proposeRhythms(*before, req);
    QVERIFY(res.ok() && !res.candidates.empty());
    const auto& cand = res.candidates.front();
    const auto prop = orch::rhythmProposal(*before, cand);
    QCOMPARE(prop.author, std::string("rhythm_specialist"));
    QVERIFY(!prop.rationale.empty());
    auto s = st->stage(prop);
    QVERIFY2(s.ok(), (s.error.code + " " + s.error.message + "\n" + describe(s.error.diagnostics)).c_str());
    QCOMPARE(st->current().get(), before.get());
    auto c = st->approve({s.pending->id, s.pending->baseRevision, "user"});
    QVERIFY(c.ok());
    const Composition& after = c.snapshot->project.score;
    QCOMPARE(onsetsOf(after, "LEAD", after.timeMap.barToTick(4), after.timeMap.barToTick(8)), cand.onsets);
}

void TestOrchRhythm::providerCommentary() {
    auto st = makeState(projectFrom(meterPlan("4/4")));
    const auto offline = orch::reviewRhythm(*st->current());
    {
        ai::ScriptedModelProvider mock("scripted-rhythm", mockCaps(), {okText(R"({"commentary":"The lead interlocks with the drums."})")});
        orch::RoleContext ctx;
        ctx.provider = &mock;
        const auto r = orch::reviewRhythm(*st->current(), {}, ctx);
        QCOMPARE(r.commentary, std::string("The lead interlocks with the drums."));
        QCOMPARE(r.provenance.source, orch::ProvenanceSource::Mock);
        QVERIFY(r.provenance.label().find("not a real model") != std::string::npos);
        QVERIFY(!orch::promptMinimizationViolation(mock.lastRequest(), ctx.budget).has_value());
        QCOMPARE(r.profiles.size(), offline.profiles.size());
    }
    {
        ai::ScriptedModelProvider mock("scripted-rhythm", mockCaps(), {okText("not json")});
        orch::RoleContext ctx;
        ctx.provider = &mock;
        const auto r = orch::reviewRhythm(*st->current(), {}, ctx);
        QVERIFY(r.commentary.empty());
        QCOMPARE(r.provenance.source, orch::ProvenanceSource::Offline);
        QVERIFY(!r.provenance.fallbackReason.empty());
    }
    QCOMPARE(orch::rhythmReviewToJson(offline).dump(), orch::rhythmReviewToJson(orch::reviewRhythm(*st->current())).dump());
}

MG_QTEST_GUILESS_MAIN(test_orch_rhythm, TestOrchRhythm)
#include "test_orch_rhythm.moc"
