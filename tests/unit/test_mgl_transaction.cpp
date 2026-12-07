// MG-159 MGL patches: typed operations (replace motif, revise chord, regenerate phrase, adjust track) as transactions with an
// optimistic revision check, rollback, undo and lock preservation. The project fixture is hand-written
// (tests/fixtures/mgl/transaction/project.mgl, PPQ 96, 4 bars of 4/4 = 384 ticks each); expectations are computed by hand
// from it. Slots are defined out of line (moc and raw strings).
#include "mg_test_main.h"
#include <QtTest>

#include <QElapsedTimer>
#include <QFile>

#include <algorithm>
#include <random>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/score.h"
#include "midigenesis/core/validate.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/mgl/transaction.h"

using namespace mg;
namespace mgl = mg::mgl;

namespace {
std::string readFile(const QString& path) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return {};
    std::string s = f.readAll().toStdString();
    s.erase(std::remove(s.begin(), s.end(), '\r'), s.end());
    return s;
}
QString fixture(const QString& rel) { return QStringLiteral(MG_FIXTURE_DIR) + "/mgl/" + rel; }
std::string describe(const std::vector<mgl::Diagnostic>& ds) {
    std::string s;
    for (const auto& d : ds) s += mgl::formatDiagnostic(d) + " [" + d.path + "]\n";
    return s;
}
mgl::Document planDoc() {
    auto r = mgl::parseText(readFile(fixture("transaction/project.mgl")));
    if (!r.ok()) qFatal("fixture: %s", describe(r.diagnostics).c_str());
    return *r.document;
}
mgl::Project project(std::uint64_t seed = 3) {
    mgl::Project p;
    p.plan = planDoc();
    mgl::CompileOptions o;
    o.seed = seed;
    auto c = mgl::compile(p.plan, o);
    if (!c.ok()) qFatal("compile: %s", describe(c.diagnostics).c_str());
    p.score = *c.composition;
    return p;
}
std::string dump(const mgl::Project& p) { return mgl::dumpCanonical(p.plan) + "\n" + toJson(p.score).dump(2); }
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
bool hasDiag(const std::vector<mgl::Diagnostic>& ds, const std::string& code, const std::string& path = {}) {
    return std::any_of(ds.begin(), ds.end(), [&](const mgl::Diagnostic& d) { return d.code == code && (path.empty() || d.path == path); });
}
mgl::TxOp replaceMotif(const std::string& theme, std::vector<std::string> motif, std::vector<std::string> rhythm) {
    mgl::TxOp o;
    o.kind = mgl::TxOpKind::ReplaceMotif;
    o.theme = theme;
    o.motif = std::move(motif);
    for (const auto& r : rhythm) o.rhythm.push_back(mgl::Duration::parse(r).value());
    return o;
}
mgl::TxOp reviseChord(const std::string& harmony, int bar, std::vector<std::string> chords) {
    mgl::TxOp o;
    o.kind = mgl::TxOpKind::ReviseChord;
    o.harmony = harmony;
    o.bar = bar;
    o.chords = std::move(chords);
    return o;
}
mgl::TxOp regenerate(const std::string& track, const std::string& section, std::uint64_t seed) {
    mgl::TxOp o;
    o.kind = mgl::TxOpKind::RegeneratePhrase;
    o.track = track;
    o.section = section;
    o.seed = seed;
    return o;
}
mgl::TxOp adjust(const std::string& track) {
    mgl::TxOp o;
    o.kind = mgl::TxOpKind::AdjustTrack;
    o.track = track;
    return o;
}
mgl::Transaction tx(const mgl::Project& p, std::vector<mgl::TxOp> ops) { return mgl::Transaction{mgl::revisionOf(p), std::move(ops)}; }
// Applies and expects refusal with `code` (at `path` if given), leaving the project byte-identical.
void expectRefused(mgl::Project& p, const mgl::Transaction& t, const std::string& code, const std::string& path = {}) {
    const std::string before = dump(p);
    const std::string rev = mgl::revisionOf(p);
    auto r = mgl::applyTransaction(p, t);
    if (r.ok) { QTest::qFail(("expected refusal " + code).c_str(), __FILE__, __LINE__); return; }
    if (!hasDiag(r.diagnostics, code, path)) QTest::qFail((code + " " + path + " not reported:\n" + describe(r.diagnostics)).c_str(), __FILE__, __LINE__);
    if (dump(p) != before || mgl::revisionOf(p) != rev) QTest::qFail(("project changed after refused " + code).c_str(), __FILE__, __LINE__);
    if (r.undo) QTest::qFail("refused transaction must not carry an undo snapshot", __FILE__, __LINE__);
}
mgl::TxReceipt applyOk(mgl::Project& p, const mgl::Transaction& t) {
    auto r = mgl::applyTransaction(p, t);
    if (!r.ok) QTest::qFail(("transaction failed:\n" + describe(r.diagnostics)).c_str(), __FILE__, __LINE__);
    return r;
}
std::vector<Note> notesOf(const Composition& c, const std::string& name) {
    const Track* t = track(c, name);
    return t ? t->notes : std::vector<Note>{};
}
bool sameMusic(const Note& a, const Note& b) { return a.start == b.start && a.duration == b.duration && a.pitch == b.pitch && a.velocity == b.velocity; }
}  // namespace

