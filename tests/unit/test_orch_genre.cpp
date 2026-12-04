// MG-215 genre specialist: explicit style targets of a catalog genre profile (tempo, metre, key mode, harmonic rhythm,
// roles, strategy per track, advisory metric conventions), profile ranking and selection, transparent exceptions (from
// the request and from hard intent constraints), tempo and strategy adaptation candidates, refusal of artist or work
// references, locks, proposals through the MG-202 state and provider commentary. Fixtures are original inline MGL
// plans and catalog compose requests (PPQ 96, 4/4). The oracle in this file recounts targets from the score and the
// catalog profile and checks unchanged notes.
#include "mg_test_main.h"
#include <QtTest>

#include <algorithm>
#include <cmath>
#include <optional>
#include <set>
#include <string>
#include <tuple>
#include <vector>

#include "midigenesis/ai/provider.h"
#include "midigenesis/generators/genre_profiles.h"
#include "midigenesis/generators/song.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/orchestration/genre_specialist.h"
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
    "MGL 1\nCOMPOSITION \"Genre fixture\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS { ENERGY 0.5 }\nSECTION B 4 BARS { ENERGY 0.7 }\n"
    "HARMONY { C | Am | F | G }\nTRACK LEAD { ENGINE contour_arch; ROLE lead; REGISTER C5..C6 }\nTRACK BASS { ENGINE bass_root_fifth; ROLE bass }\n"
    "TRACK DRUMS { ENGINE drums_rock; ROLE drums; CHANNEL 10 }\n";
