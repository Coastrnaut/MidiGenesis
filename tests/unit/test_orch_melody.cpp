// MG-205 melody specialist: hooks, phrase arcs, contrasting themes, exact-note candidates, motif preservation and
// constrained revision, proposals through the MG-202 state (locks), optional provider hooks (scripted mock only).
// Oracles are independent: pitch-class membership via the scale's interval set, lengths summed as rationals, and
// head/lock preservation compared note by note.
#include "mg_test_main.h"
#include <QtTest>

#include <QFile>

#include <algorithm>
#include <cmath>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/ai/provider.h"
#include "midigenesis/generators/melodic_expectation.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/mgl/semantic.h"
#include "midigenesis/orchestration/melody_specialist.h"
#include "midigenesis/orchestration/state.h"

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
orch::MelodyRequest gMajor(int bars = 1) {
    orch::MelodyRequest r;
    r.key = KeySignature{7, "major"};
    r.low = 60;
    r.high = 84;
    r.bars = bars;
    r.candidates = 4;
    return r;
}
// G major pitch classes: G A B C D E F#
bool inGMajor(int midi) {
    static const std::set<int> pcs = {7, 9, 11, 0, 2, 4, 6};
    return pcs.count(((midi % 12) + 12) % 12) > 0;
}
Rational lengthOf(const std::vector<mgl::MotifNote>& n) {
    Rational s(0);
    for (const auto& x : n) s = s + x.length;
    return s;
}
std::vector<mgl::MotifNote> notes(std::vector<int> pitches, Rational len = Rational(1, 8)) {
    std::vector<mgl::MotifNote> v;
    for (int p : pitches) v.push_back({p, len});
    return v;
}
void checkCandidate(const orch::MelodyCandidate& m, const orch::MelodyRequest& r) {
    QVERIFY(!m.notes.empty());
    QCOMPARE(m.pitchNames.size(), m.notes.size());
    QCOMPARE(m.rhythm.size(), m.notes.size());
    QCOMPARE(m.identity, mgl::motifIdentity(m.notes));
    for (std::size_t i = 0; i < m.notes.size(); ++i) {
        QVERIFY(m.notes[i].pitch.has_value());
        QVERIFY(*m.notes[i].pitch >= r.low && *m.notes[i].pitch <= r.high);
        QVERIFY(m.rhythm[i].value() == m.notes[i].length);
        auto midi = mgl::pitchToMidi(m.pitchNames[i]);
        QVERIFY(midi.ok());
        QCOMPARE(midi.value(), *m.notes[i].pitch);
    }
    QVERIFY(m.score >= 0.0 && m.score <= 1.0);
    QVERIFY(m.expectancy >= 0.0 && m.expectancy <= 1.0);
    QVERIFY(!m.rationale.empty());
}
mgl::Project fixtureProject() {
    auto r = mgl::parseText(readFile(QStringLiteral(MG_FIXTURE_DIR) + "/orchestration/state_project.mgl"));
    if (!r.ok()) qFatal("parse: %s", describe(r.diagnostics).c_str());
    mgl::Project p;
    p.plan = *r.document;
    mgl::CompileOptions o;
    o.seed = 7;
    auto c = mgl::compile(p.plan, o);
    if (!c.ok()) qFatal("compile: %s", describe(c.diagnostics).c_str());
    p.score = *c.composition;
    return p;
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
const Track* track(const Composition& c, const std::string& name) {
    for (const auto& t : c.tracks)
        if (t.name == name) return &t;
    return nullptr;
}
// The revision fixture: G4 B4 D5 C5 B4 A4 G4 F#4 in eighths (original).
std::vector<mgl::MotifNote> revisionTheme() { return notes({67, 71, 74, 72, 71, 69, 67, 66}); }
}  // namespace