class TestMglTransaction : public QObject {
    Q_OBJECT
private slots:
    void revisionIsContentFingerprint();
    void replaceMotif();
    void reviseChord();
    void regeneratePhrase();
    void regenerateBarRange();
    void adjustTrack();
    void atomicityAtEveryPosition();
    void staleRevision();
    void undo();
    void locksRefused();
    void locksPreserved();
    void timelineMismatch();
    void jsonRoundtripAndNegatives();
    void randomTransactionsProperty();
    void replaceMotifRetilesOverrideTheme();  // MG-617
};

void TestMglTransaction::revisionIsContentFingerprint() {
    auto a = project(), b = project();
    QCOMPARE(mgl::revisionOf(a), mgl::revisionOf(b));
    QVERIFY(mgl::revisionOf(a).rfind("r1-", 0) == 0 && mgl::revisionOf(a).size() == 3 + 64);
    b.score.tracks[0].notes[0].velocity += 1;
    QVERIFY(mgl::revisionOf(a) != mgl::revisionOf(b));
    auto c = project();
    c.plan.title = "Other";
    QVERIFY(mgl::revisionOf(a) != mgl::revisionOf(c));
}

void TestMglTransaction::replaceMotif() {
    auto p = project();
    const auto before = p;
    auto r = applyOk(p, tx(p, {::replaceMotif("T", {"D5", "F5"}, {"1/2", "1/2"})}));
    QVERIFY(r.ok);
    // hand-computed: D5 (74) and F5 (77), 192 ticks each, tiled over 4 bars of 384 ticks, velocity 90 scaled by the
    // MG-894 section ENERGY factor (0.6 + 0.4 e) / 0.8: section A (bars 1-2, ENERGY 0.4) lround(90 x 0.95) = 86,
    // section B (bars 3-4, ENERGY 0.8) lround(90 x 0.92 / 0.8) = 103 (the double product is 103.49999999999999)
    const auto mel = notesOf(p.score, "MEL");
    QCOMPARE(mel.size(), std::size_t(8));
    for (std::size_t k = 0; k < mel.size(); ++k) {
        QCOMPARE(mel[k].start, static_cast<Tick>(k * 192));
        QCOMPARE(mel[k].duration, Tick(192));
        QCOMPARE(mel[k].pitch, k % 2 == 0 ? 74 : 77);
        QCOMPARE(mel[k].velocity, k < 4 ? 86 : 103);
    }
    QVERIFY(notesOf(p.score, "BASS") == notesOf(before.score, "BASS"));
    QVERIFY(notesOf(p.score, "LEAD") == notesOf(before.score, "LEAD"));
    QVERIFY(p.plan.themes[0].motif == (std::vector<std::string>{"D5", "F5"}));
    QCOMPARE(r.diff.notesRemoved.size(), std::size_t(12));  // C5 E5 G5 per bar
    QCOMPARE(r.diff.notesAdded.size(), std::size_t(8));
    QVERIFY(std::find(r.diff.planPaths.begin(), r.diff.planPaths.end(), "/themes/0/motif/0") != r.diff.planPaths.end());
    QCOMPARE(r.afterRevision, mgl::revisionOf(p));
    QVERIFY(r.beforeRevision == mgl::revisionOf(before));
    expectRefused(p, tx(p, {::replaceMotif("NOPE", {"C5"}, {"1/4"})}), "mgl.tx.unknown_theme", "/ops/0");
    expectRefused(p, tx(p, {::replaceMotif("T", {"C5", "D5"}, {"1/4"})}), "mgl.tx.invalid_plan", "/ops/0");
}

