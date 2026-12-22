// MG-204 music theorist: explained harmony review linked to bars and chords, exceptions, cadence goals, tonal target,
// lock-respecting proposals through the MG-202 state, optional provider commentary (scripted mock only).
// Fixture: tests/fixtures/orchestration/theorist_project.mgl (original; planted events listed in its header). Bars
// are recomputed independently from chord start ticks (PPQ 96, 4/4 = 384 ticks per bar).
#include "mg_test_main.h"
#include <QtTest>

#include <QFile>

#include <algorithm>
#include <string>
#include <vector>

#include "midigenesis/ai/provider.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/orchestration/state.h"
#include "midigenesis/orchestration/theorist.h"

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
mgl::Project fixtureProject() { return projectFrom(readFile(QStringLiteral(MG_FIXTURE_DIR) + "/orchestration/theorist_project.mgl")); }
std::unique_ptr<orch::CompositionState> makeState(std::vector<orch::IntentConstraint> cs = {}) {
    auto r = orch::CompositionState::create(fixtureProject(), std::move(cs));
    if (!r.ok()) qFatal("create: %s", r.error.message.c_str());
    return std::move(r.state);
}
const orch::TheoryFinding* findCode(const orch::TheoryReview& r, const std::string& code, int bar = -1) {
    for (const auto& f : r.findings)
        if (f.code == code && (bar < 0 || f.bar == bar)) return &f;
    return nullptr;
}
int barOf(const Composition& c, std::size_t chordIndex) { return static_cast<int>(c.chords[chordIndex].start / 384) + 1; }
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

class TestOrchTheorist : public QObject {
    Q_OBJECT
private slots:
    void everyFindingLinkedToBarAndChord();
    void analysisRomanAndFunction();
    void secondaryDominantException();
    void borrowedChordException();
    void retrogressionFlagged();
    void nonDiatonicSuggested();
    void cadenceGoalMissed();
    void tonalTarget();
    void openEndingException();
    void keyChangeAware();
    void cleanProgression();
    void lockedChordNotProposed();
    void proposalThroughState();
    void deterministicAndJson();
    void providerCommentary();
    void staticHarmonyFinding();
    void commentaryLengthLimit();
};

void TestOrchTheorist::everyFindingLinkedToBarAndChord() {
    auto st = makeState();
    const auto snap = st->current();
    const auto r = orch::reviewHarmony(*snap);
    QCOMPARE(r.chords.size(), snap->project.score.chords.size());
    QVERIFY(!r.findings.empty());
    for (const auto& f : r.findings) {
        QVERIFY(f.chordIndex < snap->project.score.chords.size());
        QCOMPARE(f.bar, barOf(snap->project.score, f.chordIndex));
        QCOMPARE(f.chord, snap->project.score.chords[f.chordIndex].symbol);
        QVERIFY(!f.roman.empty());
        QVERIFY(!f.key.empty());
        QVERIFY2(f.explanation.find(f.chord) != std::string::npos, f.explanation.c_str());
        QVERIFY2(f.explanation.find(std::to_string(f.bar)) != std::string::npos, f.explanation.c_str());
        if (f.exception) QVERIFY(!f.exceptionReason.empty());
        QVERIFY(f.section == "A" || f.section == "B");
    }
    for (std::size_t i = 1; i < r.findings.size(); ++i) QVERIFY(r.findings[i - 1].bar <= r.findings[i].bar);
    QCOMPARE(r.provenance.source, orch::ProvenanceSource::Offline);
}

void TestOrchTheorist::analysisRomanAndFunction() {
    auto st = makeState();
    const auto r = orch::reviewHarmony(*st->current());
    auto at = [&](int bar) {
        orch::ChordAnalysis none;
        none.roman = "missing";
        for (const auto& a : r.chords)
            if (a.bar == bar) return a;
        return none;
    };
    QCOMPARE(at(1).roman, std::string("I"));
    QCOMPARE(at(1).function, std::string("tonic"));
    QCOMPARE(at(3).roman, std::string("vi"));
    QCOMPARE(at(5).roman, std::string("V"));
    QCOMPARE(at(5).function, std::string("dominant"));
    QCOMPARE(at(6).function, std::string("predominant"));
    QCOMPARE(at(9).roman, std::string("IV"));
    QCOMPARE(at(1).key, std::string("G major"));
}