class TestOrchMelody : public QObject {
    Q_OBJECT
private slots:
    void hooksAreExactAndInKey();
    void hooksDeterministicAndDistinct();
    void phraseArcsHaveSingleApex();
    void contrastsOpposeTheTheme();
    void revisionPreservesMotif();
    void revisionInfeasibleExplained();
    void relationsOracle();
    void badRequests();
    void proposalThroughState();
    void lockedNotesSurviveProposal();
    void lockedTrackRefusesProposal();
    void providerHooks();
    void scoreBasisAndComponents();  // MG-2370 backlog.r8_097.ac02
};

void TestOrchMelody::hooksAreExactAndInKey() {
    const auto r = gMajor();
    const auto res = orch::generateHooks(r);
    QVERIFY2(res.ok(), res.error.message.c_str());
    QCOMPARE(res.candidates.size(), r.candidates);
    for (const auto& m : res.candidates) {
        checkCandidate(m, r);
        QCOMPARE(m.kind, orch::CandidateKind::Hook);
        QVERIFY(lengthOf(m.notes) == Rational(1));  // one 4/4 bar
        for (const auto& n : m.notes) QVERIFY(inGMajor(*n.pitch));
        const int last = ((*m.notes.back().pitch % 12) + 12) % 12;
        QVERIFY(last == 7 || last == 11 || last == 2);  // stable ending: G, B or D
    }
    for (std::size_t i = 1; i < res.candidates.size(); ++i) QVERIFY(res.candidates[i - 1].score >= res.candidates[i].score);
    QCOMPARE(res.provenance.source, orch::ProvenanceSource::Offline);
}

void TestOrchMelody::hooksDeterministicAndDistinct() {
    orch::RoleContext ctx;
    ctx.seed = 11;
    const auto a = orch::generateHooks(gMajor(2), ctx);
    const auto b = orch::generateHooks(gMajor(2), ctx);
    QCOMPARE(a.candidates.size(), b.candidates.size());
    std::set<std::string> ids;
    for (std::size_t i = 0; i < a.candidates.size(); ++i) {
        QCOMPARE(a.candidates[i].identity, b.candidates[i].identity);
        QVERIFY(ids.insert(a.candidates[i].identity).second);
        QVERIFY(lengthOf(a.candidates[i].notes) == Rational(2));
    }
    ctx.seed = 12;
    const auto c = orch::generateHooks(gMajor(2), ctx);
    QVERIFY(c.candidates.front().identity != a.candidates.front().identity || c.candidates.back().identity != a.candidates.back().identity);
}

void TestOrchMelody::phraseArcsHaveSingleApex() {
    auto r = gMajor(4);
    const auto res = orch::generatePhraseArcs(r);
    QVERIFY2(res.ok(), res.error.message.c_str());
    QVERIFY(!res.candidates.empty());
    for (const auto& m : res.candidates) {
        checkCandidate(m, r);
        QVERIFY(lengthOf(m.notes) == Rational(4));
        std::vector<int> p;
        for (const auto& n : m.notes) p.push_back(*n.pitch);
        const int mx = *std::max_element(p.begin(), p.end());
        QCOMPARE(std::count(p.begin(), p.end(), mx), std::ptrdiff_t(1));
        const double pos = static_cast<double>(m.apexIndex) / static_cast<double>(p.size() - 1);
        QVERIFY2(pos >= 0.5 && pos <= 0.8, std::to_string(pos).c_str());
        QCOMPARE(((p.back() % 12) + 12) % 12, 7);  // ends on the tonic G
        for (int x : p) QVERIFY(inGMajor(x));
    }
}

void TestOrchMelody::contrastsOpposeTheTheme() {
    const auto theme = notes({67, 69, 71, 72, 74, 76, 78, 79});  // rising, dense eighths, one bar
    auto r = gMajor();
    const auto res = orch::generateContrasts(theme, r);
    QVERIFY2(res.ok(), res.error.message.c_str());
    for (const auto& m : res.candidates) {
        checkCandidate(m, r);
        QCOMPARE(m.kind, orch::CandidateKind::Contrast);
        QVERIFY(lengthOf(m.notes) == lengthOf(theme));
        QVERIFY(orch::contourCorrelation(theme, m.notes) <= 0.0);
        QVERIFY(m.notes.size() * 3 <= theme.size() * 2);  // sparser by at least 1.5x
        double centre = 0;
        for (const auto& n : m.notes) centre += *n.pitch;
        centre /= static_cast<double>(m.notes.size());
        QVERIFY(std::abs(centre - 73.25) >= 3.0);
    }
}