void TestMglTransaction::reviseChord() {
    auto p = project();
    const auto notesBefore = p.score.tracks;
    auto r = applyOk(p, tx(p, {::reviseChord("main", 1, {"Dm", "G"})}));
    QVERIFY(r.ok);
    // hand-computed: bar 1 Dm [0,192) G [192,384); bar 2 Am (locked); section B restarts: bar 3 Dm/G, bar 4 Am (locked)
    const std::vector<std::tuple<Tick, Tick, std::string, bool>> want = {
        {0, 192, "Dm", false}, {192, 192, "G", false}, {384, 384, "Am", true}, {768, 192, "Dm", false}, {960, 192, "G", false}, {1152, 384, "Am", true}};
    QCOMPARE(p.score.chords.size(), want.size());
    for (std::size_t i = 0; i < want.size(); ++i) {
        QCOMPARE(p.score.chords[i].start, std::get<0>(want[i]));
        QCOMPARE(p.score.chords[i].duration, std::get<1>(want[i]));
        QCOMPARE(p.score.chords[i].symbol, std::get<2>(want[i]));
        QCOMPARE(p.score.chords[i].locked, std::get<3>(want[i]));
    }
    QVERIFY(p.score.tracks == notesBefore);
    QVERIFY(p.plan.harmonies[0].bars[0].chords == (std::vector<std::string>{"Dm", "G"}));
    QCOMPARE(r.diff.chordsBefore, std::size_t(4));
    QCOMPARE(r.diff.chordsAfter, std::size_t(6));
    QVERIFY(r.diff.notesAdded.empty() && r.diff.notesRemoved.empty() && r.diff.notesModified.empty());
    expectRefused(p, tx(p, {::reviseChord("main", 2, {"Em"})}), "mgl.tx.locked_chord", "/ops/0");
    expectRefused(p, tx(p, {::reviseChord("main", 3, {"C"})}), "mgl.tx.bar_range", "/ops/0");  // inside the repeat group
    expectRefused(p, tx(p, {::reviseChord("main", 7, {"C"})}), "mgl.tx.bar_range", "/ops/0");
    expectRefused(p, tx(p, {::reviseChord("nope", 1, {"C"})}), "mgl.tx.unknown_harmony", "/ops/0");
    {
        // A plan-level lock protects the harmony bar even when no section realises that harmony (no chord events).
        auto q = project();
        mgl::HarmonyStmt spare = q.plan.harmonies[0];
        spare.name = "spare";
        spare.locks = {mgl::LockRange{1, 1}};
        q.plan.harmonies.push_back(spare);
        expectRefused(q, tx(q, {::reviseChord("spare", 1, {"Em"})}), "mgl.tx.locked_chord", "/ops/0");
        QVERIFY(applyOk(q, tx(q, {::reviseChord("spare", 2, {"Em"})})).ok);  // unlocked bar of the same harmony
    }
    expectRefused(p, tx(p, {::reviseChord("main", 1, {"Hq7"})}), "mgl.tx.invalid_plan", "/ops/0");
}