void TestOrchTheorist::secondaryDominantException() {
    auto st = makeState();
    const auto r = orch::reviewHarmony(*st->current());
    const auto* f = findCode(r, "theory.secondary_dominant", 2);
    QVERIFY(f);
    QVERIFY(f->exception);
    QCOMPARE(f->roman, std::string("V7/vi"));
    QCOMPARE(f->severity, orch::FindingSeverity::Info);
    QVERIFY(f->explanation.find("Em") != std::string::npos);
    QVERIFY(f->suggestion.empty());
    QVERIFY(!findCode(r, "theory.non_diatonic", 2));
}

void TestOrchTheorist::borrowedChordException() {
    auto st = makeState();
    const auto r = orch::reviewHarmony(*st->current());
    const auto* f = findCode(r, "theory.borrowed_chord", 4);
    QVERIFY(f);
    QVERIFY(f->exception);
    QCOMPARE(f->roman, std::string("iv"));
    QVERIFY(f->exceptionReason.find("minor") != std::string::npos);
}

void TestOrchTheorist::retrogressionFlagged() {
    auto st = makeState();
    const auto r = orch::reviewHarmony(*st->current());
    const auto* f = findCode(r, "theory.retrogression", 6);
    QVERIFY(f);
    QCOMPARE(f->severity, orch::FindingSeverity::Warning);
    QCOMPARE(f->suggestion, std::string("G"));
    QVERIFY(f->explanation.find("bar 5") != std::string::npos);
}

void TestOrchTheorist::nonDiatonicSuggested() {
    auto st = makeState();
    const auto r = orch::reviewHarmony(*st->current());
    const auto* f = findCode(r, "theory.non_diatonic", 7);
    QVERIFY(f);
    QCOMPARE(f->chord, std::string("Ab"));
    QCOMPARE(f->roman, std::string("bII"));
    QCOMPARE(f->function, std::string("chromatic"));
    QCOMPARE(f->suggestion, std::string("G"));
    QVERIFY(!f->exception);
}

void TestOrchTheorist::cadenceGoalMissed() {
    auto st = makeState();
    const auto r = orch::reviewHarmony(*st->current());
    const auto* f = findCode(r, "theory.cadence_goal_missed", 14);
    QVERIFY(f);
    QCOMPARE(f->section, std::string("B"));
    QVERIFY(f->explanation.find("authentic") != std::string::npos);
    QVERIFY(f->explanation.find("multiple of 4") != std::string::npos);
    // section A has no goal: its ending is reported as information only
    const auto* a = findCode(r, "theory.cadence", 8);
    QVERIFY(a);
    QCOMPARE(a->severity, orch::FindingSeverity::Info);
}

void TestOrchTheorist::tonalTarget() {
    auto st = makeState();
    const auto r = orch::reviewHarmony(*st->current());
    const auto* f = findCode(r, "theory.tonal_target", 14);
    QVERIFY(f);
    QCOMPARE(f->severity, orch::FindingSeverity::Warning);
    QCOMPARE(f->suggestion, std::string("G"));
    QVERIFY(!f->exception);
    orch::TheoryOptions o;
    o.expectTonicEnding = false;
    QVERIFY(!findCode(orch::reviewHarmony(*st->current(), o), "theory.tonal_target"));
    orch::TheoryOptions capped;
    capped.maxFindings = 2;
    const auto t = orch::reviewHarmony(*st->current(), capped);
    QCOMPARE(t.findings.size(), std::size_t(2));
    QVERIFY(t.truncated);
}

void TestOrchTheorist::openEndingException() {
    orch::IntentConstraint c;
    c.id = "ending";
    c.kind = orch::ConstraintKind::Harmony;
    c.value = "open ending on the subdominant";
    c.hard = true;
    auto st = makeState({c});
    const auto r = orch::reviewHarmony(*st->current());
    const auto* f = findCode(r, "theory.tonal_target", 14);
    QVERIFY(f);
    QVERIFY(f->exception);
    QVERIFY(f->exceptionReason.find("ending") != std::string::npos);
    QVERIFY(f->suggestion.empty());
}