void TestOrchMelody::revisionPreservesMotif() {
    const auto theme = revisionTheme();
    orch::RevisionConstraints rc;
    rc.lockedPositions = {3, 5};
    rc.preserveHead = 3;
    rc.endOnTonic = true;
    rc.maxLeap = 7;
    rc.raiseApexBy = 1;
    const auto res = orch::reviseTheme(theme, rc, gMajor());
    QVERIFY2(res.ok(), res.error.message.c_str());
    QVERIFY(!res.candidates.empty());
    for (const auto& m : res.candidates) {
        QCOMPARE(m.kind, orch::CandidateKind::Revision);
        QCOMPARE(m.notes.size(), theme.size());
        // independent oracle: locked notes identical, head identical, lengths identical
        QVERIFY(m.notes[3] == theme[3] && m.notes[5] == theme[5]);
        for (std::size_t i = 0; i < 3; ++i) QVERIFY(m.notes[i] == theme[i]);
        for (std::size_t i = 0; i < theme.size(); ++i) QVERIFY(m.notes[i].length == theme[i].length);
        QCOMPARE(((*m.notes.back().pitch % 12) + 12) % 12, 7);
        int mx = 0;
        for (std::size_t i = 0; i < m.notes.size(); ++i) {
            mx = std::max(mx, *m.notes[i].pitch);
            QVERIFY(inGMajor(*m.notes[i].pitch));
            if (i) QVERIFY(std::abs(*m.notes[i].pitch - *m.notes[i - 1].pitch) <= 7);
        }
        QVERIFY(mx > 74);  // apex raised above D5
        QVERIFY(m.identity != mgl::motifIdentity(theme));
        QVERIFY(orch::headPreserved(theme, m.notes, 3));
        QVERIFY(orch::lockedPreserved(theme, m.notes, rc.lockedPositions));
        QVERIFY(!m.rationale.empty());
    }
}

void TestOrchMelody::revisionInfeasibleExplained() {
    const auto theme = revisionTheme();
    {
        orch::RevisionConstraints rc;
        rc.lockedPositions = {7};  // F#4 locked, tonic ending impossible
        rc.endOnTonic = true;
        const auto res = orch::reviseTheme(theme, rc, gMajor());
        QCOMPARE(res.error.code, std::string("orch.melody.infeasible"));
        QVERIFY(res.error.message.find("tonic") != std::string::npos);
    }
    {
        orch::RevisionConstraints rc;
        rc.preserveHead = 3;  // G4 B4 D5: the B4 -> D5 third is fine, but max leap 3 forbids G4 -> B4 (4 semitones)
        rc.maxLeap = 3;
        const auto res = orch::reviseTheme(theme, rc, gMajor());
        QCOMPARE(res.error.code, std::string("orch.melody.infeasible"));
        QVERIFY(res.error.message.find("leap") != std::string::npos);
    }
    {
        orch::RevisionConstraints rc;
        rc.preserveHead = theme.size();
        rc.raiseApexBy = 2;
        QCOMPARE(orch::reviseTheme(theme, rc, gMajor()).error.code, std::string("orch.melody.infeasible"));
    }
}