void TestMglTransaction::regeneratePhrase() {
    auto p = project();
    const auto before = p;
    applyOk(p, tx(p, {regenerate("LEAD", "B", 99)}));
    mgl::CompileOptions o;
    o.seed = 99;
    auto fresh = mgl::compile(planDoc(), o);
    QVERIFY(fresh.ok());
    const auto got = notesOf(p.score, "LEAD"), want = notesOf(*fresh.composition, "LEAD");
    QCOMPARE(got.size(), want.size());
    for (std::size_t i = 0; i < got.size(); ++i) QVERIFY(sameMusic(got[i], want[i]));
    QVERIFY(notesOf(p.score, "BASS") == notesOf(before.score, "BASS"));
    QVERIFY(notesOf(p.score, "MEL") == notesOf(before.score, "MEL"));
    QVERIFY(p.score.chords == before.score.chords);
    auto again = before;
    applyOk(again, tx(again, {regenerate("LEAD", "B", 99)}));
    QCOMPARE(mgl::revisionOf(again), mgl::revisionOf(p));
    auto other = before;
    applyOk(other, tx(other, {regenerate("LEAD", "B", 100)}));
    QVERIFY(mgl::revisionOf(other) != mgl::revisionOf(p));
    auto q = before;
    expectRefused(q, tx(q, {regenerate("MEL", "A", 1)}), "mgl.tx.no_engine", "/ops/0");
    expectRefused(q, tx(q, {regenerate("LEAD", "A", 1)}), "mgl.tx.inactive_section", "/ops/0");
    expectRefused(q, tx(q, {regenerate("LEAD", "Z", 1)}), "mgl.tx.unknown_section", "/ops/0");
    expectRefused(q, tx(q, {regenerate("NOPE", "A", 1)}), "mgl.tx.unknown_track", "/ops/0");
}

void TestMglTransaction::regenerateBarRange() {
    auto p = project();
    const auto before = p;
    mgl::TxOp op = regenerate("LEAD", "", 99);
    op.section.reset();
    op.from = 3;
    op.to = 3;
    applyOk(p, tx(p, {op}));
    mgl::CompileOptions o;
    o.seed = 99;
    auto fresh = mgl::compile(planDoc(), o);
    QVERIFY(fresh.ok());
    std::vector<Note> want;
    for (const auto& n : notesOf(*fresh.composition, "LEAD"))
        if (n.start >= 768 && n.start < 1152) { Note m = n; m.duration = std::min<Tick>(m.duration, 1152 - m.start); want.push_back(m); }
    for (const auto& n : notesOf(before.score, "LEAD"))
        if (n.start >= 1152) want.push_back(n);
    const auto got = notesOf(p.score, "LEAD");
    QCOMPARE(got.size(), want.size());
    std::sort(want.begin(), want.end(), [](const Note& a, const Note& b) { return a.start != b.start ? a.start < b.start : a.pitch < b.pitch; });
    for (std::size_t i = 0; i < got.size(); ++i) QVERIFY2(sameMusic(got[i], want[i]), std::to_string(i).c_str());
    for (const auto& n : notesOf(before.score, "LEAD"))
        if (n.start >= 1152) QVERIFY(std::find(got.begin(), got.end(), n) != got.end());  // untouched, same ids
    mgl::TxOp bad = op;
    bad.from = 1;
    bad.to = 3;
    auto q = before;
    expectRefused(q, tx(q, {bad}), "mgl.tx.inactive_section", "/ops/0");
}