void TestOrchTheorist::keyChangeAware() {
    // A7 after a modulation to D major is its V7 (diatonic); the same chord in G major would be V7/V.
    const auto p = projectFrom("MGL 1\nPPQ 96\nKEY G_MAJOR\nSECTION A 6 BARS\nHARMONY { G | C | D | G | A7 | D ; MODULATE D_MAJOR AT BAR 5 }\n"
                               "TRACK PADS { ENGINE pad_voice_led; ROLE pad }\n");
    auto created = orch::CompositionState::create(p);
    QVERIFY(created.ok());
    const auto r = orch::reviewHarmony(*created.state->current());
    const auto it = std::find_if(r.chords.begin(), r.chords.end(), [](const orch::ChordAnalysis& a) { return a.bar == 5; });
    QVERIFY(it != r.chords.end());
    QCOMPARE(it->key, std::string("D major"));
    QCOMPARE(it->roman, std::string("V7"));
    QVERIFY(it->diatonic);
    QVERIFY(!findCode(r, "theory.non_diatonic", 5));
    QVERIFY(!findCode(r, "theory.secondary_dominant", 5));
    QVERIFY(findCode(r, "theory.tonal_target_met", 6));
}

void TestOrchTheorist::cleanProgression() {
    const auto p = projectFrom("MGL 1\nPPQ 96\nKEY C_MAJOR\nSECTION A 4 BARS\nHARMONY { I | IV | V | I ; CADENCE AUTHENTIC }\nTRACK PADS { ENGINE pad_voice_led; ROLE pad }\n");
    auto created = orch::CompositionState::create(p);
    QVERIFY(created.ok());
    const auto r = orch::reviewHarmony(*created.state->current());
    QCOMPARE(r.warnings, 0);
    QCOMPARE(r.exceptions, 0);
    QVERIFY(findCode(r, "theory.tonal_target_met", 4));
    const auto* cad = findCode(r, "theory.cadence", 4);
    QVERIFY(cad);
    QVERIFY(cad->explanation.find("authentic") != std::string::npos);
    QVERIFY(!orch::theoristProposal(r, *created.state->current()).has_value());
}

void TestOrchTheorist::lockedChordNotProposed() {
    auto st = makeState();
    orch::LockEdit e;
    e.target = orch::LockTarget::Chord;
    e.chordIndex = 6;  // Ab, bar 7
    auto req = orch::requestOn(*st->current(), "user", orch::ChangeKind::LockUpdate);
    req.lockEdits = {e};
    auto s = st->stage(req);
    QVERIFY(s.ok());
    QVERIFY(st->approve({s.pending->id, s.pending->baseRevision, "user"}).ok());
    const auto r = orch::reviewHarmony(*st->current());
    const auto* f = findCode(r, "theory.non_diatonic", 7);
    QVERIFY(f);
    QVERIFY(f->locked);
    QVERIFY(f->suggestion.empty());
    QVERIFY(f->explanation.find("locked") != std::string::npos);
    auto prop = orch::theoristProposal(r, *st->current());
    QVERIFY(prop.has_value());
    for (const auto& op : prop->transaction.ops) QVERIFY(!(op.harmony == "verse" && op.bar == 7));
    auto staged = st->stage(*prop);
    QVERIFY2(staged.ok(), (staged.error.code + " " + staged.error.message + "\n" + describe(staged.error.diagnostics)).c_str());
}