void TestOrchMelody::relationsOracle() {
    const auto a = notes({60, 64, 67, 65});
    auto b = notes({62, 66, 69, 60});  // head of 3 transposed by +2: intervals equal
    QVERIFY(orch::headPreserved(a, b, 3));
    QVERIFY(!orch::headPreserved(a, b, 4));
    b[1].length = Rational(1, 4);
    QVERIFY(!orch::headPreserved(a, b, 3));
    QVERIFY(orch::lockedPreserved(a, a, {0, 3}));
    QVERIFY(!orch::lockedPreserved(a, notes({60, 64, 67, 64}), {3}));
    QCOMPARE(orch::contourCorrelation(notes({60, 62, 64}), notes({70, 72, 75})), 1.0);
    QCOMPARE(orch::contourCorrelation(notes({60, 62, 64}), notes({70, 68, 65})), -1.0);
}

void TestOrchMelody::badRequests() {
    auto r = gMajor();
    r.high = 65;  // span < 12
    QCOMPARE(orch::generateHooks(r).error.code, std::string("orch.melody.bad_request"));
    r = gMajor();
    r.candidates = 17;
    QCOMPARE(orch::generateHooks(r).error.code, std::string("orch.melody.bad_request"));
    r = gMajor(3);
    QCOMPARE(orch::generateHooks(r).error.code, std::string("orch.melody.bad_request"));  // hooks: 1..2 bars
    QCOMPARE(orch::generatePhraseArcs(gMajor(1)).error.code, std::string("orch.melody.bad_request"));
    r = gMajor();
    r.key.scale = "no_such_scale";
    QCOMPARE(orch::generateHooks(r).error.code, std::string("orch.melody.bad_request"));
    QCOMPARE(orch::generateContrasts(notes({60}), gMajor()).error.code, std::string("orch.melody.bad_theme"));
    orch::RevisionConstraints rc;
    rc.lockedPositions = {42};
    QCOMPARE(orch::reviseTheme(revisionTheme(), rc, gMajor()).error.code, std::string("orch.melody.bad_request"));
}

void TestOrchMelody::proposalThroughState() {
    auto created = orch::CompositionState::create(fixtureProject());
    QVERIFY(created.ok());
    auto& st = *created.state;
    const auto snap = st.current();
    const auto hook = orch::themeNotes(*snap, "HOOK");
    QVERIFY(hook.has_value());
    QCOMPARE(hook->size(), std::size_t(4));
    orch::RevisionConstraints rc;
    rc.preserveHead = 2;  // keep G4 B4
    rc.endOnTonic = false;
    rc.maxLeap = 9;
    auto res = orch::reviseTheme(*hook, rc, gMajor());
    QVERIFY2(res.ok(), res.error.message.c_str());
    const auto& cand = res.candidates.front();
    const auto req = orch::melodyProposal(*snap, "HOOK", cand);
    QCOMPARE(req.author, std::string("melody_specialist"));
    QCOMPARE(req.transaction.ops.size(), std::size_t(1));
    QCOMPARE(req.transaction.ops[0].kind, mgl::TxOpKind::ReplaceMotif);
    auto s = st.stage(req);
    QVERIFY2(s.ok(), (s.error.code + " " + s.error.message + "\n" + describe(s.error.diagnostics)).c_str());
    QCOMPARE(st.current().get(), snap.get());
    auto c = st.approve({s.pending->id, s.pending->baseRevision, "user"});
    QVERIFY(c.ok());
    QCOMPARE(c.snapshot->motifs[0].name, std::string("HOOK"));
    QCOMPARE(c.snapshot->motifs[0].identity, cand.identity);  // the exact candidate is now the theme
    // the phrase built on HOOK follows the new motif (motif preservation through derivation)
    QVERIFY(c.snapshot->motifs[1].identity != snap->motifs[1].identity);
}