void TestMglTransaction::adjustTrack() {
    auto p = project();
    const auto before = p;
    mgl::TxOp op = adjust("BASS");
    op.program = 34;
    op.channel = 5;
    op.transpose = 12;
    op.velocityOffset = -10;
    auto r = applyOk(p, tx(p, {op}));
    const Track* b = track(p.score, "BASS");
    const Track* b0 = track(before.score, "BASS");
    QCOMPARE(b->program, 34);
    QCOMPARE(b->channel, 4);
    QCOMPARE(b->notes.size(), b0->notes.size());
    for (std::size_t i = 0; i < b->notes.size(); ++i) {
        QCOMPARE(b->notes[i].id, b0->notes[i].id);
        QCOMPARE(b->notes[i].pitch, b0->notes[i].pitch + 12);
        QCOMPARE(b->notes[i].velocity, std::max(1, b0->notes[i].velocity - 10));
        QCOMPARE(b->notes[i].start, b0->notes[i].start);
    }
    QCOMPARE(*p.plan.tracks[1].program, 34);
    QCOMPARE(*p.plan.tracks[1].channel, 5);
    QVERIFY(std::find(r.diff.tracksChanged.begin(), r.diff.tracksChanged.end(), "BASS") != r.diff.tracksChanged.end());
    QCOMPARE(r.diff.notesModified.size(), b->notes.size());
    mgl::TxOp mute = adjust("MEL");
    mute.mute = true;
    applyOk(p, tx(p, {mute}));
    QVERIFY(track(p.score, "MEL")->muted);
    mgl::TxOp eng = adjust("BASS");
    eng.engine = "bass_walking";
    applyOk(p, tx(p, {eng}));
    QCOMPARE(*p.plan.tracks[1].engine, std::string("bass_walking"));
    QCOMPARE(track(p.score, "BASS")->engine, std::string("bass_walking"));
    mgl::TxOp badEngine = adjust("BASS");
    badEngine.engine = "no_such_engine";
    expectRefused(p, tx(p, {badEngine}), "mgl.tx.invalid_plan", "/ops/0");
    mgl::TxOp far = adjust("BASS");
    far.transpose = 100;
    expectRefused(p, tx(p, {far}), "mgl.tx.range", "/ops/0");
    mgl::TxOp ch = adjust("BASS");
    ch.channel = 17;
    expectRefused(p, tx(p, {ch}), "mgl.tx.range", "/ops/0");
}

void TestMglTransaction::atomicityAtEveryPosition() {
    const std::vector<mgl::TxOp> good = {::replaceMotif("T", {"D5", "F5"}, {"1/2", "1/2"}), ::reviseChord("main", 1, {"Dm", "G"}), regenerate("LEAD", "B", 7)};
    mgl::TxOp bad = ::reviseChord("main", 3, {"C"});
    for (std::size_t pos = 0; pos <= good.size(); ++pos) {
        auto p = project();
        std::vector<mgl::TxOp> ops = good;
        ops.insert(ops.begin() + static_cast<std::ptrdiff_t>(pos), bad);
        expectRefused(p, tx(p, ops), "mgl.tx.bar_range", "/ops/" + std::to_string(pos));
    }
    // later operations see earlier results: revise then regenerate uses the revised harmony
    auto p = project();
    applyOk(p, tx(p, {::reviseChord("main", 1, {"Dm", "G"}), regenerate("BASS", "A", 5)}));
    auto plan = planDoc();
    plan.harmonies[0].bars[0].chords = {"Dm", "G"};
    mgl::CompileOptions o;
    o.seed = 5;
    auto fresh = mgl::compile(plan, o);
    QVERIFY(fresh.ok());
    std::vector<Note> want;
    for (const auto& n : notesOf(*fresh.composition, "BASS"))
        if (n.start < 768) want.push_back(n);
    std::vector<Note> got;
    for (const auto& n : notesOf(p.score, "BASS"))
        if (n.start < 768) got.push_back(n);
    QCOMPARE(got.size(), want.size());
    for (std::size_t i = 0; i < got.size(); ++i) QVERIFY(sameMusic(got[i], want[i]));
}

void TestMglTransaction::staleRevision() {
    auto p = project();
    const auto t = tx(p, {::reviseChord("main", 1, {"Dm"})});
    auto stale = t;
    stale.baseRevision = "r1-" + std::string(64, '0');
    expectRefused(p, stale, "mgl.tx.stale_revision");
    applyOk(p, t);
    expectRefused(p, t, "mgl.tx.stale_revision");  // prepared against the old revision
}

void TestMglTransaction::undo() {
    auto p = project();
    const std::string original = dump(p);
    mgl::TxOp a = adjust("BASS");
    a.program = 40;
    auto r = applyOk(p, tx(p, {::replaceMotif("T", {"D5", "F5"}, {"1/2", "1/2"}), ::reviseChord("main", 1, {"Dm", "G"}), regenerate("LEAD", "B", 7), a}));
    QVERIFY(dump(p) != original);
    auto u = mgl::undoTransaction(p, r);
    QVERIFY2(u.ok, describe(u.diagnostics).c_str());
    QCOMPARE(dump(p), original);
    QCOMPARE(u.afterRevision, r.beforeRevision);
    auto again = mgl::undoTransaction(p, r);
    QVERIFY(!again.ok && hasDiag(again.diagnostics, "mgl.tx.stale_revision"));
    QCOMPARE(dump(p), original);
    auto r1 = applyOk(p, tx(p, {a}));
    mgl::TxOp m = adjust("MEL");
    m.mute = true;
    applyOk(p, tx(p, {m}));
    const std::string now = dump(p);
    auto late = mgl::undoTransaction(p, r1);
    QVERIFY(!late.ok && hasDiag(late.diagnostics, "mgl.tx.stale_revision"));
    QCOMPARE(dump(p), now);
}

