// MG-208 bass specialist: register, chord tones at changes, kick alignment, flams and low collisions linked to bars
// and tracks; candidate bass lines inside the register without collisions; locked patterns survive; proposals through
// the MG-202 state; provider commentary. Fixtures are original inline MGL plans (PPQ 96, 4/4 = 384 ticks per bar).
// Oracles recount alignment, register and collisions directly from note lists.
#include "mg_test_main.h"
#include <QtTest>

#include <algorithm>
#include <cmath>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/ai/provider.h"
#include "midigenesis/generators/math.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/orchestration/bass_specialist.h"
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
    "MGL 1\nCOMPOSITION \"Bass fixture\"\nPPQ 96\nTEMPO 100\nKEY G_MAJOR\nMETER 4/4\nSECTION A 4 BARS\nSECTION B 4 BARS\n"
    "HARMONY { G | Em | C | D }\nTRACK BASS { ENGINE bass_root_fifth; ROLE bass; REGISTER E1..G2 }\n"
    "TRACK DRUMS { ENGINE drums_rock; ROLE drums; CHANNEL 10 }\nTRACK PADS { ENGINE pad_voice_led; ROLE pad }\n";
const char* kHand =
    "MGL 1\nPPQ 96\nKEY G_MAJOR\nMETER 4/4\nSECTION A 4 BARS\nHARMONY { G | C | D | G }\n"
    "TRACK BASS { ROLE bass; REGISTER E1..G2 }\nTRACK DRUMS { ROLE drums; CHANNEL 10 }\nTRACK CELLO { ROLE strings }\n";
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
void put(mgl::Project& p, const std::string& name, Tick start, int pitch, Tick dur = 96) {
    for (auto& t : p.score.tracks)
        if (t.name == name) {
            Note n;
            n.id = p.score.allocateId();
            n.start = start;
            n.duration = dur;
            n.pitch = pitch;
            t.notes.push_back(n);
            t.sortEvents();
            return;
        }
    qFatal("no track %s", name.c_str());
}
orch::Snapshot snap(const mgl::Project& p) { return orch::buildSnapshot(p, {}, 1, 0); }
const orch::BassFinding* find(const orch::BassReview& r, const std::string& code, int bar = -1) {
    for (const auto& f : r.findings)
        if (f.code == code && (bar < 0 || f.bar == bar)) return &f;
    return nullptr;
}
// independent recounts
std::set<Tick> kicks(const Composition& c) {
    std::set<Tick> out;
    for (const auto& t : c.tracks)
        if (t.role == TrackRole::Drums || t.channel == 9)
            for (const auto& n : t.notes)
                if (n.pitch == 35 || n.pitch == 36) out.insert(n.start);
    return out;
}
int collisionsOf(const Composition& c, const std::vector<Note>& bass, const std::string& bassName) {
    int n = 0;
    for (const auto& b : bass)
        for (const auto& t : c.tracks) {
            if (t.name == bassName || t.role == TrackRole::Drums || t.role == TrackRole::Percussion || t.channel == 9) continue;
            for (const auto& o : t.notes) {
                if (o.pitch >= 60 || !(o.start < b.end() && b.start < o.end())) continue;
                const int ic = std::abs(o.pitch - b.pitch) % 12;
                if (o.pitch == b.pitch || ic == 1 || ic == 11) ++n;
            }
        }
    return n;
}
double eventDistance(const std::vector<Note>& a, const std::vector<Note>& b) {
    std::set<std::pair<Tick, int>> sa, sb;
    for (const auto& n : a) sa.insert({n.start, n.pitch});
    for (const auto& n : b) sb.insert({n.start, n.pitch});
    std::set<std::pair<Tick, int>> u = sa;
    u.insert(sb.begin(), sb.end());
    if (u.empty()) return 0;
    std::size_t inter = 0;
    for (const auto& x : sa) inter += sb.count(x);
    return 1.0 - static_cast<double>(inter) / static_cast<double>(u.size());
}
std::vector<Note> sectionNotes(const Composition& c, const std::string& name, Tick s0, Tick s1) {
    std::vector<Note> out;
    for (const auto& n : track(c, name)->notes)
        if (n.start >= s0 && n.start < s1) out.push_back(n);
    return out;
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

class TestOrchBass : public QObject {
    Q_OBJECT
private slots:
    void roleProfile();
    void reviewFindsEachProblem();
    void cleanBassFullScores();
    void octaveIsNotCollision();
    void noBass();
    void noKickNotApplicable();
    void fixtureAlignmentRecount();
    void candidatesInRegisterNoCollision();
    void badRequests();
    void lockedPatternSurvives();
    void lockedTrackOrSectionRefused();
    void proposalThroughState();
    void providerCommentary();
};

void TestOrchBass::roleProfile() {
    const auto* p = orch::findRoleProfile("bass_specialist");
    QVERIFY(p && p->proposesChanges);
}

void TestOrchBass::reviewFindsEachProblem() {
    auto p = projectFrom(kHand);
    put(p, "BASS", 0, 31);        // bar 1 G1 on kick
    put(p, "DRUMS", 0, 36);
    put(p, "BASS", 192, 24);      // bar 1 C1: below E1
    put(p, "DRUMS", 192, 36);
    put(p, "BASS", 384, 30);      // bar 2 F#1 under C
    put(p, "DRUMS", 384, 36);
    put(p, "BASS", 778, 38);      // bar 3 D2, 10 ticks after the kick
    put(p, "DRUMS", 768, 36);
    put(p, "BASS", 1152, 31);     // bar 4 G1 on kick, cello G#2 above it
    put(p, "DRUMS", 1152, 36);
    put(p, "CELLO", 1152, 44);
    const auto r = orch::analyseBass(snap(p));
    QVERIFY(r.error.empty());
    QCOMPARE(r.bassTrack, std::string("BASS"));
    QCOMPARE(r.registerLow, 28);
    QCOMPARE(r.registerHigh, 43);
    const auto* reg = find(r, "bass.register", 1);
    QVERIFY(reg && reg->pitches == std::vector<int>{24});
    const auto* nct = find(r, "bass.non_chord_tone", 2);
    QVERIFY(nct && nct->chord == "C");
    const auto* flam = find(r, "bass.flam", 3);
    QVERIFY(flam && flam->other == "DRUMS");
    const auto* col = find(r, "bass.collision", 4);
    QVERIFY(col && col->other == "CELLO");
    QCOMPARE(col->pitches, (std::vector<int>{31, 44}));
    for (const auto& f : r.findings) {
        QCOMPARE(f.track, std::string("BASS"));
        QVERIFY(f.explanation.find("Bar " + std::to_string(f.bar)) != std::string::npos);
    }
    QCOMPARE(r.measures.notes, 5);
    QCOMPARE(r.measures.notesInRegister, 4);
    QCOMPARE(r.measures.flams, 1);
    QCOMPARE(r.measures.collisions, 1);
    QCOMPARE(r.measures.bassOnsets, 5);
    QCOMPARE(r.measures.alignedOnsets, 4);
    QCOMPARE(r.measures.chordChanges, 4);
    QCOMPARE(r.measures.chordToneAtChange, 3);  // G, D, G
}

void TestOrchBass::cleanBassFullScores() {
    auto p = projectFrom(kHand);
    const int roots[] = {31, 36, 38, 31};
    for (int b = 0; b < 4; ++b) {
        put(p, "BASS", b * 384, roots[b]);
        put(p, "DRUMS", b * 384, 36);
        put(p, "BASS", b * 384 + 192, roots[b] + 7 > 43 ? roots[b] - 5 : roots[b] + 7);
        put(p, "DRUMS", b * 384 + 192, 36);
    }
    const auto r = orch::analyseBass(snap(p));
    QCOMPARE(r.measures.registerCompliance, 1.0);
    QCOMPARE(r.measures.rootShare, 1.0);
    QCOMPARE(r.measures.chordToneShare, 1.0);
    QCOMPARE(r.measures.kickAlignment, 1.0);
    QCOMPARE(r.measures.flams, 0);
    QVERIFY2(r.findings.empty(), r.findings.empty() ? "" : r.findings.front().explanation.c_str());
}

void TestOrchBass::octaveIsNotCollision() {
    auto p = projectFrom(kHand);
    put(p, "BASS", 0, 31);
    put(p, "CELLO", 0, 43);  // G2 an octave above G1
    put(p, "CELLO", 384, 55);
    put(p, "BASS", 384, 36);
    const auto r = orch::analyseBass(snap(p));
    QCOMPARE(r.measures.collisions, 0);
    QVERIFY(!find(r, "bass.collision"));
}

void TestOrchBass::noBass() {
    const auto none = orch::analyseBass(snap(projectFrom("MGL 1\nPPQ 96\nKEY C_MAJOR\nSECTION A 2 BARS\nTRACK PADS { ENGINE pad_voice_led; ROLE pad }\n")));
    QCOMPARE(none.error, std::string("orch.bass.no_bass"));
    const auto empty = orch::analyseBass(snap(projectFrom(kHand)));
    QVERIFY(empty.error.empty());
    QVERIFY(find(empty, "bass.empty"));
    QCOMPARE(empty.measures.notes, 0);
    QCOMPARE(empty.measures.registerCompliance, 0.0);
    QCOMPARE(empty.measures.chordToneShare, 0.0);
}

void TestOrchBass::noKickNotApplicable() {
    auto p = projectFrom(kHand);
    put(p, "BASS", 0, 31);
    const auto r = orch::analyseBass(snap(p));
    QCOMPARE(r.measures.kickAlignment, -1.0);
    QCOMPARE(r.measures.flams, 0);
}

void TestOrchBass::fixtureAlignmentRecount() {
    auto st = makeState(projectFrom(kFixture));
    const auto& c = st->current()->project.score;
    const auto r = orch::analyseBass(*st->current());
    const auto k = kicks(c);
    QVERIFY(!k.empty());
    std::set<Tick> onsets;
    for (const auto& n : track(c, "BASS")->notes) onsets.insert(n.start);
    int aligned = 0;
    for (Tick t : onsets) aligned += k.count(t) ? 1 : 0;
    QCOMPARE(r.measures.bassOnsets, static_cast<int>(onsets.size()));
    QCOMPARE(r.measures.alignedOnsets, aligned);
    QVERIFY(std::abs(r.measures.kickAlignment - static_cast<double>(aligned) / onsets.size()) < 1e-4);
    int inReg = 0;
    for (const auto& n : track(c, "BASS")->notes) inReg += (n.pitch >= 28 && n.pitch <= 43) ? 1 : 0;
    QCOMPARE(r.measures.notesInRegister, inReg);
    QCOMPARE(r.kickTrack, std::string("DRUMS"));
}

void TestOrchBass::candidatesInRegisterNoCollision() {
    auto st = makeState(projectFrom(kFixture));
    const auto s = st->current();
    const auto& c = s->project.score;
    const Tick s0 = c.timeMap.barToTick(4), s1 = c.timeMap.barToTick(8);
    orch::BassRequest req;
    req.section = "B";
    req.candidates = 4;
    const auto a = orch::proposeBassLines(*s, req);
    QVERIFY2(a.ok(), (a.error.code + " " + a.error.message).c_str());
    QVERIFY(!a.candidates.empty());
    const auto b = orch::proposeBassLines(*s, req);
    QCOMPARE(a.candidates.size(), b.candidates.size());
    const auto current = sectionNotes(c, "BASS", s0, s1);
    const auto k = kicks(c);
    for (std::size_t i = 0; i < a.candidates.size(); ++i) {
        const auto& cand = a.candidates[i];
        QCOMPARE(cand.id, b.candidates[i].id);
        mgl::Project copy = s->project;
        auto rec = mgl::applyTransaction(copy, cand.transaction);
        QVERIFY2(rec.ok, describe(rec.diagnostics).c_str());
        const auto mine = sectionNotes(copy.score, "BASS", s0, s1);
        QCOMPARE(mine.size(), cand.notes.size());
        QVERIFY(!mine.empty());
        for (const auto& n : mine) QVERIFY2(n.pitch >= 28 && n.pitch <= 43, std::to_string(n.pitch).c_str());
        QCOMPARE(collisionsOf(copy.score, mine, "BASS"), 0);
        QCOMPARE(cand.measures.collisions, 0);
        QCOMPARE(cand.measures.registerCompliance, 1.0);
        std::set<Tick> on;
        for (const auto& n : mine) on.insert(n.start);
        int aligned = 0;
        for (Tick t : on) aligned += k.count(t) ? 1 : 0;
        QCOMPARE(cand.measures.alignedOnsets, aligned);
        QVERIFY(eventDistance(mine, current) >= orch::kMinBassDistance - 1e-9);
        for (std::size_t j = 0; j < i; ++j) QVERIFY(eventDistance(mine, a.candidates[j].notes) >= orch::kMinBassDistance - 1e-9);
        const auto info = gen::GeneratorRegistry::builtin().info(cand.strategy);
        QVERIFY(info.ok() && info.value().category == "bass");
        if (i > 0) QVERIFY(a.candidates[i - 1].score >= cand.score);
    }
}

void TestOrchBass::badRequests() {
    auto st = makeState(projectFrom(kFixture));
    const auto s = st->current();
    auto code = [&](orch::BassRequest r) { return orch::proposeBassLines(*s, r).error.code; };
    orch::BassRequest ok;
    ok.section = "A";
    auto r = ok;
    r.track = "PADS";
    QCOMPARE(code(r), std::string("orch.bass.bad_request"));
    r = ok;
    r.section = "Z";
    QCOMPARE(code(r), std::string("orch.bass.bad_request"));
    r = ok;
    r.kickTrack = "GHOST";
    QCOMPARE(code(r), std::string("orch.bass.bad_request"));
    r = ok;
    r.candidates = 0;
    QCOMPARE(code(r), std::string("orch.bass.bad_request"));
    r.candidates = 9;
    QCOMPARE(code(r), std::string("orch.bass.bad_request"));
    r = ok;
    r.strategies = {"drums_rock"};
    QCOMPARE(code(r), std::string("orch.bass.bad_request"));
}

void TestOrchBass::lockedPatternSurvives() {
    auto st = makeState(projectFrom(kFixture));
    const auto& c0 = st->current()->project.score;
    const Tick b5 = c0.timeMap.barToTick(4), b6 = c0.timeMap.barToTick(5);
    std::vector<StableId> ids;
    for (const auto& n : track(c0, "BASS")->notes)
        if (n.start >= b5 && n.start < b6) ids.push_back(n.id);
    QVERIFY(!ids.empty());
    for (auto id : ids) {
        orch::LockEdit e;
        e.target = orch::LockTarget::Note;
        e.noteId = id;
        approveLock(*st, e);
    }
    const auto s = st->current();
    std::vector<Note> pattern;
    for (const auto& n : track(s->project.score, "BASS")->notes)
        if (n.locked) pattern.push_back(n);
    QCOMPARE(pattern.size(), ids.size());
    orch::BassRequest req;
    req.section = "B";
    const auto res = orch::proposeBassLines(*s, req);
    std::string why = res.error.message; for (const auto& d : res.dropped) why += "\n" + d;
    QVERIFY2(res.ok() && !res.candidates.empty(), why.c_str());
    for (const auto& cand : res.candidates) {
        mgl::Project copy = s->project;
        QVERIFY(mgl::applyTransaction(copy, cand.transaction).ok);
        const auto& notes = track(copy.score, "BASS")->notes;
        for (const auto& n : pattern) QVERIFY(std::find(notes.begin(), notes.end(), n) != notes.end());
        QVERIFY(orch::lockViolations(s->project.score, copy.score).empty());
    }
    auto staged = st->stage(orch::bassProposal(*s, res.candidates.front()));
    QVERIFY2(staged.ok(), staged.error.message.c_str());
    auto c = st->approve({staged.pending->id, staged.pending->baseRevision, "user"});
    QVERIFY(c.ok());
    const auto& after = track(c.snapshot->project.score, "BASS")->notes;
    for (const auto& n : pattern) QVERIFY(std::find(after.begin(), after.end(), n) != after.end());
}

void TestOrchBass::lockedTrackOrSectionRefused() {
    {
        auto st = makeState(projectFrom(kFixture));
        orch::LockEdit e;
        e.target = orch::LockTarget::Track;
        e.name = "BASS";
        approveLock(*st, e);
        orch::BassRequest req;
        req.section = "A";
        const auto r = orch::proposeBassLines(*st->current(), req);
        QCOMPARE(r.error.code, std::string("orch.bass.locked"));
        QVERIFY(r.candidates.empty());
    }
    {
        auto st = makeState(projectFrom(kFixture));
        orch::LockEdit e;
        e.target = orch::LockTarget::Section;
        e.name = "A";
        approveLock(*st, e);
        orch::BassRequest req;
        req.section = "A";
        QCOMPARE(orch::proposeBassLines(*st->current(), req).error.code, std::string("orch.bass.locked"));
    }
}

void TestOrchBass::proposalThroughState() {
    auto st = makeState(projectFrom(kFixture));
    const auto before = st->current();
    orch::BassRequest req;
    req.section = "A";
    const auto res = orch::proposeBassLines(*before, req);
    QVERIFY(res.ok() && !res.candidates.empty());
    const auto& cand = res.candidates.front();
    const auto prop = orch::bassProposal(*before, cand);
    QCOMPARE(prop.author, std::string("bass_specialist"));
    QVERIFY(!prop.rationale.empty());
    auto s = st->stage(prop);
    QVERIFY2(s.ok(), (s.error.code + " " + s.error.message).c_str());
    QCOMPARE(st->current().get(), before.get());
    auto c = st->approve({s.pending->id, s.pending->baseRevision, "user"});
    QVERIFY(c.ok());
    const auto& sc = c.snapshot->project.score;
    const auto after = sectionNotes(sc, "BASS", 0, sc.timeMap.barToTick(4));
    QCOMPARE(after.size(), cand.notes.size());
    for (std::size_t i = 0; i < after.size(); ++i) {
        QCOMPARE(after[i].start, cand.notes[i].start);
        QCOMPARE(after[i].pitch, cand.notes[i].pitch);
    }
}

void TestOrchBass::providerCommentary() {
    auto st = makeState(projectFrom(kFixture));
    const auto offline = orch::analyseBass(*st->current());
    {
        ai::ScriptedModelProvider mock("scripted-bass", mockCaps(), {okText(R"({"commentary":"The bass locks to the kick on most downbeats."})")});
        orch::RoleContext ctx;
        ctx.provider = &mock;
        const auto r = orch::analyseBass(*st->current(), {}, ctx);
        QCOMPARE(r.commentary, std::string("The bass locks to the kick on most downbeats."));
        QCOMPARE(r.provenance.source, orch::ProvenanceSource::Mock);
        QVERIFY(r.provenance.label().find("not a real model") != std::string::npos);
        QVERIFY(!orch::promptMinimizationViolation(mock.lastRequest(), ctx.budget).has_value());
        QCOMPARE(r.measures.alignedOnsets, offline.measures.alignedOnsets);
    }
    {
        ai::ScriptedModelProvider mock("scripted-bass", mockCaps(), {okText("not json")});
        orch::RoleContext ctx;
        ctx.provider = &mock;
        const auto r = orch::analyseBass(*st->current(), {}, ctx);
        QVERIFY(r.commentary.empty());
        QCOMPARE(r.provenance.source, orch::ProvenanceSource::Offline);
    }
    QCOMPARE(orch::bassReviewToJson(offline).dump(), orch::bassReviewToJson(orch::analyseBass(*st->current())).dump());
}

MG_QTEST_GUILESS_MAIN(test_orch_bass, TestOrchBass)
#include "test_orch_bass.moc"