void TestOrchMelody::lockedNotesSurviveProposal() {
    auto created = orch::CompositionState::create(fixtureProject());
    auto& st = *created.state;
    const Track* mel = track(st.current()->project.score, "MEL");
    QVERIFY(mel && mel->notes.size() > 2);
    const Note keep = mel->notes[1];
    orch::LockEdit e;
    e.target = orch::LockTarget::Note;
    e.noteId = keep.id;
    auto lr = orch::requestOn(*st.current(), "user", orch::ChangeKind::LockUpdate);
    lr.lockEdits = {e};
    auto ls = st.stage(lr);
    QVERIFY(ls.ok());
    QVERIFY(st.approve({ls.pending->id, ls.pending->baseRevision, "user"}).ok());
    auto hooks = orch::generateHooks(gMajor());
    QVERIFY(hooks.ok());
    auto s = st.stage(orch::melodyProposal(*st.current(), "HOOK", hooks.candidates.front()));
    QVERIFY2(s.ok(), (s.error.code + " " + s.error.message + "\n" + describe(s.error.diagnostics)).c_str());
    auto c = st.approve({s.pending->id, s.pending->baseRevision, "user"});
    QVERIFY(c.ok());
    const Track* nm = track(c.snapshot->project.score, "MEL");
    QVERIFY(std::any_of(nm->notes.begin(), nm->notes.end(), [&](const Note& n) { return n.id == keep.id && n.locked && n.pitch == keep.pitch && n.start == keep.start; }));
}

void TestOrchMelody::lockedTrackRefusesProposal() {
    auto created = orch::CompositionState::create(fixtureProject());
    auto& st = *created.state;
    orch::LockEdit e;
    e.target = orch::LockTarget::Track;
    e.name = "MEL";
    auto lr = orch::requestOn(*st.current(), "user", orch::ChangeKind::LockUpdate);
    lr.lockEdits = {e};
    auto ls = st.stage(lr);
    QVERIFY(ls.ok());
    QVERIFY(st.approve({ls.pending->id, ls.pending->baseRevision, "user"}).ok());
    auto hooks = orch::generateHooks(gMajor());
    const auto before = orch::snapshotToJson(*st.current()).dump();
    auto s = st.stage(orch::melodyProposal(*st.current(), "HOOK", hooks.candidates.front()));
    QVERIFY(!s.ok());
    QCOMPARE(s.error.code, std::string("orch.state.mgl"));
    QCOMPARE(orch::snapshotToJson(*st.current()).dump(), before);
}

void TestOrchMelody::providerHooks() {
    {
        ai::ScriptedModelProvider mock("scripted-melody", mockCaps(),
                                       {okText(R"({"hooks":[{"degrees":[0,2,4,2,1,0],"rhythm":["1/8","1/8","1/4","1/8","1/8","1/4"]}]})")});
        orch::RoleContext ctx;
        ctx.provider = &mock;
        const auto res = orch::generateHooks(gMajor(), ctx);
        QVERIFY(res.ok());
        QCOMPARE(mock.calls(), 1);
        QCOMPARE(res.provenance.source, orch::ProvenanceSource::Mock);
        QVERIFY(res.provenance.label().find("not a real model") != std::string::npos);
        const auto it = std::find_if(res.candidates.begin(), res.candidates.end(), [](const orch::MelodyCandidate& m) { return m.source == "mock"; });
        QVERIFY(it != res.candidates.end());
        QVERIFY(it->id.find("mock") != std::string::npos);
        checkCandidate(*it, gMajor());
        const auto& req = mock.lastRequest();
        QVERIFY(!orch::promptMinimizationViolation(req, ctx.budget).has_value());
    }
    for (const char* bad : {R"({"hooks":[{"degrees":[0,2],"rhythm":["1/8","1/8"]}]})",          // does not fill the bar
                            R"({"hooks":[{"degrees":[0,99],"rhythm":["1/2","1/2"]}]})",          // degree out of range
                            R"({"hooks":[{"degrees":[0,2],"rhythm":["1/2"]}]})", "nonsense"}) {  // count mismatch, not JSON
        ai::ScriptedModelProvider mock("scripted-melody", mockCaps(), {okText(bad)});
        orch::RoleContext ctx;
        ctx.provider = &mock;
        const auto res = orch::generateHooks(gMajor(), ctx);
        QVERIFY(res.ok());
        QCOMPARE(res.provenance.source, orch::ProvenanceSource::Offline);
        QVERIFY(!res.provenance.fallbackReason.empty());
        for (const auto& m : res.candidates) QCOMPARE(m.source, std::string("offline"));
        QCOMPARE(res.candidates.front().identity, orch::generateHooks(gMajor()).candidates.front().identity);
    }
}