void TestMglTransaction::locksRefused() {
    {  // locked track
        auto p = project();
        track(p.score, "MEL")->locked = true;
        expectRefused(p, tx(p, {::replaceMotif("T", {"D5"}, {"1/4"})}), "mgl.tx.locked_track", "/ops/0");
        mgl::TxOp m = adjust("MEL");
        m.mute = true;
        expectRefused(p, tx(p, {m}), "mgl.tx.locked_track", "/ops/0");
        track(p.score, "LEAD")->locked = true;
        expectRefused(p, tx(p, {regenerate("LEAD", "B", 1)}), "mgl.tx.locked_track", "/ops/0");
    }
    {  // locked section
        auto p = project();
        p.score.sections[1].locked = true;
        expectRefused(p, tx(p, {regenerate("LEAD", "B", 1)}), "mgl.tx.locked_section", "/ops/0");
        expectRefused(p, tx(p, {::replaceMotif("T", {"D5"}, {"1/4"})}), "mgl.tx.locked_section", "/ops/0");
    }
    {  // locked chord (score lock, not from the plan)
        auto p = project();
        p.score.chords[0].locked = true;
        expectRefused(p, tx(p, {::reviseChord("main", 1, {"Dm"})}), "mgl.tx.locked_chord", "/ops/0");
    }
}

void TestMglTransaction::locksPreserved() {
    auto p = project();
    Track* lead = track(p.score, "LEAD");
    QVERIFY(lead && lead->notes.size() > 2);
    lead->notes[1].locked = true;
    const Note keep = lead->notes[1];
    Track* bass = track(p.score, "BASS");
    bass->notes[0].locked = true;
    const Note keepBass = bass->notes[0];
    mgl::TxOp a = adjust("BASS");
    a.transpose = -5;
    a.velocityOffset = 20;
    applyOk(p, tx(p, {regenerate("LEAD", "B", 1234), a}));
    const auto ln = notesOf(p.score, "LEAD");
    QVERIFY(std::find(ln.begin(), ln.end(), keep) != ln.end());
    for (const auto& n : ln)
        if (n.id != keep.id && n.pitch == keep.pitch) QVERIFY(!(n.start < keep.end() && keep.start < n.end()));
    const auto bn = notesOf(p.score, "BASS");
    QVERIFY(std::find(bn.begin(), bn.end(), keepBass) != bn.end());
    QVERIFY(!hasErrors(validateComposition(p.score)));
}

void TestMglTransaction::timelineMismatch() {
    auto p = project();
    p.score.timeMap.setTempo(0, 90.0);  // the score no longer matches the plan's TEMPO 100
    expectRefused(p, tx(p, {regenerate("LEAD", "B", 1)}), "mgl.tx.timeline_mismatch", "/ops/0");
    expectRefused(p, tx(p, {::reviseChord("main", 1, {"Dm"})}), "mgl.tx.timeline_mismatch", "/ops/0");
    expectRefused(p, tx(p, {::replaceMotif("T", {"D5"}, {"1/4"})}), "mgl.tx.timeline_mismatch", "/ops/0");
}