void TestOrchTheorist::proposalThroughState() {
    auto st = makeState();
    const auto before = st->current();
    const auto r = orch::reviewHarmony(*before);
    auto prop = orch::theoristProposal(r, *before);
    QVERIFY(prop.has_value());
    QCOMPARE(prop->author, std::string("music_theorist"));
    QCOMPARE(prop->kind, orch::ChangeKind::Transaction);
    QVERIFY(!prop->rationale.empty());
    for (const auto& op : prop->transaction.ops) QCOMPARE(op.kind, mgl::TxOpKind::ReviseChord);
    auto s = st->stage(*prop);
    QVERIFY2(s.ok(), (s.error.code + " " + s.error.message + "\n" + describe(s.error.diagnostics)).c_str());
    QCOMPARE(st->current().get(), before.get());  // nothing applied before approval
    auto c = st->approve({s.pending->id, s.pending->baseRevision, "user"});
    QVERIFY(c.ok());
    const auto after = orch::reviewHarmony(*c.snapshot);
    QVERIFY(after.warnings < r.warnings);
    QVERIFY(!findCode(after, "theory.retrogression", 6));
    QVERIFY(!findCode(after, "theory.non_diatonic", 7));
    QVERIFY(findCode(after, "theory.tonal_target_met"));
    // the exceptions are kept: the theorist does not "fix" explained departures
    QVERIFY(findCode(after, "theory.secondary_dominant", 2));
    QVERIFY(findCode(after, "theory.borrowed_chord", 4));
}

void TestOrchTheorist::deterministicAndJson() {
    auto st = makeState();
    const auto a = orch::theoryReviewToJson(orch::reviewHarmony(*st->current())).dump();
    const auto b = orch::theoryReviewToJson(orch::reviewHarmony(*st->current())).dump();
    QCOMPARE(a, b);
    const auto j = Json::parse(a);
    QVERIFY(j.ok());
    QVERIFY(j.value()["findings"].isArray());
    QCOMPARE(j.value()["provenance"]["source"].asString(), std::string("offline"));
}

void TestOrchTheorist::providerCommentary() {
    auto st = makeState();
    {
        ai::ScriptedModelProvider mock("scripted-theory", mockCaps(), {okText(R"({"commentary":"Colourful middle, but the ending avoids the tonic."})")});
        orch::RoleContext ctx;
        ctx.provider = &mock;
        const auto r = orch::reviewHarmony(*st->current(), {}, ctx);
        QCOMPARE(mock.calls(), 1);
        QCOMPARE(r.commentary, std::string("Colourful middle, but the ending avoids the tonic."));
        QCOMPARE(r.provenance.source, orch::ProvenanceSource::Mock);
        QVERIFY(r.provenance.label().find("not a real model") != std::string::npos);
        // the request carries symbolic findings only
        const auto& req = mock.lastRequest();
        QVERIFY(Json::parse(req.turns.front().text).ok());
        QVERIFY(!orch::promptMinimizationViolation(req, ctx.budget).has_value());
        // findings are identical with and without the provider
        QCOMPARE(r.findings.size(), orch::reviewHarmony(*st->current()).findings.size());
    }
    for (const char* bad : {"not json", R"({"commentary": 5})", R"({"commentary":"in the style of a famous band"})"}) {
        ai::ScriptedModelProvider mock("scripted-theory", mockCaps(), {okText(bad)});
        orch::RoleContext ctx;
        ctx.provider = &mock;
        const auto r = orch::reviewHarmony(*st->current(), {}, ctx);
        QVERIFY(r.commentary.empty());
        QCOMPARE(r.provenance.source, orch::ProvenanceSource::Offline);
        QVERIFY(!r.provenance.fallbackReason.empty());
    }
}