// MG-2370 (PF-5, PF-6): every candidate kind states its score basis, and the stored parts and score match an independent
// recomputation from the pitches (expectancy of notes 2..n, leap recovery, stable ending on G, B or D in G major;
// score = round4(0.5e + 0.3lr + 0.2s)); the order is by recomputed score, then id.
void TestOrchMelody::scoreBasisAndComponents() {
    const auto r = gMajor();
    orch::RevisionConstraints rc;
    rc.preserveHead = 3;
    const auto leapTheme = notes({67, 76, 79, 77, 76, 74, 72, 71});  // G4 E5 G5 ...: +9 then +3, an unrecovered leap
    const std::vector<std::pair<const char*, orch::MelodyResult>> kinds = {
        {"hook", orch::generateHooks(r)},
        {"phrase_arc", orch::generatePhraseArcs(gMajor(2))},
        {"contrast", orch::generateContrasts(notes({67, 69, 71, 72, 74, 76, 78, 79}), r)},
        {"revision", orch::reviseTheme(leapTheme, rc, r)}};
    for (const auto& [kind, res] : kinds) {
        QVERIFY2(res.ok(), (std::string(kind) + ": " + res.error.message).c_str());
        QVERIFY2(!res.candidates.empty(), kind);
        std::vector<std::pair<double, std::string>> order;
        for (const auto& m : res.candidates) {
            QVERIFY2(m.scoreBasis == "model estimate, not listening", (std::string(kind) + " " + m.id).c_str());
            std::vector<int> p;
            for (const auto& n : m.notes) p.push_back(*n.pitch);
            const auto e = gen::expect::lineExpectancy(p);
            double ex = 1.0;
            if (e.size() > 1) {
                ex = 0.0;
                for (std::size_t i = 1; i < e.size(); ++i) ex += e[i];
                ex /= static_cast<double>(e.size() - 1);
            }
            int leaps = 0, recovered = 0;
            for (std::size_t i = 1; i < p.size(); ++i) {
                const int iv = p[i] - p[i - 1];
                if (std::abs(iv) <= 4) continue;
                ++leaps;
                if (i + 1 < p.size()) {
                    const int next = p[i + 1] - p[i];
                    if (next != 0 && std::abs(next) <= 2 && (next > 0) != (iv > 0)) ++recovered;
                }
            }
            const double lr = leaps == 0 ? 1.0 : static_cast<double>(recovered) / leaps;
            const int lastPc = ((p.back() % 12) + 12) % 12;
            const double stable = (lastPc == 7 || lastPc == 11 || lastPc == 2) ? 1.0 : 0.0;
            const double score = std::round((0.5 * ex + 0.3 * lr + 0.2 * stable) * 10000.0) / 10000.0;
            QVERIFY2(std::abs(m.expectancy - ex) < 1e-9, (std::string(kind) + " " + m.id + " expectancy").c_str());
            QVERIFY2(std::abs(m.leapRecovery - lr) < 1e-9, (std::string(kind) + " " + m.id + " leap recovery").c_str());
            QVERIFY2(std::abs(m.score - score) < 1e-9, (std::string(kind) + " " + m.id + " score").c_str());
            if (std::string(kind) == "revision") QVERIFY2(m.leapRecovery < 1.0, m.id.c_str());
            order.emplace_back(score, m.id);
        }
        auto sorted = order;
        std::stable_sort(sorted.begin(), sorted.end(),
                         [](const auto& a, const auto& b) { return a.first != b.first ? a.first > b.first : a.second < b.second; });
        QVERIFY2(sorted == order, (std::string(kind) + ": the order is by score, then id").c_str());
    }
}

MG_QTEST_GUILESS_MAIN(test_orch_melody, TestOrchMelody)
#include "test_orch_melody.moc"
