// MG-206 harmony specialist: review linked to bars/tracks, FR-002 voicing rule, lock-respecting progression
// candidates evaluated by dry runs, proposals through the MG-202 state, modulation plan revisions, provider commentary.
// Fixture: tests/fixtures/orchestration/harmony_project.mgl (original). Oracles are independent of the specialist:
// bars from start ticks (PPQ 96, 4/4 = 384 ticks), chord tones from theory::parseChordSymbol, note-by-note lock checks.
#include "mg_test_main.h"
#include <QtTest>

#include <QFile>

#include <algorithm>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/ai/provider.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/harmony.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/orchestration/harmony_specialist.h"
#include "midigenesis/orchestration/role.h"
#include "midigenesis/orchestration/state.h"
#include "midigenesis/theory/theory.h"

using namespace mg;
namespace mgl = mg::mgl;
namespace orch = mg::orch;

namespace {
std::string readFile(const QString& path) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return {};
    std::string s = f.readAll().toStdString();
    s.erase(std::remove(s.begin(), s.end(), '\r'), s.end());
    return s;
}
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
mgl::Project fixtureProject() { return projectFrom(readFile(QStringLiteral(MG_FIXTURE_DIR) + "/orchestration/harmony_project.mgl")); }
std::unique_ptr<orch::CompositionState> makeState(mgl::Project p = fixtureProject()) {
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
int barOf(Tick t) { return static_cast<int>(t / 384) + 1; }
const Track* track(const Composition& c, const std::string& name) {
    for (const auto& t : c.tracks)
        if (t.name == name) return &t;
    return nullptr;
}
// Independent voicing oracle (FR-002), written from the spec text.
bool oracleValid(const std::vector<int>& pitches, const std::string& symbol) {
    auto ch = theory::parseChordSymbol(symbol);
    if (!ch.ok()) return false;
    const auto pcs = ch.value().pitchClasses();
    std::set<int> seen;
    for (int p : pitches) {
        if (std::find(pcs.begin(), pcs.end(), p % 12) == pcs.end()) return false;
        seen.insert(p % 12);
    }
    if (pitches.size() < std::min<std::size_t>(3, pcs.size())) return false;
    if (!seen.count(ch.value().root)) return false;
    for (std::size_t i = 2; i < pitches.size(); ++i)
        if (pitches[i] - pitches[i - 1] > 12) return false;
    return true;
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
std::vector<std::vector<std::string>> planBars(const mgl::Document& d, const std::string& name) {
    for (const auto& h : d.harmonies)
        if (h.name == name) return mgl::expandHarmonyBars(h);
    return {};
}
}  // namespace

class TestOrchHarmony : public QObject {
    Q_OBJECT
private slots:
    void roleProfile();
    void reviewLinksEveryChord();
    void voicingRuleOracle();
    void invalidVoicingReported();
    void harmonicRhythmRates();
    void candidatesKeepLockedBars();
    void candidatesDeterministicDistinct();
    void twoChordsPerBar();
    void voiceLeadingCandidatesValid();
    void badRequests();
    void proposalThroughState();
    void lockedTrackNotRegenerated();
    void lockedNotesSurvive();
    void modulationThroughState();
    void modulationSkipsLockedBars();
    void modulationBadBars();
    void providerCommentary();
    void candidatesEndOnTonic();
    void keptBarsHaveOwnReasons();
    void modulationPivotChord();
};

void TestOrchHarmony::roleProfile() {
    const auto* p = orch::findRoleProfile("harmony_specialist");
    QVERIFY(p);
    QVERIFY(p->proposesChanges);
}

void TestOrchHarmony::reviewLinksEveryChord() {
    auto st = makeState();
    const auto snap = st->current();
    const auto& c = snap->project.score;
    const auto r = orch::reviewHarmonyPlan(*snap);
    QCOMPARE(r.chords.size(), c.chords.size());
    QCOMPARE(c.chords.size(), std::size_t(8));
    for (const auto& h : r.chords) {
        QCOMPARE(h.bar, barOf(c.chords[h.index].start));
        QCOMPARE(h.chord, c.chords[h.index].symbol);
        QCOMPARE(h.section, std::string(h.bar <= 4 ? "A" : "B"));
        QCOMPARE(h.key, std::string("G major"));
        QVERIFY(!h.locked);
    }
    QVERIFY(r.voicingsChecked > 0);
    std::set<std::string> tracks;
    for (const auto& v : r.voicings) {
        QVERIFY(v.chordIndex < c.chords.size());
        QCOMPARE(v.bar, barOf(c.chords[v.chordIndex].start));
        QCOMPARE(v.chord, c.chords[v.chordIndex].symbol);
        QVERIFY(v.track == "CHORDS" || v.track == "PADS");
        QVERIFY(v.track != "BASS");
        if (v.checked && v.track == "CHORDS") {
            QVERIFY2(v.valid, v.problem.c_str());
            QVERIFY(oracleValid(v.pitches, v.chord));
        }
        if (v.checked) QCOMPARE(v.valid, oracleValid(v.pitches, v.chord) && v.problem.find("register") == std::string::npos);
        tracks.insert(v.track);
    }
    QVERIFY(tracks.count("CHORDS"));
    for (const auto& f : r.findings) {
        QVERIFY(f.chordIndex < c.chords.size() || f.code == "harmony.rhythm_fast" || f.code == "harmony.rhythm_slow");
        QVERIFY(f.explanation.find(std::to_string(f.bar)) != std::string::npos);
    }
    QCOMPARE(r.rhythm.size(), std::size_t(2));
    for (const auto& h : r.rhythm) QCOMPARE(h.changes, 4);
    QCOMPARE(r.provenance.source, orch::ProvenanceSource::Offline);
}

void TestOrchHarmony::voicingRuleOracle() {
    const std::vector<int> cmaj = {0, 4, 7};
    QVERIFY(orch::voicingProblem({48, 52, 55, 60}, 0, cmaj).empty());
    QVERIFY(orch::voicingProblem({52, 55, 64}, 0, cmaj).rfind("missing_root", 0) == 0);
    QVERIFY(orch::voicingProblem({48, 52, 55, 62}, 0, cmaj).rfind("non_chord_tone", 0) == 0);
    QVERIFY(orch::voicingProblem({48, 52, 67}, 0, cmaj).rfind("spacing", 0) == 0);
    QVERIFY(orch::voicingProblem({36, 52, 55}, 0, cmaj).empty());  // the bass may sit far below
    QVERIFY(orch::voicingProblem({48, 52}, 0, cmaj).rfind("too_few_notes", 0) == 0);
    QVERIFY(orch::voicingProblem({48, 52, 55}, 0, cmaj, 50, 80).rfind("register", 0) == 0);
    QVERIFY(orch::voicingProblem({48, 55}, 0, {0, 7}).empty());  // a two-tone chord needs two notes
}

void TestOrchHarmony::invalidVoicingReported() {
    auto p = fixtureProject();
    // plant a non-chord tone (C#) in the CHORDS voicing of the first chord (G)
    for (auto& t : p.score.tracks)
        if (t.name == "CHORDS")
            for (auto& n : t.notes)
                if (n.start == 0) {
                    n.pitch = (n.pitch / 12) * 12 + 1;
                    break;
                }
    auto st = makeState(p);
    const auto r = orch::reviewHarmonyPlan(*st->current());
    const auto it = std::find_if(r.findings.begin(), r.findings.end(), [](const orch::HarmonyFinding& f) { return f.code == "harmony.voicing_invalid" && f.track == "CHORDS"; });
    QVERIFY(it != r.findings.end());
    QCOMPARE(it->bar, 1);
    QCOMPARE(it->chord, std::string("G"));
    QCOMPARE(it->severity, orch::FindingSeverity::Warning);
    QVERIFY2(it->explanation.find("non_chord_tone") != std::string::npos, it->explanation.c_str());
    QVERIFY(r.voicingsValid < r.voicingsChecked);
}

void TestOrchHarmony::harmonicRhythmRates() {
    const auto p = projectFrom("MGL 1\nPPQ 96\nKEY C_MAJOR\nSECTION FAST 2 BARS { HARMONY busy }\nSECTION SLOW 8 BARS { HARMONY calm }\n"
                               "HARMONY busy { C F G | Am Dm G }\nHARMONY calm { C | C | C | C | C | C | C | C }\n"
                               "TRACK PADS { ENGINE pad_voice_led; ROLE pad }\n");
    auto st = makeState(p);
    const auto r = orch::reviewHarmonyPlan(*st->current());
    auto has = [&](const std::string& code, const std::string& section) {
        return std::any_of(r.findings.begin(), r.findings.end(), [&](const orch::HarmonyFinding& f) { return f.code == code && f.section == section; });
    };
    QVERIFY(has("harmony.rhythm_fast", "FAST"));
    QVERIFY(has("harmony.rhythm_slow", "SLOW"));
    QVERIFY(!has("harmony.rhythm_fast", "SLOW"));
    for (const auto& h : r.rhythm)
        if (h.section == "FAST") QCOMPARE(h.changesPerBar, 3.0);
}

void TestOrchHarmony::candidatesKeepLockedBars() {
    auto st = makeState();
    orch::LockEdit e;
    e.target = orch::LockTarget::Chord;
    e.chordIndex = 1;  // Em, bar 2
    approveLock(*st, e);
    const auto snap = st->current();
    orch::HarmonyRequest req;
    req.candidates = 4;
    const auto res = orch::planProgressions(*snap, req);
    QVERIFY2(res.ok(), res.error.message.c_str());
    QVERIFY(!res.candidates.empty());
    const auto before = planBars(snap->project.plan, "main");
    for (const auto& cand : res.candidates) {
        QCOMPARE(cand.bars.size(), before.size());
        QCOMPARE(cand.bars[1], before[1]);
        QVERIFY(std::find(cand.keptBars.begin(), cand.keptBars.end(), 2) != cand.keptBars.end());
        QVERIFY(std::find(cand.changedBars.begin(), cand.changedBars.end(), 2) == cand.changedBars.end());
        QVERIFY(!cand.changedBars.empty());
        for (const auto& op : cand.transaction.ops) QVERIFY(!(op.kind == mgl::TxOpKind::ReviseChord && op.bar == 2));
        // independent dry run on a private copy: the locked chord survives
        mgl::Project copy = snap->project;
        auto rec = mgl::applyTransaction(copy, cand.transaction);
        QVERIFY2(rec.ok, describe(rec.diagnostics).c_str());
        QVERIFY(orch::lockViolations(snap->project.score, copy.score).empty());
    }
    QCOMPARE(st->current().get(), snap.get());  // the shared state is untouched
}

void TestOrchHarmony::candidatesDeterministicDistinct() {
    auto st = makeState();
    orch::HarmonyRequest req;
    req.candidates = 8;
    const auto a = orch::planProgressions(*st->current(), req);
    const auto b = orch::planProgressions(*st->current(), req);
    QVERIFY(a.ok());
    QVERIFY(a.candidates.size() >= 2 && a.candidates.size() <= 8);
    QCOMPARE(a.candidates.size(), b.candidates.size());
    std::set<std::vector<std::vector<std::string>>> distinct;
    for (std::size_t i = 0; i < a.candidates.size(); ++i) {
        QCOMPARE(a.candidates[i].bars, b.candidates[i].bars);
        QCOMPARE(a.candidates[i].id, b.candidates[i].id);
        QVERIFY(a.candidates[i].strategy.rfind("hp_", 0) == 0);
        QVERIFY(distinct.insert(a.candidates[i].bars).second);
        if (i > 0) {
            const auto& p = a.candidates[i - 1];
            const auto& q = a.candidates[i];
            const bool pv = p.voicingsValid == p.voicingsChecked, qv = q.voicingsValid == q.voicingsChecked;
            QVERIFY(pv >= qv);
            if (pv == qv) QVERIFY(p.score >= q.score);
        }
    }
}

void TestOrchHarmony::twoChordsPerBar() {
    auto st = makeState();
    orch::HarmonyRequest req;
    req.chordsPerBar = 2;
    req.candidates = 2;
    const auto res = orch::planProgressions(*st->current(), req);
    QVERIFY2(res.ok(), res.error.message.c_str());
    QVERIFY(!res.candidates.empty());
    for (const auto& cand : res.candidates)
        for (int b : cand.changedBars) QCOMPARE(cand.bars[static_cast<std::size_t>(b - 1)].size(), std::size_t(2));
    auto s = st->stage(orch::harmonyProposal(*st->current(), res.candidates.front()));
    QVERIFY2(s.ok(), (s.error.code + " " + s.error.message + "\n" + describe(s.error.diagnostics)).c_str());
    auto c = st->approve({s.pending->id, s.pending->baseRevision, "user"});
    QVERIFY(c.ok());
    QVERIFY(c.snapshot->project.score.chords.size() > 8);
}

void TestOrchHarmony::voiceLeadingCandidatesValid() {
    auto st = makeState();
    orch::HarmonyRequest req;
    req.candidates = 4;
    req.engine = "vl_shortest_path";
    const auto res = orch::planProgressions(*st->current(), req);
    QVERIFY(res.ok());
    QVERIFY(!res.candidates.empty());
    for (const auto& cand : res.candidates) {
        QVERIFY(cand.voicingsChecked > 0);
        QCOMPARE(cand.voicingsValid, cand.voicingsChecked);
        QVERIFY(!cand.regenerated.empty());
    }
}

void TestOrchHarmony::badRequests() {
    auto st = makeState();
    const auto snap = st->current();
    auto code = [&](orch::HarmonyRequest r) { return orch::planProgressions(*snap, r).error.code; };
    orch::HarmonyRequest r;
    r.harmony = "nope";
    QCOMPARE(code(r), std::string("orch.harmony.bad_request"));
    r = {};
    r.candidates = 0;
    QCOMPARE(code(r), std::string("orch.harmony.bad_request"));
    r.candidates = 9;
    QCOMPARE(code(r), std::string("orch.harmony.bad_request"));
    r = {};
    r.chordsPerBar = 3;
    QCOMPARE(code(r), std::string("orch.harmony.bad_request"));
    r = {};
    r.engine = "drums_rock";
    QCOMPARE(code(r), std::string("orch.harmony.bad_request"));
    r.engine = "no_such_engine";
    QCOMPARE(code(r), std::string("orch.harmony.bad_request"));
    QVERIFY(orch::planProgressions(*snap, {}).candidates.size() <= 4);
    // every bar locked
    auto locked = makeState();
    for (std::size_t i = 0; i < 4; ++i) {
        orch::LockEdit e;
        e.target = orch::LockTarget::Chord;
        e.chordIndex = i;
        approveLock(*locked, e);
    }
    const auto all = orch::planProgressions(*locked->current(), {});
    QCOMPARE(all.error.code, std::string("orch.harmony.all_locked"));
    QVERIFY(all.candidates.empty());
    // a plan without harmony
    auto bare = makeState(projectFrom("MGL 1\nPPQ 96\nKEY C_MAJOR\nSECTION A 2 BARS\nTRACK PADS { ENGINE pad_voice_led; ROLE pad }\n"));
    QCOMPARE(orch::planProgressions(*bare->current(), {}).error.code, std::string("orch.harmony.no_harmony"));
}

void TestOrchHarmony::proposalThroughState() {
    auto st = makeState();
    orch::LockEdit e;
    e.target = orch::LockTarget::Chord;
    e.chordIndex = 1;
    approveLock(*st, e);
    const auto before = st->current();
    const auto lockedChord = before->project.score.chords[1];
    orch::HarmonyRequest req;
    req.engine = "vl_shortest_path";
    const auto res = orch::planProgressions(*before, req);
    QVERIFY(res.ok() && !res.candidates.empty());
    const auto& cand = res.candidates.front();
    const auto prop = orch::harmonyProposal(*before, cand);
    QCOMPARE(prop.author, std::string("harmony_specialist"));
    QCOMPARE(prop.kind, orch::ChangeKind::Transaction);
    QVERIFY(!prop.rationale.empty());
    auto s = st->stage(prop);
    QVERIFY2(s.ok(), (s.error.code + " " + s.error.message + "\n" + describe(s.error.diagnostics)).c_str());
    QCOMPARE(st->current().get(), before.get());
    auto c = st->approve({s.pending->id, s.pending->baseRevision, "user"});
    QVERIFY(c.ok());
    const auto& after = c.snapshot->project;
    QCOMPARE(planBars(after.plan, "main"), cand.bars);
    QVERIFY(std::find(after.score.chords.begin(), after.score.chords.end(), lockedChord) != after.score.chords.end());
    QVERIFY(orch::lockViolations(before->project.score, after.score).empty());
    const auto r = orch::reviewHarmonyPlan(*c.snapshot);
    int checked = 0;
    for (const auto& v : r.voicings)
        if (v.track == "CHORDS" && v.checked) {
            ++checked;
            QVERIFY2(oracleValid(v.pitches, v.chord), (v.chord + " " + v.problem).c_str());
        }
    QVERIFY(checked >= 8);
}

void TestOrchHarmony::lockedTrackNotRegenerated() {
    auto st = makeState();
    orch::LockEdit e;
    e.target = orch::LockTarget::Track;
    e.name = "PADS";
    approveLock(*st, e);
    const auto before = st->current();
    const auto res = orch::planProgressions(*before, {});
    QVERIFY(res.ok() && !res.candidates.empty());
    for (const auto& cand : res.candidates) {
        for (const auto& op : cand.transaction.ops) QVERIFY(op.track != "PADS");
        QVERIFY(cand.rationale.find("PADS") != std::string::npos);  // the rationale says it is left out
    }
    auto s = st->stage(orch::harmonyProposal(*before, res.candidates.front()));
    QVERIFY2(s.ok(), (s.error.code + " " + s.error.message).c_str());
    auto c = st->approve({s.pending->id, s.pending->baseRevision, "user"});
    QVERIFY(c.ok());
    QVERIFY(*track(c.snapshot->project.score, "PADS") == *track(before->project.score, "PADS"));
}

void TestOrchHarmony::lockedNotesSurvive() {
    auto st = makeState();
    const Track* chords = track(st->current()->project.score, "CHORDS");
    QVERIFY(chords && !chords->notes.empty());
    std::vector<Note> lockedNotes;
    for (const auto& n : chords->notes)
        if (n.start == 0) {
            orch::LockEdit e;
            e.target = orch::LockTarget::Note;
            e.noteId = n.id;
            approveLock(*st, e);
        }
    for (const auto& n : track(st->current()->project.score, "CHORDS")->notes)
        if (n.locked) lockedNotes.push_back(n);
    QVERIFY(!lockedNotes.empty());
    const auto before = st->current();
    const auto res = orch::planProgressions(*before, {});
    QVERIFY(res.ok() && !res.candidates.empty());
    auto s = st->stage(orch::harmonyProposal(*before, res.candidates.front()));
    QVERIFY2(s.ok(), (s.error.code + " " + s.error.message).c_str());
    auto c = st->approve({s.pending->id, s.pending->baseRevision, "user"});
    QVERIFY(c.ok());
    const auto& after = track(c.snapshot->project.score, "CHORDS")->notes;
    for (const auto& n : lockedNotes) QVERIFY(std::find(after.begin(), after.end(), n) != after.end());
}

void TestOrchHarmony::modulationThroughState() {
    auto st = makeState();
    orch::ModulationRequest m;
    m.target = KeySignature{2, "major"};
    m.bar = 3;
    m.voicing = "open";
    const auto res = orch::modulationProposal(*st->current(), m);
    QVERIFY2(res.ok(), res.error.message.c_str());
    QVERIFY(res.proposal.has_value());
    QCOMPARE(res.proposal->author, std::string("harmony_specialist"));
    QCOMPARE(res.proposal->kind, orch::ChangeKind::PlanRevision);
    QVERIFY(!res.method.empty());
    auto s = st->stage(*res.proposal);
    QVERIFY2(s.ok(), (s.error.code + " " + s.error.message + "\n" + describe(s.error.diagnostics)).c_str());
    auto c = st->approve({s.pending->id, s.pending->baseRevision, "user"});
    QVERIFY(c.ok());
    const auto& h = c.snapshot->project.plan.harmonies.front();
    QCOMPARE(h.modulations.size(), std::size_t(1));
    QCOMPARE(h.modulations.front().bar, 3);
    QCOMPARE(h.modulations.front().tonic, std::string("D"));
    QCOMPARE(h.voicing.value_or(""), std::string("open"));
    const auto r = orch::reviewHarmonyPlan(*c.snapshot);
    QVERIFY(std::find(r.keyChanges.begin(), r.keyChanges.end(), std::string("D major@3")) != r.keyChanges.end());
    const auto bars = planBars(c.snapshot->project.plan, "main");
    QCOMPARE(bars[2], std::vector<std::string>{"A"});  // V of D major at the boundary
    QCOMPARE(bars[3], std::vector<std::string>{"D"});  // I of D major
}

void TestOrchHarmony::modulationSkipsLockedBars() {
    auto st = makeState();
    orch::LockEdit e;
    e.target = orch::LockTarget::Chord;
    e.chordIndex = 2;  // C, harmony bar 3
    approveLock(*st, e);
    orch::ModulationRequest m;
    m.target = KeySignature{2, "major"};
    m.bar = 3;
    const auto res = orch::modulationProposal(*st->current(), m);
    QVERIFY(res.ok());
    QVERIFY(std::find(res.keptBars.begin(), res.keptBars.end(), 3) != res.keptBars.end());
    QVERIFY(res.proposal->rationale.find("bar 3") != std::string::npos);
    const auto bars = planBars(*res.proposal->plan, "main");
    QCOMPARE(bars[2], std::vector<std::string>{"C"});
}

void TestOrchHarmony::modulationBadBars() {
    auto st = makeState();
    orch::ModulationRequest m;
    m.target = KeySignature{2, "major"};
    m.bar = 1;
    QCOMPARE(orch::modulationProposal(*st->current(), m).error.code, std::string("orch.harmony.bad_request"));
    m.bar = 5;
    QCOMPARE(orch::modulationProposal(*st->current(), m).error.code, std::string("orch.harmony.bad_request"));
    m.bar = 3;
    m.voicing = "cluster";
    QCOMPARE(orch::modulationProposal(*st->current(), m).error.code, std::string("orch.harmony.bad_request"));
}

void TestOrchHarmony::providerCommentary() {
    auto st = makeState();
    const auto offline = orch::reviewHarmonyPlan(*st->current());
    {
        ai::ScriptedModelProvider mock("scripted-harmony", mockCaps(), {okText(R"({"commentary":"Smooth upper voices; the pad doubles the chord tones."})")});
        orch::RoleContext ctx;
        ctx.provider = &mock;
        const auto r = orch::reviewHarmonyPlan(*st->current(), {}, ctx);
        QCOMPARE(mock.calls(), 1);
        QCOMPARE(r.commentary, std::string("Smooth upper voices; the pad doubles the chord tones."));
        QCOMPARE(r.provenance.source, orch::ProvenanceSource::Mock);
        QVERIFY(r.provenance.label().find("not a real model") != std::string::npos);
        QVERIFY(!orch::promptMinimizationViolation(mock.lastRequest(), ctx.budget).has_value());
        QCOMPARE(r.findings.size(), offline.findings.size());
        QCOMPARE(r.voicingsChecked, offline.voicingsChecked);
    }
    for (const char* bad : {"not json", R"({"commentary":"sounds like a famous band"})"}) {
        ai::ScriptedModelProvider mock("scripted-harmony", mockCaps(), {okText(bad)});
        orch::RoleContext ctx;
        ctx.provider = &mock;
        const auto r = orch::reviewHarmonyPlan(*st->current(), {}, ctx);
        QVERIFY(r.commentary.empty());
        QCOMPARE(r.provenance.source, orch::ProvenanceSource::Offline);
        QVERIFY(!r.provenance.fallbackReason.empty());
    }
    QCOMPARE(orch::harmonyReviewToJson(offline).dump(), orch::harmonyReviewToJson(orch::reviewHarmonyPlan(*st->current())).dump());
}

// MG-3073: tonic ending of candidates, kept bars with their own reasons, and the pivot chord of a modulation.
namespace {
bool revisesBar(const orch::HarmonyCandidate& cand, int bar) {
    for (const auto& op : cand.transaction.ops)
        if (op.kind == mgl::TxOpKind::ReviseChord && op.bar == bar) return true;
    return false;
}
bool has(const std::vector<int>& v, int x) { return std::find(v.begin(), v.end(), x) != v.end(); }
std::set<int> scalePcs(int tonic, const std::string& scale) {
    std::set<int> out;
    auto sc = theory::findScale(scale);
    if (!sc.ok()) return out;
    for (int i : sc.value().intervals) out.insert((tonic + i) % 12);
    return out;
}
}  // namespace

void TestOrchHarmony::candidatesEndOnTonic() {
    {
        auto st = makeState();
        orch::HarmonyRequest req;
        req.candidates = 8;
        const auto res = orch::planProgressions(*st->current(), req);
        QVERIFY2(res.ok(), res.error.message.c_str());
        QVERIFY(!res.candidates.empty());
        for (const auto& cand : res.candidates) {
            const std::string last = cand.bars.back().back();
            auto ch = theory::parseChordSymbol(last);
            QVERIFY2(ch.ok(), last.c_str());
            QCOMPARE(ch.value().root, 7);  // G, the tonic of G major
            QCOMPARE(last, std::string("G"));
            QVERIFY(cand.tonicEnding);
        }
    }
    {
        auto st = makeState();
        orch::LockEdit e;
        e.target = orch::LockTarget::Chord;
        e.chordIndex = 3;  // D, the last bar
        approveLock(*st, e);
        orch::HarmonyRequest req;
        req.candidates = 8;
        const auto res = orch::planProgressions(*st->current(), req);
        QVERIFY2(res.ok(), res.error.message.c_str());
        QVERIFY(!res.candidates.empty());
        for (const auto& cand : res.candidates) {
            QCOMPARE(cand.bars.back(), std::vector<std::string>{"D"});
            QVERIFY(has(cand.keptBars, 4));
            QVERIFY(!revisesBar(cand, 4));
            QVERIFY(!cand.tonicEnding);
        }
    }
}

void TestOrchHarmony::keptBarsHaveOwnReasons() {
    const std::string text =
        "MGL 1\nCOMPOSITION \"Kept bars\"\nPPQ 96\nTEMPO 92\nKEY G_MAJOR\nMETER 4/4\nSECTION A 8 BARS\n"
        "HARMONY main { G | [ Em | C ] x2 | Am | C | D ; LOCK BAR 6 }\n"
        "TRACK CHORDS { ENGINE vl_shortest_path; ROLE chords; CHANNEL 2; PROGRAM 0 }\n"
        "TRACK PADS { ENGINE pad_voice_led; ROLE pad; CHANNEL 3; PROGRAM 89 }\n"
        "TRACK BASS { ENGINE bass_root_fifth; ROLE bass; REGISTER E1..G2 }\n";
    orch::HarmonyRequest req;
    req.candidates = 8;
    {
        // plan lock and repeat group only: bar 7 is free
        auto st = makeState(projectFrom(text));
        const auto res = orch::planProgressions(*st->current(), req);
        QVERIFY2(res.ok(), res.error.message.c_str());
        QVERIFY(!res.candidates.empty());
        for (const auto& cand : res.candidates) {
            for (int b : {2, 3, 4, 5, 6}) QVERIFY2(has(cand.keptBars, b), (std::to_string(b) + ": " + cand.rationale).c_str());
            QVERIFY(!has(cand.keptBars, 7));
            QVERIFY(cand.rationale.find("bar 7 kept") == std::string::npos);
        }
    }
    auto st = makeState(projectFrom(text));
    QCOMPARE(st->current()->project.score.chords[6].symbol, std::string("C"));  // bar 7
    orch::LockEdit e;
    e.target = orch::LockTarget::Chord;
    e.chordIndex = 6;
    approveLock(*st, e);
    const auto snap = st->current();
    const auto before = planBars(snap->project.plan, "main");
    QCOMPARE(before.size(), std::size_t(8));
    const auto res = orch::planProgressions(*snap, req);
    QVERIFY2(res.ok(), res.error.message.c_str());
    QVERIFY(!res.candidates.empty());
    for (const auto& cand : res.candidates) {
        for (int b : {2, 3, 4, 5, 6, 7}) {
            QCOMPARE(cand.bars[static_cast<std::size_t>(b - 1)], before[static_cast<std::size_t>(b - 1)]);
            QVERIFY(has(cand.keptBars, b));
            QVERIFY(!has(cand.changedBars, b));
            QVERIFY(!revisesBar(cand, b));
        }
        QVERIFY2(cand.rationale.find("bar 2 kept: lies inside a repeat group") != std::string::npos, cand.rationale.c_str());
        QVERIFY2(cand.rationale.find("bar 5 kept: lies inside a repeat group") != std::string::npos, cand.rationale.c_str());
        QVERIFY2(cand.rationale.find("bar 6 kept: inside an MGL harmony lock range") != std::string::npos, cand.rationale.c_str());
        QVERIFY2(cand.rationale.find("bar 7 kept: holds a locked chord") != std::string::npos, cand.rationale.c_str());
        mgl::Project copy = snap->project;
        auto rec = mgl::applyTransaction(copy, cand.transaction);
        QVERIFY2(rec.ok, describe(rec.diagnostics).c_str());
        QVERIFY(orch::lockViolations(snap->project.score, copy.score).empty());
    }
}

void TestOrchHarmony::modulationPivotChord() {
    const auto inG = scalePcs(7, "major"), inD = scalePcs(2, "major");
    QCOMPARE(inG.size(), std::size_t(7));
    {
        auto st = makeState();
        orch::ModulationRequest m;
        m.target = KeySignature{2, "major"};
        m.bar = 3;
        const auto res = orch::modulationProposal(*st->current(), m);
        QVERIFY2(res.ok(), res.error.message.c_str());
        QVERIFY(!res.pivot.empty());
        const auto bars = planBars(*res.proposal->plan, "main");
        QCOMPARE(bars[1], std::vector<std::string>{res.pivot});  // the bar before the modulation bar
        auto ch = theory::parseChordSymbol(res.pivot);
        QVERIFY2(ch.ok(), res.pivot.c_str());
        for (int pc : ch.value().pitchClasses()) {
            QVERIFY2(inG.count(pc % 12), res.pivot.c_str());
            QVERIFY2(inD.count(pc % 12), res.pivot.c_str());
        }
        QVERIFY(res.proposal->rationale.find("pivot " + res.pivot) != std::string::npos);
    }
    {
        auto st = makeState();
        orch::LockEdit e;
        e.target = orch::LockTarget::Chord;
        e.chordIndex = 1;  // Em, harmony bar 2
        approveLock(*st, e);
        orch::ModulationRequest m;
        m.target = KeySignature{2, "major"};
        m.bar = 3;
        const auto res = orch::modulationProposal(*st->current(), m);
        QVERIFY2(res.ok(), res.error.message.c_str());
        QVERIFY(has(res.keptBars, 2));
        QVERIFY(res.proposal->rationale.find("bar 2 kept") != std::string::npos);
        const auto bars = planBars(*res.proposal->plan, "main");
        QCOMPARE(bars[1], std::vector<std::string>{"Em"});
        QCOMPARE(bars[2], std::vector<std::string>{"A"});
    }
}

MG_QTEST_GUILESS_MAIN(test_orch_harmony, TestOrchHarmony)
#include "test_orch_harmony.moc"