// MG-3075 (AC-1): theory.static_harmony on the fixture (IV | IV holds at bars 9-10 and 13-14) and on a planted hold.
void TestOrchTheorist::staticHarmonyFinding() {
    auto st = makeState();
    const auto snap = st->current();
    const auto defaults = orch::reviewHarmony(*snap);
    auto statics = [](const orch::TheoryReview& r) {
        std::vector<const orch::TheoryFinding*> out;
        for (const auto& f : r.findings)
            if (f.code == "theory.static_harmony") out.push_back(&f);
        return out;
    };
    QVERIFY(statics(defaults).empty());
    orch::TheoryOptions two;
    two.staticBars = 2;
    QVERIFY(statics(orch::reviewHarmony(*snap, two)).empty());  // a hold equal to the limit is not reported
    orch::TheoryOptions one;
    one.staticBars = 1;
    const auto low = orch::reviewHarmony(*snap, one);
    const auto found = statics(low);
    QCOMPARE(found.size(), std::size_t(2));
    const int bars[2] = {9, 13};
    const char* ranges[2] = {"bars 9-10", "bars 13-14"};
    for (std::size_t i = 0; i < 2; ++i) {
        const auto& f = *found[i];
        QCOMPARE(f.bar, bars[i]);
        QCOMPARE(f.chord, std::string("C"));
        QCOMPARE(f.bar, barOf(snap->project.score, f.chordIndex));
        QCOMPARE(f.severity, orch::FindingSeverity::Info);
        QVERIFY(!f.exception);
        QVERIFY2(f.explanation.find("held for 2 bars") != std::string::npos, f.explanation.c_str());
        QVERIFY2(f.explanation.find(ranges[i]) != std::string::npos, f.explanation.c_str());
    }
    QCOMPARE(low.warnings, defaults.warnings);  // information notes are not counted as warnings
    QCOMPARE(low.findings.size(), defaults.findings.size() + 2);

    // planted: one chord held for 9 bars (reported under the default limit of 8), then for 8 bars (not reported)
    auto planted = [](int bars) {
        std::string prog;
        for (int b = 0; b < bars; ++b) prog += (b ? " | " : "") + std::string("G");
        prog += " | D | G";
        const std::string text = "MGL 1\nCOMPOSITION \"Static hold\"\nPPQ 96\nTEMPO 90\nKEY G_MAJOR\nMETER 4/4\nSECTION A " +
                                 std::to_string(bars + 2) + " BARS { HARMONY hold }\nHARMONY hold { " + prog +
                                 " }\nTRACK PADS { ENGINE pad_voice_led; ROLE pad }\n";
        auto r = orch::CompositionState::create(projectFrom(text));
        if (!r.ok()) qFatal("create: %s", r.error.message.c_str());
        return orch::reviewHarmony(*r.state->current());
    };
    const auto nine = planted(9);
    const auto nineFound = statics(nine);
    QCOMPARE(nineFound.size(), std::size_t(1));
    QCOMPARE(nineFound[0]->bar, 1);
    QCOMPARE(nineFound[0]->chord, std::string("G"));
    QVERIFY2(nineFound[0]->explanation.find("held for 9 bars") != std::string::npos, nineFound[0]->explanation.c_str());
    QVERIFY2(nineFound[0]->explanation.find("bars 1-9") != std::string::npos, nineFound[0]->explanation.c_str());
    QVERIFY(statics(planted(8)).empty());
}

// MG-3075 (AC-2): the 600-character commentary limit (bytes of an ASCII answer) with a planted 600 and 601.
void TestOrchTheorist::commentaryLengthLimit() {
    auto st = makeState();
    const auto offline = orch::reviewHarmony(*st->current());
    for (const std::size_t len : {std::size_t(600), std::size_t(601)}) {
        const std::string text(len, 'a');
        ai::ScriptedModelProvider mock("scripted-theory", mockCaps(), {okText(R"({"commentary":")" + text + R"("})")});
        orch::RoleContext ctx;
        ctx.provider = &mock;
        const auto r = orch::reviewHarmony(*st->current(), {}, ctx);
        QCOMPARE(mock.calls(), 1);
        QCOMPARE(r.findings.size(), offline.findings.size());
        QCOMPARE(orch::theoryReviewToJson(r)["findings"].dump(), orch::theoryReviewToJson(offline)["findings"].dump());
        if (len == 600) {
            QCOMPARE(r.commentary, text);
            QCOMPARE(r.provenance.source, orch::ProvenanceSource::Mock);
        } else {
            QVERIFY(r.commentary.empty());
            QCOMPARE(r.provenance.source, orch::ProvenanceSource::Offline);
            QCOMPARE(r.provenance.fallbackReason, std::string("invalid commentary"));
        }
    }
}

MG_QTEST_GUILESS_MAIN(test_orch_theorist, TestOrchTheorist)
#include "test_orch_theorist.moc"