std::unique_ptr<orch::CompositionState> makeState(mgl::Project p, std::vector<orch::IntentConstraint> cs = {}) {
    auto r = orch::CompositionState::create(std::move(p), std::move(cs));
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
const orch::GenreTarget* target(const orch::GenreReview& r, const std::string& id) {
    for (const auto& t : r.targets)
        if (t.id == id) return &t;
    return nullptr;
}
const orch::GenreFinding* find(const orch::GenreReview& r, const std::string& code) {
    for (const auto& f : r.findings)
        if (f.code == code) return &f;
    return nullptr;
}
orch::Snapshot snap(const mgl::Project& p, std::vector<orch::IntentConstraint> cs = {}) { return orch::buildSnapshot(p, std::move(cs), 1, 0); }
using NoteKey = std::tuple<Tick, int, Tick, int>;
std::vector<NoteKey> keys(const Track& t) {
    std::vector<NoteKey> v;
    for (const auto& n : t.notes) v.push_back({n.start, n.pitch, n.duration, n.velocity});
    std::sort(v.begin(), v.end());
    return v;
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
std::string why(const orch::GenreResult& r) {
    std::string s = r.error.code + " " + r.error.message;
    for (const auto& d : r.dropped) s += "\n  " + d;
    return s;
}
bool droppedMentions(const orch::GenreResult& r, const std::string& what) {
    return std::any_of(r.dropped.begin(), r.dropped.end(), [&](const std::string& d) { return d.find(what) != std::string::npos; });
}
orch::IntentConstraint constraint(const std::string& id, orch::ConstraintKind k, const std::string& value, bool hard) {
    orch::IntentConstraint c;
    c.id = id;
    c.kind = k;
    c.value = value;
    c.hard = hard;
    return c;
}
}  // namespace

class TestOrchGenre : public QObject {
    Q_OBJECT
private slots:
    void roleProfile();
    void houseTargets();
    void softTempoRange();
    void metricTargets();
    void unknownProfile();
    void harmonicRhythmUnknown();
    void rankingAndSelection();
    void intentSelection();
    void intentException();
    void requestException();
    void tempoCandidate();
    void engineCandidates();
    void exceptionsHonoured();
    void outOfScope();
    void badRequests();
    void artistReferences();
    void artistHintRefused();
    void lockedTrackSkipped();
    void proposalThroughState();
    void providerCommentary();
};

void TestOrchGenre::roleProfile() {
    const auto* p = orch::findRoleProfile("genre_specialist");
    QVERIFY(p && p->proposesChanges);
}

// Research mismatch item 5: genre ranges are soft. A tempo outside the profile range is a graded penalty proportional
// to its relative distance from the nearest bound (full penalty at gen::kSoftRangeFullDeviation), an info finding up
// to gen::kSoftRangeWarnDeviation and a warning beyond; it never zeroes the target or rejects the piece.
void TestOrchGenre::softTempoRange() {
    const auto prof = gen::findGenreProfile("house").value();  // 118-128 BPM
    QCOMPARE(gen::rangeDeviation(120.0, 118.0, 128.0), 0.0);
    QVERIFY(std::abs(gen::rangeDeviation(100.0, 118.0, 128.0) - 18.0 / 118.0) < 1e-12);
    QVERIFY(std::abs(gen::rangeDeviation(140.8, 118.0, 128.0) - 0.1) < 1e-12);
    QCOMPARE(gen::softRangePenalty(0.0), 0.0);
    QVERIFY(std::abs(gen::softRangePenalty(gen::kSoftRangeFullDeviation / 2) - 0.5) < 1e-12);
    QCOMPARE(gen::softRangePenalty(1.0), 1.0);
    QVERIFY(std::abs(gen::tempoRangeDeviation(prof.preset, 100.0) - 18.0 / 118.0) < 1e-12);
    auto at = [&](int bpm) {
        std::string text = kFixture;
        text.replace(text.find("TEMPO 100"), 9, "TEMPO " + std::to_string(bpm));
        orch::GenreOptions o;
        o.profile = "house";
        return orch::analyseGenre(snap(projectFrom(text)), o);
    };
    const auto in = at(124), near = at(116), far = at(100);
    QCOMPARE(target(in, "tempo")->penalty, 0.0);
    QCOMPARE(target(near, "tempo")->status, std::string("missed"));
    QVERIFY(std::abs(target(near, "tempo")->deviation - 2.0 / 118.0) < 1e-5  /* tempo map stores microseconds per quarter */);
    QVERIFY(std::abs(target(near, "tempo")->penalty - gen::softRangePenalty(2.0 / 118.0)) < 1e-4);
    QVERIFY(target(near, "tempo")->penalty > 0.0 && target(near, "tempo")->penalty < target(far, "tempo")->penalty);
    QVERIFY(target(far, "tempo")->penalty < 1.0);
    auto sev = [&](const orch::GenreReview& r) {
        for (const auto& f : r.findings)
            if (f.code == "genre.target_missed" && f.target == "tempo") return std::optional<orch::FindingSeverity>(f.severity);
        return std::optional<orch::FindingSeverity>();
    };
    QVERIFY(!sev(in));
    QCOMPARE(*sev(near), orch::FindingSeverity::Info);      // 1.7% outside: a note, not a warning
    QCOMPARE(*sev(far), orch::FindingSeverity::Warning);    // 15% outside: a warning, still graded
    // the profile score is graded: a tempo just outside the range costs little, a far one more, never everything
    const auto houseOf = [&](int bpm) {
        std::string text = kFixture;
        text.replace(text.find("TEMPO 100"), 9, "TEMPO " + std::to_string(bpm));
        for (const auto& m : orch::rankGenreProfiles(snap(projectFrom(text))))
            if (m.profile == "house") return m;
        return orch::GenreMatch{};
    };
    const auto mIn = houseOf(124), mNear = houseOf(116), mFar = houseOf(100);
    QVERIFY(mIn.score > mNear.score && mNear.score > mFar.score);
    const int n = mNear.met + mNear.missed;
    QVERIFY(std::abs(mNear.score - std::round((mIn.met - 1 + (1.0 - target(near, "tempo")->penalty)) / n * 10000.0) / 10000.0) < 1e-9);
    QVERIFY(mFar.score > static_cast<double>(mFar.met) / n);  // partial credit, not a hard miss
}

void TestOrchGenre::houseTargets() {
    const auto p = projectFrom(kFixture);
    orch::GenreOptions o;
    o.profile = "house";
    const auto r = orch::analyseGenre(snap(p), o);
    QVERIFY2(r.error.empty(), r.error.c_str());
    QCOMPARE(r.selection, std::string("request"));
    QCOMPARE(r.family, std::string("electronic"));
    const auto prof = gen::findGenreProfile("house").value();
    // independent recount
    const double bpm = p.score.timeMap.tempos().front().bpm();
    const bool tempoOk = bpm >= prof.preset.tempoMin - 1e-9 && bpm <= prof.preset.tempoMax + 1e-9;
    QCOMPARE(target(r, "tempo")->status, std::string(tempoOk ? "met" : "missed"));
    QCOMPARE(target(r, "tempo")->status, std::string("missed"));
    QVERIFY(target(r, "tempo")->expected.find("118") != std::string::npos);
    QCOMPARE(target(r, "meter")->status, std::string("met"));
    QCOMPARE(target(r, "key_mode")->status, std::string(p.score.key.scale == prof.preset.defaultKey.scale ? "met" : "missed"));
    QCOMPARE(target(r, "key_mode")->status, std::string("missed"));
    for (const auto& rs : prof.preset.roles) {
        const std::string id = "role:" + roleName(rs.role);
        bool present = false;
        for (const auto& t : p.score.tracks) present = present || (t.role == rs.role && !t.notes.empty());
        QVERIFY2(target(r, id), id.c_str());
        QCOMPARE(target(r, id)->status, std::string(present ? "met" : "missed"));
    }
    QCOMPARE(target(r, "role:drums")->status, std::string("met"));
    QCOMPARE(target(r, "role:pad")->status, std::string("missed"));
    const auto* eb = target(r, "engine:BASS");
    QVERIFY(eb && eb->advisory);
    QCOMPARE(eb->expected, std::string("bass_syncopated"));
    QCOMPARE(eb->actual, std::string("bass_root_fifth"));
    QCOMPARE(eb->status, std::string("missed"));
    QVERIFY(target(r, "engine:DRUMS"));
    QVERIFY(!target(r, "engine:LEAD"));  // lead is not a house role
    bool tempoWarning = false, engineInfo = false;
    for (const auto& f : r.findings) {
        if (f.code != "genre.target_missed") continue;
        tempoWarning = tempoWarning || (f.target == "tempo" && f.severity == orch::FindingSeverity::Warning);
        engineInfo = engineInfo || (f.target == "engine:BASS" && f.severity == orch::FindingSeverity::Info);
    }
    QVERIFY(tempoWarning && engineInfo);  // core targets warn, advisory targets inform
    for (const auto& t : r.targets) {
        QVERIFY(!t.expected.empty());
        QVERIFY(t.status == "met" || t.status == "missed" || t.status == "unknown" || t.status == "excepted");
    }
}

void TestOrchGenre::metricTargets() {
    const auto p = projectFrom(kFixture);
    orch::GenreOptions o;
    o.profile = "house";
    const auto r = orch::analyseGenre(snap(p), o);
    QCOMPARE(r.metricStyle, std::string("house"));
    int metrics = 0;
    for (const auto& t : r.targets) {
        if (t.id.rfind("metric:", 0) != 0) continue;
        ++metrics;
        QVERIFY(t.advisory);
        if (t.status == "unknown") QVERIFY(t.actual == "unknown");
        for (int b : t.bars) QVERIFY(b >= 1 && b <= 8);
    }
    QVERIFY(metrics >= 5);
    o.profile = "bebop";  // jazz family: no metric style
    const auto j = orch::analyseGenre(snap(p), o);
    QVERIFY(j.metricStyle.empty());
    QVERIFY(std::none_of(j.targets.begin(), j.targets.end(), [](const orch::GenreTarget& t) { return t.id.rfind("metric:", 0) == 0; }));
}

void TestOrchGenre::unknownProfile() {
    orch::GenreOptions o;
    o.profile = "no_such_genre";
    QCOMPARE(orch::analyseGenre(snap(projectFrom(kFixture)), o).error, std::string("orch.genre.unknown_profile"));
}

void TestOrchGenre::harmonicRhythmUnknown() {
    auto p = projectFrom("MGL 1\nPPQ 96\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS\nTRACK LEAD { ENGINE contour_arch; ROLE lead; REGISTER C5..C6 }\n");
    p.score.chords.clear();
    orch::GenreOptions o;
    o.profile = "house";
    QCOMPARE(target(orch::analyseGenre(snap(p), o), "harmonic_rhythm")->status, std::string("unknown"));
    const auto r = orch::analyseGenre(snap(projectFrom(kFixture)), o);
    QCOMPARE(target(r, "harmonic_rhythm")->status, std::string("met"));  // one chord per bar, house expects 2 (0.5x..2x)
}

void TestOrchGenre::rankingAndSelection() {
    const auto prof = gen::findGenreProfile("house").value();
    auto song = gen::composeSong(gen::profileRequest(prof, 7));
    QVERIFY(song.ok());
    mgl::Project p;
    p.score = song.value();
    const auto ranking = orch::rankGenreProfiles(snap(p));
    QCOMPARE(ranking.size(), gen::genreProfiles().size());
    double houseScore = -1;
    for (const auto& m : ranking)
        if (m.profile == "house") houseScore = m.score;
    QVERIFY(std::abs(houseScore - ranking.front().score) < 1e-9);  // at the top score
    QVERIFY(std::abs(houseScore - 1.0) < 1e-9);
    for (std::size_t i = 1; i < ranking.size(); ++i) QVERIFY(ranking[i - 1].score >= ranking[i].score);
    const auto r = orch::analyseGenre(snap(p));
    QCOMPARE(r.selection, std::string("best_match"));
    QCOMPARE(r.profile, ranking.front().profile);
    QVERIFY(r.ranking.size() <= orch::kMaxGenreRanking);
}

void TestOrchGenre::intentSelection() {
    const auto p = projectFrom(kFixture);
    const auto r = orch::analyseGenre(snap(p, {constraint("g", orch::ConstraintKind::Genre, "funk", false)}));
    QCOMPARE(r.selection, std::string("intent"));
    QCOMPARE(r.profile, std::string("funk"));
    const auto r2 = orch::analyseGenre(snap(p, {constraint("g", orch::ConstraintKind::Genre, "some band name", false)}));
    QCOMPARE(r2.selection, std::string("best_match"));
    QVERIFY(find(r2, "genre.unknown_profile"));
}

void TestOrchGenre::intentException() {
    const auto p = projectFrom(kFixture);
    orch::GenreOptions o;
    o.profile = "house";
    const auto r = orch::analyseGenre(snap(p, {constraint("tempo_fixed", orch::ConstraintKind::Tempo, "100", true)}), o);
    const auto* t = target(r, "tempo");
    QCOMPARE(t->status, std::string("excepted"));
    QVERIFY(t->exception.find("tempo_fixed") != std::string::npos);
    QCOMPARE(r.exceptions.size(), std::size_t(1));
    QCOMPARE(r.exceptions.front().origin, std::string("intent"));
    QCOMPARE(r.exceptions.front().owner, std::string("user"));
    QCOMPARE(r.exceptions.front().target, std::string("tempo"));
    QVERIFY(!r.exceptions.front().reason.empty());
    const auto* f = find(r, "genre.exception");
    QVERIFY(f && f->severity == orch::FindingSeverity::Info && f->target == "tempo");
    // a soft constraint does not except anything
    const auto soft = orch::analyseGenre(snap(p, {constraint("tempo_pref", orch::ConstraintKind::Tempo, "100", false)}), o);
    QCOMPARE(target(soft, "tempo")->status, std::string("missed"));
}

void TestOrchGenre::requestException() {
    const auto p = projectFrom(kFixture);
    orch::GenreOptions o;
    o.profile = "house";
    o.exceptions = {{"engine:BASS", "the walking root-fifth line is intended", "user", "request"}, {"engine:NOPE", "no such track", "user", "request"}};
    const auto r = orch::analyseGenre(snap(p), o);
    QVERIFY(r.error.empty());
    QCOMPARE(target(r, "engine:BASS")->status, std::string("excepted"));
    QCOMPARE(target(r, "engine:BASS")->exception, std::string("the walking root-fifth line is intended"));
    QVERIFY(find(r, "genre.unused_exception"));
    QCOMPARE(r.exceptions.size(), std::size_t(1));
    o.exceptions = {{"tempo", "", "user", "request"}};
    QCOMPARE(orch::analyseGenre(snap(p), o).error, std::string("orch.genre.bad_exception"));
}

void TestOrchGenre::tempoCandidate() {
    auto st = makeState(projectFrom(kFixture));
    const auto s = st->current();
    orch::GenreRequest req;
    req.profile = "house";
    req.targets = {"tempo"};
    const auto res = orch::proposeGenre(*s, req);
    QVERIFY2(res.ok() && res.candidates.size() == 1, why(res).c_str());
    const auto& cand = res.candidates.front();
    QCOMPARE(cand.target, std::string("tempo"));
    QCOMPARE(cand.kind, orch::ChangeKind::PlanRevision);
    auto staged = st->stage(orch::genreProposal(*s, cand));
    QVERIFY2(staged.ok(), staged.error.message.c_str());
    auto c = st->approve({staged.pending->id, staged.pending->baseRevision, "user"});
    QVERIFY(c.ok());
    const auto& after = c.snapshot->project.score;
    for (const auto& tc : after.timeMap.tempos()) QVERIFY(std::abs(tc.bpm() - 118.0) < 0.01);
    for (const auto& t : s->project.score.tracks) QVERIFY(keys(t) == keys(*track(after, t.name)));  // every note unchanged
    orch::GenreOptions o;
    o.profile = "house";
    QCOMPARE(target(orch::analyseGenre(*c.snapshot, o), "tempo")->status, std::string("met"));
}

void TestOrchGenre::engineCandidates() {
    auto st = makeState(projectFrom(kFixture));
    const auto s = st->current();
    orch::GenreRequest req;
    req.profile = "house";
    req.targets = {"engines"};
    const auto res = orch::proposeGenre(*s, req);
    QVERIFY2(res.ok() && res.candidates.size() == 2, why(res).c_str());
    for (const auto& cand : res.candidates) {
        QCOMPARE(cand.kind, orch::ChangeKind::Transaction);
        mgl::Project copy = s->project;
        auto rec = mgl::applyTransaction(copy, cand.transaction);
        QVERIFY2(rec.ok, describe(rec.diagnostics).c_str());
        for (const auto& t : copy.plan.tracks)
            if (t.name == cand.track) QCOMPARE(*t.engine, cand.strategy);
        for (const auto& t : s->project.score.tracks)
            if (t.name != cand.track) QVERIFY(keys(t) == keys(*track(copy.score, t.name)));
        QVERIFY(keys(*track(s->project.score, cand.track)) != keys(*track(copy.score, cand.track)));
    }
    QCOMPARE(res.candidates.front().track == "BASS" || res.candidates.front().track == "DRUMS", true);
}

void TestOrchGenre::exceptionsHonoured() {
    auto st = makeState(projectFrom(kFixture), {constraint("tempo_fixed", orch::ConstraintKind::Tempo, "100", true)});
    orch::GenreRequest req;
    req.profile = "house";
    req.exceptions = {{"engine:BASS", "keep the planned bass", "user", "request"}};
    const auto res = orch::proposeGenre(*st->current(), req);
    QVERIFY2(res.ok(), why(res).c_str());
    for (const auto& c : res.candidates) {
        QVERIFY(c.target != "tempo");
        QVERIFY(c.track != "BASS");
    }
    QVERIFY(droppedMentions(res, "tempo: excepted"));
    QVERIFY(droppedMentions(res, "engine:BASS: excepted"));
    QCOMPARE(res.candidates.size(), std::size_t(1));
    QVERIFY(!res.candidates.front().honoredExceptions.empty());
}

void TestOrchGenre::outOfScope() {
    auto st = makeState(projectFrom(kFixture));
    orch::GenreRequest req;
    req.profile = "house";
    const auto res = orch::proposeGenre(*st->current(), req);
    QVERIFY2(res.ok(), why(res).c_str());
    QVERIFY(droppedMentions(res, "key_mode"));
    QVERIFY(droppedMentions(res, "role:pad"));
    QCOMPARE(res.candidates.size(), std::size_t(3));  // tempo + BASS + DRUMS
}

void TestOrchGenre::badRequests() {
    auto st = makeState(projectFrom(kFixture));
    const auto s = st->current();
    auto code = [&](orch::GenreRequest r) { return orch::proposeGenre(*s, r).error.code; };
    orch::GenreRequest ok;
    ok.profile = "house";
    auto r = ok;
    r.profile = "nope";
    QCOMPARE(code(r), std::string("orch.genre.bad_request"));
    r = ok;
    r.targets = {"key"};
    QCOMPARE(code(r), std::string("orch.genre.bad_request"));
    r = ok;
    r.candidates = 0;
    QCOMPARE(code(r), std::string("orch.genre.bad_request"));
    r.candidates = 9;
    QCOMPARE(code(r), std::string("orch.genre.bad_request"));
    r = ok;
    r.exceptions = {{"tempo", "", "user", "request"}};
    QCOMPARE(code(r), std::string("orch.genre.bad_request"));
    r = ok;
    r.exceptions = {{"engine:NOPE", "x", "user", "request"}};
    QCOMPARE(code(r), std::string("orch.genre.bad_request"));
    // nothing to adapt: the house tempo is excepted and only tempo is requested
    auto ex = makeState(projectFrom(kFixture), {constraint("tempo_fixed", orch::ConstraintKind::Tempo, "100", true)});
    orch::GenreRequest t;
    t.profile = "house";
    t.targets = {"tempo"};
    QCOMPARE(orch::proposeGenre(*ex->current(), t).error.code, std::string("orch.genre.infeasible"));
}

void TestOrchGenre::artistReferences() {
    for (const char* s : {"In The Style Of a famous band", "it sounds like that record", "please imitate the singer", "a cover of that hit", "like the song on the radio"})
        QVERIFY2(orch::artistReference(s).has_value(), s);
    for (const char* s : {"warm, driving, four on the floor", "minor key with long pads", ""}) QVERIFY2(!orch::artistReference(s).has_value(), s);
}

void TestOrchGenre::artistHintRefused() {
    const auto p = projectFrom(kFixture);
    orch::GenreOptions o;
    o.profile = "house";
    o.styleHint = "in the style of a named producer";
    QCOMPARE(orch::analyseGenre(snap(p), o).error, std::string("orch.genre.artist_reference"));
    auto st = makeState(p);
    orch::GenreRequest req;
    req.profile = "house";
    req.styleHint = "make it sound like the band's last single";
    QCOMPARE(orch::proposeGenre(*st->current(), req).error.code, std::string("orch.genre.artist_reference"));
}

void TestOrchGenre::lockedTrackSkipped() {
    auto st = makeState(projectFrom(kFixture));
    orch::LockEdit e;
    e.target = orch::LockTarget::Track;
    e.name = "BASS";
    approveLock(*st, e);
    const StableId leadNote = track(st->current()->project.score, "LEAD")->notes.front().id;
    orch::LockEdit n;
    n.target = orch::LockTarget::Note;
    n.noteId = leadNote;
    approveLock(*st, n);
    const auto s = st->current();
    orch::GenreRequest req;
    req.profile = "house";
    const auto res = orch::proposeGenre(*s, req);
    QVERIFY2(res.ok(), why(res).c_str());
    for (const auto& c : res.candidates) QVERIFY(c.track != "BASS");
    QVERIFY(droppedMentions(res, "engine:BASS: track 'BASS' is locked"));
    for (const auto& c : res.candidates) {
        mgl::Project copy = s->project;
        if (c.kind == orch::ChangeKind::Transaction) QVERIFY(mgl::applyTransaction(copy, c.transaction).ok);
        auto staged = st->stage(orch::genreProposal(*s, c));
        QVERIFY2(staged.ok(), staged.error.message.c_str());
        QVERIFY(st->reject(staged.pending->id).ok());
    }
    // approve one and check the locked note and track survive
    auto staged = st->stage(orch::genreProposal(*s, res.candidates.front()));
    QVERIFY(staged.ok());
    auto c = st->approve({staged.pending->id, staged.pending->baseRevision, "user"});
    QVERIFY(c.ok());
    QVERIFY(orch::lockViolations(s->project.score, c.snapshot->project.score).empty());
    const auto& notes = track(c.snapshot->project.score, "LEAD")->notes;
    QVERIFY(std::any_of(notes.begin(), notes.end(), [&](const Note& x) { return x.id == leadNote && x.locked; }));
}

void TestOrchGenre::proposalThroughState() {
    auto st = makeState(projectFrom(kFixture));
    const auto before = st->current();
    orch::GenreRequest req;
    req.profile = "house";
    req.targets = {"engines"};
    req.candidates = 1;
    const auto res = orch::proposeGenre(*before, req);
    QVERIFY2(res.ok() && res.candidates.size() == 1, why(res).c_str());
    const auto prop = orch::genreProposal(*before, res.candidates.front());
    QCOMPARE(prop.author, std::string("genre_specialist"));
    QVERIFY(!prop.rationale.empty());
    QVERIFY(!orch::artistReference(prop.rationale).has_value());
    auto s = st->stage(prop);
    QVERIFY(s.ok());
    QCOMPARE(st->current().get(), before.get());
    auto c = st->approve({s.pending->id, s.pending->baseRevision, "user"});
    QVERIFY(c.ok());
    mgl::Project copy = before->project;
    QVERIFY(mgl::applyTransaction(copy, res.candidates.front().transaction).ok);
    for (const auto& t : copy.score.tracks) QVERIFY(keys(t) == keys(*track(c.snapshot->project.score, t.name)));
}

void TestOrchGenre::providerCommentary() {
    auto st = makeState(projectFrom(kFixture));
    orch::GenreOptions o;
    o.profile = "house";
    const auto offline = orch::analyseGenre(*st->current(), o);
    {
        ai::ScriptedModelProvider mock("scripted-genre", mockCaps(), {okText(R"({"commentary":"The tempo sits below the house range."})")});
        orch::RoleContext ctx;
        ctx.provider = &mock;
        const auto r = orch::analyseGenre(*st->current(), o, ctx);
        QCOMPARE(r.commentary, std::string("The tempo sits below the house range."));
        QCOMPARE(r.provenance.source, orch::ProvenanceSource::Mock);
        QVERIFY(r.provenance.label().find("not a real model") != std::string::npos);
        QVERIFY(!orch::promptMinimizationViolation(mock.lastRequest(), ctx.budget).has_value());
        QCOMPARE(r.targets.size(), offline.targets.size());
    }
    {
        ai::ScriptedModelProvider mock("scripted-genre", mockCaps(), {okText(R"({"commentary":"Make it sound like a famous band."})")});
        orch::RoleContext ctx;
        ctx.provider = &mock;
        const auto r = orch::analyseGenre(*st->current(), o, ctx);
        QVERIFY(r.commentary.empty());
        QCOMPARE(r.provenance.source, orch::ProvenanceSource::Offline);
    }
    QCOMPARE(orch::genreReviewToJson(offline).dump(), orch::genreReviewToJson(orch::analyseGenre(*st->current(), o)).dump());
}

MG_QTEST_GUILESS_MAIN(test_orch_genre, TestOrchGenre)
#include "test_orch_genre.moc"