void TestMglTransaction::jsonRoundtripAndNegatives() {
    auto p = project();
    mgl::TxOp a = adjust("BASS");
    a.program = 40;
    a.mute = false;
    a.transpose = -3;
    mgl::TxOp rr = regenerate("LEAD", "", 77);
    rr.section.reset();
    rr.from = 3;
    rr.to = 4;
    mgl::TxOp im;
    im.kind = mgl::TxOpKind::ReplaceMotif;
    im.theme = "T";
    im.intervals = mgl::IntervalMotif{"C5", {2, std::nullopt, -4}};
    im.rhythm = {mgl::Duration::parse("1/8").value(), mgl::Duration::parse("1/8").value(), mgl::Duration::parse("1/4").value(), mgl::Duration::parse("1/2").value()};
    const auto t = tx(p, {::replaceMotif("T", {"D5", "r"}, {"1/2", "1/2"}), ::reviseChord("main", 1, {"Dm", "G"}), rr, a, im});
    const std::string text = mgl::transactionToJson(t).dump(2);
    auto loaded = mgl::loadTransactionJson(text);
    QVERIFY2(loaded.ok(), describe(loaded.diagnostics).c_str());
    QCOMPARE(mgl::transactionToJson(*loaded.transaction).dump(2), text);
    auto r = mgl::applyTransaction(p, *loaded.transaction);
    QVERIFY2(r.ok, describe(r.diagnostics).c_str());
    auto j = Json::parse(readFile(fixture("transaction/cases.json")));
    QVERIFY(j.ok());
    for (const auto& c : j.value()["cases"].asArray()) {
        auto l = mgl::loadTransactionJson(c["json"].asString());
        QVERIFY2(!l.ok(), c["name"].asString().c_str());
        QVERIFY2(hasDiag(l.diagnostics, c["code"].asString()), (c["name"].asString() + "\n" + describe(l.diagnostics)).c_str());
    }
    std::string many = R"({"mgl_patch":1,"base_revision":"r1-x","ops":[)";
    for (int i = 0; i < 257; ++i) many += std::string(i ? "," : "") + R"({"op":"adjust_track","track":"A","mute":true})";
    many += "]}";
    auto l = mgl::loadTransactionJson(many);
    QVERIFY(!l.ok() && hasDiag(l.diagnostics, "mgl.tx.schema.too_many_ops"));
}

void TestMglTransaction::randomTransactionsProperty() {
    std::mt19937 rng(1590);
    const auto base = project();
    QElapsedTimer timer;
    timer.start();
    int applied = 0, refused = 0;
    for (int iter = 0; iter < 60; ++iter) {
        auto p = base;
        Track* lead = track(p.score, "LEAD");
        const std::size_t li = rng() % lead->notes.size();
        lead->notes[li].locked = true;
        const Note locked = lead->notes[li];
        if (rng() % 4 == 0) p.score.sections[rng() % 2].locked = true;
        std::vector<mgl::TxOp> ops;
        const int n = 1 + static_cast<int>(rng() % 4);
        for (int k = 0; k < n; ++k) {
            switch (rng() % 6) {
            case 0: ops.push_back(::replaceMotif("T", {"E5", "G5", "r"}, {"1/4", "1/4", "1/2"})); break;
            case 1: ops.push_back(::reviseChord("main", 1 + static_cast<int>(rng() % 3), {"F"})); break;
            case 2: ops.push_back(regenerate("LEAD", rng() % 3 ? "B" : "A", rng() % 1000)); break;
            case 3: ops.push_back(regenerate("BASS", rng() % 2 ? "A" : "B", rng() % 1000)); break;
            case 4: { mgl::TxOp a = adjust("BASS"); a.transpose = static_cast<int>(rng() % 25) - 12; a.velocityOffset = static_cast<int>(rng() % 41) - 20; ops.push_back(a); break; }
            default: { mgl::TxOp a = adjust(rng() % 2 ? "LEAD" : "MEL"); a.program = static_cast<int>(rng() % 128); ops.push_back(a); break; }
            }
        }
        const std::string before = dump(p);
        auto r = mgl::applyTransaction(p, tx(p, ops));
        if (!r.ok) {
            ++refused;
            QCOMPARE(dump(p), before);
            continue;
        }
        ++applied;
        const auto ln = notesOf(p.score, "LEAD");
        QVERIFY(std::find(ln.begin(), ln.end(), locked) != ln.end());
        QVERIFY(!hasErrors(validateComposition(p.score)));
        auto u = mgl::undoTransaction(p, r);
        QVERIFY(u.ok);
        QCOMPARE(dump(p), before);
    }
    QVERIFY(applied > 10 && refused > 5);
    qInfo("random transactions: %d applied, %d refused, %lld ms", applied, refused, static_cast<long long>(timer.elapsed()));
    auto p = base;
    mgl::TxOp a = adjust("BASS");
    a.program = 40;
    QElapsedTimer one;
    one.start();
    applyOk(p, tx(p, {::replaceMotif("T", {"D5", "F5"}, {"1/2", "1/2"}), ::reviseChord("main", 1, {"Dm", "G"}), regenerate("LEAD", "B", 7), a}));
    qInfo("4-operation transaction: %lld ms", static_cast<long long>(one.elapsed()));
    QVERIFY(one.elapsed() < 1000);
}

// MG-617: replace_motif re-tiles exactly the sections that play the theme, including IN <SECTION> { THEME } overrides,
// through the same lock-checked region replacement; engine sections and other themes are untouched.
void TestMglTransaction::replaceMotifRetilesOverrideTheme() {
    mgl::Project p;
    auto parsed = mgl::parseText("MGL 1\nKEY C_MAJOR\nTEMPO 100\nSECTION VERSE 2 BARS\nSECTION CHORUS 2 BARS\nHARMONY { C | F | G | C }\n"
                                 "THEME V { MOTIF C5 D5 E5 D5; RHYTHM 1/4 1/4 1/4 1/4 }\nTHEME H { MOTIF G5 E5 C5 A5; RHYTHM 1/4 1/4 1/4 1/4 }\n"
                                 "TRACK VOX { ROLE LEAD; THEME V; IN CHORUS { THEME H } }\n"
                                 "TRACK LOW { ENGINE bass_octave; ROLE BASS; REGISTER C2..C3; IN CHORUS { THEME V } }\n");
    QVERIFY2(parsed.ok(), describe(parsed.diagnostics).c_str());
    p.plan = *parsed.document;
    mgl::CompileOptions o;
    o.seed = 2;
    auto c = mgl::compile(p.plan, o);
    QVERIFY2(c.ok(), describe(c.diagnostics).c_str());
    p.score = *c.composition;
    const Tick chorus = p.score.timeMap.barToTick(2);
    const auto voxBefore = notesOf(p.score, "VOX");
    const auto lowBefore = notesOf(p.score, "LOW");
    applyOk(p, tx(p, {::replaceMotif("H", {"A5", "A5", "B5", "C6"}, {"1/4", "1/4", "1/4", "1/4"})}));
    std::vector<int> verse, hook;
    for (const auto& n : notesOf(p.score, "VOX")) (n.start < chorus ? verse : hook).push_back(n.pitch);
    QCOMPARE(hook, (std::vector<int>{81, 81, 83, 84, 81, 81, 83, 84}));
    QCOMPARE(verse, (std::vector<int>{72, 74, 76, 74, 72, 74, 76, 74}));
    QCOMPARE(notesOf(p.score, "LOW").size(), lowBefore.size());
    for (std::size_t i = 0; i < lowBefore.size(); ++i) QVERIFY(sameMusic(notesOf(p.score, "LOW")[i], lowBefore[i]));
    // V is the track theme of VOX (verse) and the override theme of LOW (chorus): both regions follow, LOW's engine verse stays
    applyOk(p, tx(p, {::replaceMotif("V", {"E5", "E5", "E5", "E5"}, {"1/4", "1/4", "1/4", "1/4"})}));
    for (const auto& n : notesOf(p.score, "VOX"))
        if (n.start < chorus) QCOMPARE(n.pitch, 76);
    std::size_t lowChorus = 0;
    for (const auto& n : notesOf(p.score, "LOW")) {
        if (n.start >= chorus) { QCOMPARE(n.pitch, 76); ++lowChorus; }
        else QVERIFY(std::any_of(lowBefore.begin(), lowBefore.end(), [&](const Note& b) { return sameMusic(b, n); }));
    }
    QCOMPARE(lowChorus, std::size_t(8));
    QVERIFY(voxBefore.size() == notesOf(p.score, "VOX").size());
}

MG_QTEST_GUILESS_MAIN(test_mgl_transaction, TestMglTransaction)
#include "test_mgl_transaction.moc"
