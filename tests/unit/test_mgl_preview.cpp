// MG-160 MGL preview and dry run: resource estimate, semantic diff and diagnostics without executing generation.
// Acceptance: no score mutation during preview; bounded compile time. Estimates for the fixture plans are hand-computed
// (see comments); a counting generator registry proves that no generator runs. Slots are defined out of line.
#include "mg_test_main.h"
#include <QtTest>

#include <QElapsedTimer>
#include <QFile>

#include <algorithm>
#include <atomic>
#include <random>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/score.h"
#include "midigenesis/generators/math.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/mgl/preview.h"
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
mgl::Document parseOk(const std::string& text) {
    auto r = mgl::parseAny(text);
    if (!r.ok()) qFatal("parse: %s", describe(r.diagnostics).c_str());
    return *r.document;
}
mgl::Document fixtureDoc(const QString& rel) { return parseOk(readFile(fixture(rel))); }
std::atomic<int> gCalls{0};
// Same catalog (ids, roles, parameters) as the built-in registry, but every strategy only counts its invocations.
const gen::GeneratorRegistry& countingRegistry() {
    static const gen::GeneratorRegistry reg = [] {
        gen::GeneratorRegistry r;
        for (const auto& info : gen::GeneratorRegistry::builtin().list(true))
            (void)r.add(info, [](const gen::StrategyInput&, RandomStream&) -> Result<std::vector<Note>> { ++gCalls; return std::vector<Note>{}; });
        return r;
    }();
    return reg;
}
mgl::PreviewOptions countingOptions(const Composition* base = nullptr) {
    mgl::PreviewOptions o;
    o.registry = &countingRegistry();
    o.base = base;
    return o;
}
Composition compiled(const mgl::Document& d, std::uint64_t seed = 3) {
    mgl::CompileOptions o;
    o.seed = seed;
    auto r = mgl::compile(d, o);
    if (!r.ok()) qFatal("compile: %s", describe(r.diagnostics).c_str());
    return *r.composition;
}
bool hasDiag(const std::vector<mgl::Diagnostic>& ds, const std::string& code) {
    return std::any_of(ds.begin(), ds.end(), [&](const mgl::Diagnostic& d) { return d.code == code; });
}
std::string firstError(const std::vector<mgl::Diagnostic>& ds) {
    for (const auto& d : ds)
        if (d.severity == mgl::Severity::Error) return d.code + "@" + d.path;
    return {};
}
std::size_t countKind(const mgl::PreviewReport& r, const std::string& kind, const std::string& detail = {}) {
    return static_cast<std::size_t>(std::count_if(r.changes.begin(), r.changes.end(),
                                                   [&](const mgl::PlannedChange& c) { return c.kind == kind && (detail.empty() || c.detail == detail); }));
}
std::string dump(const mgl::Project& p) { return mgl::dumpCanonical(p.plan) + "\n" + toJson(p.score).dump(); }
mgl::TxOp op(mgl::TxOpKind k) {
    mgl::TxOp o;
    o.kind = k;
    return o;
}
}  // namespace

class TestMglPreview : public QObject {
    Q_OBJECT
private slots:
    void countingRegistryCounts();
    void exactEstimate();
    void projectEstimate();
    void overrideThemeEstimate();
    void invalidPlansReportCompileCodes();
    void baseDiff();
    void baseLockConflictsMatchCompile();
    void upperBoundHolds();
    void tooLarge();
    void edgeCases();
    void dryRunMatchesApply();
    void dryRunRandomTransactions();
    void boundedTime();
};

void TestMglPreview::countingRegistryCounts() {
    gCalls = 0;
    mgl::CompileOptions o;
    o.registry = &countingRegistry();
    auto r = mgl::compile(fixtureDoc("transaction/project.mgl"), o);
    QVERIFY2(r.ok(), describe(r.diagnostics).c_str());
    QCOMPARE(gCalls.load(), 3);  // BASS in A and B, LEAD in B: proves the counter observes generation
    gCalls = 0;
}

void TestMglPreview::exactEstimate() {
    gCalls = 0;
    const auto d = fixtureDoc("compile/exact.mgl");
    const std::string before = mgl::dumpCanonical(d);
    auto r = mgl::previewCompile(d, countingOptions());
    QVERIFY2(r.ok, describe(r.diagnostics).c_str());
    QCOMPARE(gCalls.load(), 0);
    QCOMPARE(mgl::dumpCanonical(d), before);
    // hand-computed: 3 bars (2 of 4/4 + 1 of 3/4 at PPQ 96) = 1056 ticks = 11 quarters at 100 BPM = 6.6 s
    const auto& e = r.estimate;
    QCOMPARE(e.bars, 3);
    QCOMPARE(e.ticks, Tick(1056));
    QVERIFY(std::abs(e.seconds - 6.6) < 1e-9);
    QCOMPARE(e.tracks, std::size_t(2));
    QCOMPARE(e.sections, std::size_t(2));
    QCOMPARE(e.activeCells, std::size_t(3));  // MEL in A and B, PAD in B
    QCOMPARE(e.engineCells, std::size_t(0));
    QCOMPARE(e.themeCells, std::size_t(2));
    QCOMPARE(e.mutedCells, std::size_t(0));
    QCOMPARE(e.chords, std::size_t(3));
    QCOMPARE(e.patchOps, std::size_t(1));
    QCOMPARE(e.noteOps, std::size_t(1));
    QCOMPARE(e.themeNotes, std::size_t(8));  // 6 in A (last E5 cut) + 2 in B, as in the MG-157 oracle
    QCOMPARE(e.engineNoteUpperBound, std::size_t(0));
    QCOMPARE(e.noteUpperBound, std::size_t(9));
    QVERIFY(e.withinLimits);
    QCOMPARE(countKind(r, "retile"), std::size_t(2));
    QCOMPARE(countKind(r, "regenerate"), std::size_t(0));
}

void TestMglPreview::projectEstimate() {
    gCalls = 0;
    auto r = mgl::previewCompile(fixtureDoc("transaction/project.mgl"), countingOptions());
    QVERIFY2(r.ok, describe(r.diagnostics).c_str());
    QCOMPARE(gCalls.load(), 0);
    // hand-computed: 4 bars of 4/4 at PPQ 96 = 1536 ticks = 16 quarters at 100 BPM = 9.6 s; cells MEL A,B (theme),
    // BASS A,B and LEAD B (engine); engine beats 8 + 8 + 8 = 24 -> bound 24 x 32 = 768; theme T = 3 notes per bar x 4 = 12
    const auto& e = r.estimate;
    QCOMPARE(e.bars, 4);
    QCOMPARE(e.ticks, Tick(1536));
    QVERIFY(std::abs(e.seconds - 9.6) < 1e-9);
    QCOMPARE(e.activeCells, std::size_t(5));
    QCOMPARE(e.engineCells, std::size_t(3));
    QCOMPARE(e.themeCells, std::size_t(2));
    QCOMPARE(e.chords, std::size_t(4));
    QCOMPARE(e.themeNotes, std::size_t(12));
    QCOMPARE(e.engineNoteUpperBound, std::size_t(768));
    QCOMPARE(e.noteUpperBound, std::size_t(780));
    QCOMPARE(countKind(r, "regenerate"), std::size_t(3));
    for (const auto& c : r.changes)
        if (c.kind == "regenerate" && c.track == "LEAD") { QCOMPARE(c.start, Tick(768)); QCOMPARE(c.end, Tick(1536)); QCOMPARE(c.engine, std::string("contour_arch")); }
}

// MG-617: IN <SECTION> { THEME ... } turns an engine cell into a theme cell and swaps the theme of a theme cell.
void TestMglPreview::overrideThemeEstimate() {
    gCalls = 0;
    const auto d = parseOk(R"MGL(MGL 1
KEY C_MAJOR
TEMPO 100
SECTION VERSE 2 BARS
SECTION CHORUS 2 BARS
HARMONY { C | F | G | C }
THEME V { MOTIF C5 D5 E5 D5; RHYTHM 1/4 1/4 1/4 1/4 }
THEME H { MOTIF G5 E5 C5 A5; RHYTHM 1/4 1/4 1/4 1/4 }
TRACK VOX { ROLE LEAD; THEME V; IN CHORUS { THEME H } }
TRACK LOW { ENGINE bass_octave; ROLE BASS; REGISTER C2..C3; IN CHORUS { THEME V } }
)MGL");
    auto r = mgl::previewCompile(d, countingOptions());
    QVERIFY2(r.ok, describe(r.diagnostics).c_str());
    QCOMPARE(gCalls.load(), 0);
    const auto& e = r.estimate;
    QCOMPARE(e.activeCells, std::size_t(4));
    QCOMPARE(e.engineCells, std::size_t(1));  // LOW in VERSE only
    QCOMPARE(e.themeCells, std::size_t(3));   // VOX VERSE (V), VOX CHORUS (H), LOW CHORUS (V)
    QCOMPARE(e.themeNotes, std::size_t(24));  // 4 notes per bar x 2 bars x 3 cells
    QCOMPARE(countKind(r, "retile"), std::size_t(3));
    QCOMPARE(countKind(r, "regenerate"), std::size_t(1));
    for (const auto& c : r.changes)
        if (c.kind == "regenerate") { QCOMPARE(c.track, std::string("LOW")); QCOMPARE(c.end, Tick(3840)); }  // default PPQ 480: 2 bars
}

void TestMglPreview::invalidPlansReportCompileCodes() {
    auto j = Json::parse(readFile(fixture("compile/cases.json")));
    QVERIFY(j.ok());
    for (const auto& c : j.value()["cases"].asArray()) {
        const auto d = parseOk(c["mgl"].asString());
        const auto p = mgl::previewCompile(d);
        const auto real = mgl::compile(d);
        // patch application errors need notes (MG-155 applies to a composition); the preview runs the static patch rules only
        const std::string code = c["code"].asString();
        if (code.rfind("mgl.patch.", 0) == 0 && code != "mgl.patch.region" && code != "mgl.patch.argument") continue;
        QVERIFY2(!p.ok, c["name"].asString().c_str());
        QVERIFY2(hasDiag(p.diagnostics, code), (c["name"].asString() + "\n" + describe(p.diagnostics)).c_str());
        QVERIFY(!real.ok());
    }
}

void TestMglPreview::baseDiff() {
    const auto d = fixtureDoc("transaction/project.mgl");
    const Composition base = compiled(d);
    const std::string baseJson = toJson(base).dump();
    gCalls = 0;
    {
        auto r = mgl::previewCompile(d, countingOptions(&base));
        QVERIFY2(r.ok, describe(r.diagnostics).c_str());
        QCOMPARE(countKind(r, "track"), std::size_t(0));
        QCOMPARE(countKind(r, "section"), std::size_t(0));
        QCOMPARE(countKind(r, "chords"), std::size_t(0));
        QCOMPARE(countKind(r, "regenerate"), std::size_t(3));
    }
    {
        auto e = d;
        e.tracks[1].program = 40;
        e.tracks.pop_back();  // LEAD removed
        e.sections[1].bars = 3;
        auto r = mgl::previewCompile(e, countingOptions(&base));
        QVERIFY2(r.ok, describe(r.diagnostics).c_str());
        QCOMPARE(countKind(r, "track", "changed"), std::size_t(1));
        QCOMPARE(countKind(r, "track", "removed"), std::size_t(1));
        QCOMPARE(countKind(r, "section", "changed"), std::size_t(1));
        QCOMPARE(countKind(r, "chords", "changed"), std::size_t(1));
        auto chordChange = std::find_if(r.changes.begin(), r.changes.end(), [](const mgl::PlannedChange& c) { return c.kind == "chords"; });
        QCOMPARE(chordChange->count, std::size_t(1));  // bar 5 adds harmony bar 3 (F); bars 1-4 keep their chords
    }
    QCOMPARE(gCalls.load(), 0);
    QCOMPARE(toJson(base).dump(), baseJson);
}

void TestMglPreview::baseLockConflictsMatchCompile() {
    const auto d = fixtureDoc("transaction/project.mgl");
    const Composition fresh = compiled(d);
    struct Case { std::string code; Composition base; mgl::Document plan; };
    std::vector<Case> cases;
    { Composition b = fresh; b.tracks[2].locked = true; auto p = d; p.tracks.pop_back(); cases.push_back({"mgl.compile.locked_track", b, p}); }
    { Composition b = fresh; b.sections[0].locked = true; auto p = d; p.sections[0].name = "AA"; cases.push_back({"mgl.compile.locked_section", b, p}); }
    { Composition b = fresh; b.chords[0].locked = true; auto p = d; p.harmonies[0].bars[0].chords = {"Dm"}; cases.push_back({"mgl.compile.locked_chord", b, p}); }
    { Composition b = fresh; auto p = d; p.ppq = 192; cases.push_back({"mgl.compile.timeline_mismatch", b, p}); }
    { Composition b = fresh; b.tracks[1].locked = true; cases.push_back({"", b, d}); }  // locked track kept: accepted
    for (const auto& c : cases) {
        const std::string before = toJson(c.base).dump();
        auto r = mgl::previewCompile(c.plan, countingOptions(&c.base));
        mgl::CompileOptions o;
        o.base = &c.base;
        auto real = mgl::compile(c.plan, o);
        QCOMPARE(r.ok, real.ok());
        if (!c.code.empty()) {
            QVERIFY2(hasDiag(r.diagnostics, c.code), (c.code + "\n" + describe(r.diagnostics)).c_str());
            QVERIFY(hasDiag(real.diagnostics, c.code));
        } else {
            QCOMPARE(countKind(r, "retain"), std::size_t(1));
            QVERIFY(std::none_of(r.changes.begin(), r.changes.end(), [](const mgl::PlannedChange& x) { return x.kind == "regenerate" && x.track == "BASS"; }));
        }
        QCOMPARE(toJson(c.base).dump(), before);
    }
    QCOMPARE(gCalls.load(), 0);
}

void TestMglPreview::upperBoundHolds() {
    std::vector<mgl::Document> plans = {fixtureDoc("compile/exact.mgl"), fixtureDoc("compile/reference.mgl"), fixtureDoc("arrangement/five_minute.mgl"),
                                        fixtureDoc("transaction/project.mgl")};
    const std::vector<std::pair<std::string, std::string>> engines = {
        {"bass_octave", "bass"}, {"contour_arch", "lead"}, {"contour_wave", "lead"}, {"comp_block", "piano"}, {"pad_voice_led", "pad"}, {"arp_up", "arpeggio"}, {"drums_rock", "drums"}};
    std::mt19937 rng(1600);
    for (int iter = 0; iter < 40; ++iter) {
        std::string t = "MGL 1\nTEMPO " + std::to_string(70 + rng() % 90) + "\nKEY D_MINOR\n";
        if (rng() % 3 == 0) t += "METER 7/8\n";
        const int ns = 1 + static_cast<int>(rng() % 3);
        for (int s = 0; s < ns; ++s) t += "SECTION S" + std::to_string(s) + " " + std::to_string(1 + rng() % 8) + " BARS { ENERGY 0." + std::to_string(1 + rng() % 9) + " }\n";
        t += "HARMONY { Dm | Bb | F | C }\n";
        const int nt = 1 + static_cast<int>(rng() % 5);
        for (int k = 0; k < nt; ++k) {
            const auto& e = engines[rng() % engines.size()];
            t += "TRACK T" + std::to_string(k) + " { ENGINE " + e.first + "; ROLE " + e.second + " }\n";
        }
        plans.push_back(parseOk(t));
    }
    for (const auto& d : plans) {
        auto p = mgl::previewCompile(d);
        QVERIFY2(p.ok, describe(p.diagnostics).c_str());
        auto c = mgl::compile(d);
        QVERIFY2(c.ok(), describe(c.diagnostics).c_str());
        std::size_t engineNotes = 0, total = 0;
        for (const auto& e : c.sourceMap.entries)
            if (e.kind == mgl::SourceKind::Notes && e.origin.rfind("theme:", 0) != 0 && e.origin != "patch") engineNotes += e.noteIds.size();
        for (const auto& tr : c.composition->tracks) total += tr.notes.size();
        QVERIFY2(engineNotes <= p.estimate.engineNoteUpperBound, (std::to_string(engineNotes) + " > " + std::to_string(p.estimate.engineNoteUpperBound)).c_str());
        QVERIFY(total <= p.estimate.noteUpperBound);
    }
}

void TestMglPreview::edgeCases() {
    gCalls = 0;
    auto five = mgl::previewCompile(fixtureDoc("arrangement/five_minute.mgl"), countingOptions());
    QVERIFY2(five.ok, describe(five.diagnostics).c_str());
    QCOMPARE(five.estimate.mutedCells, std::size_t(1));  // IN INTRO { MUTE } on DRUMS
    QCOMPARE(five.estimate.bars, 150);
    QVERIFY(std::none_of(five.changes.begin(), five.changes.end(), [](const mgl::PlannedChange& c) { return c.track == "STRINGS"; }));
    QVERIFY(std::none_of(five.changes.begin(), five.changes.end(), [](const mgl::PlannedChange& c) { return c.track == "DRUMS" && c.section == "INTRO"; }));
    auto empty = mgl::previewCompile(parseOk("MGL 1\nTEMPO 90\nTRACK A { ENGINE contour_arch }\n"), countingOptions());
    QVERIFY2(empty.ok, describe(empty.diagnostics).c_str());
    QCOMPARE(empty.estimate.bars, 0);
    QCOMPARE(empty.estimate.activeCells, std::size_t(0));
    QCOMPARE(empty.estimate.noteUpperBound, std::size_t(0));
    QCOMPARE(gCalls.load(), 0);
}

void TestMglPreview::tooLarge() {
    mgl::PreviewOptions o = countingOptions();
    o.limits.maxNotes = 100;
    auto r = mgl::previewCompile(fixtureDoc("transaction/project.mgl"), o);
    QVERIFY(!r.ok);
    QVERIFY(hasDiag(r.diagnostics, "mgl.preview.too_large"));
    QVERIFY(!r.estimate.withinLimits);
}

void TestMglPreview::dryRunMatchesApply() {
    const auto d = fixtureDoc("transaction/project.mgl");
    mgl::Project base{d, compiled(d)};
    auto replace = op(mgl::TxOpKind::ReplaceMotif);
    replace.theme = "T";
    replace.motif = {"D5", "F5"};
    replace.rhythm = {mgl::Duration::parse("1/2").value(), mgl::Duration::parse("1/2").value()};
    auto revise = op(mgl::TxOpKind::ReviseChord);
    revise.harmony = "main";
    revise.bar = 1;
    revise.chords = {"Dm", "G"};
    auto regen = op(mgl::TxOpKind::RegeneratePhrase);
    regen.track = "LEAD";
    regen.section = "B";
    regen.seed = 99;
    auto adj = op(mgl::TxOpKind::AdjustTrack);
    adj.track = "BASS";
    adj.program = 34;
    adj.transpose = 12;
    auto badBar = revise;
    badBar.bar = 3;
    auto lockedChord = revise;
    lockedChord.bar = 2;
    lockedChord.chords = {"Em"};
    auto noEngine = regen;
    noEngine.track = "MEL";
    noEngine.section = "A";
    auto inactive = regen;
    inactive.section = "A";
    struct Case { std::string name; mgl::Project project; std::vector<mgl::TxOp> ops; bool stale = false; };
    std::vector<Case> cases = {{"replace", base, {replace}}, {"revise", base, {revise}}, {"regen", base, {regen}}, {"adjust", base, {adj}},
                               {"all", base, {replace, revise, regen, adj}}, {"bar_range", base, {revise, badBar}}, {"locked_chord", base, {lockedChord}},
                               {"no_engine", base, {noEngine}}, {"inactive", base, {inactive}}, {"stale", base, {adj}, true}};
    { auto p = base; p.score.tracks[0].locked = true; cases.push_back({"locked_track", p, {replace}}); }
    { auto p = base; p.score.sections[1].locked = true; cases.push_back({"locked_section", p, {adj, regen}}); }
    { auto p = base; p.score.timeMap.setTempo(0, 90.0); cases.push_back({"timeline", p, {regen}}); }
    for (auto& c : cases) {
        mgl::Transaction tx{c.stale ? "r1-" + std::string(64, '0') : mgl::revisionOf(c.project), c.ops};
        const std::string before = dump(c.project);
        auto dry = mgl::previewTransaction(c.project, tx);
        QCOMPARE(dump(c.project), before);
        auto copy = c.project;
        auto real = mgl::applyTransaction(copy, tx);
        QVERIFY2(dry.ok == real.ok, c.name.c_str());
        QCOMPARE(firstError(dry.diagnostics), firstError(real.diagnostics));
        QCOMPARE(dry.revision, mgl::revisionOf(c.project));
        if (!real.ok) continue;
        QVERIFY2(dry.planPaths == real.diff.planPaths, c.name.c_str());
        const std::size_t chordChanges = countKind(dry, "chords") ? std::find_if(dry.changes.begin(), dry.changes.end(), [](const mgl::PlannedChange& x) { return x.kind == "chords"; })->count : 0;
        QCOMPARE(chordChanges, real.diff.chordsChanged.size());
        for (const auto& o : c.ops) {
            if (o.kind == mgl::TxOpKind::RegeneratePhrase)
                QVERIFY(std::any_of(dry.changes.begin(), dry.changes.end(), [&](const mgl::PlannedChange& x) { return x.kind == "regenerate" && x.track == o.track && x.start == 768 && x.end == 1536; }));
            if (o.kind == mgl::TxOpKind::ReplaceMotif) QCOMPARE(countKind(dry, "retile"), std::size_t(2));
        }
    }
}

void TestMglPreview::dryRunRandomTransactions() {
    const auto d = fixtureDoc("transaction/project.mgl");
    const mgl::Project base{d, compiled(d)};
    std::mt19937 rng(1601);
    int agree = 0;
    for (int iter = 0; iter < 60; ++iter) {
        auto p = base;
        if (rng() % 4 == 0) p.score.sections[rng() % 2].locked = true;
        if (rng() % 4 == 0) p.score.tracks[rng() % 3].locked = true;
        std::vector<mgl::TxOp> ops;
        const int n = 1 + static_cast<int>(rng() % 4);
        for (int k = 0; k < n; ++k) {
            switch (rng() % 5) {
            case 0: { auto o = op(mgl::TxOpKind::ReplaceMotif); o.theme = rng() % 5 ? "T" : "X"; o.motif = {"E5", "r"}; o.rhythm = {mgl::Duration::parse("1/4").value(), mgl::Duration::parse("1/4").value()}; ops.push_back(o); break; }
            case 1: { auto o = op(mgl::TxOpKind::ReviseChord); o.harmony = "main"; o.bar = 1 + static_cast<int>(rng() % 7); o.chords = {rng() % 2 ? "F" : "Am"}; ops.push_back(o); break; }
            case 2: { auto o = op(mgl::TxOpKind::RegeneratePhrase); o.track = rng() % 2 ? "LEAD" : "BASS"; o.section = rng() % 3 ? "B" : "A"; o.seed = rng() % 100; ops.push_back(o); break; }
            // transposes stay within +-12 so that no verdict depends on regenerated pitches (the documented dry-run exception)
            case 3: { auto o = op(mgl::TxOpKind::AdjustTrack); o.track = rng() % 2 ? "BASS" : "MEL"; o.transpose = static_cast<int>(rng() % 25) - 12; ops.push_back(o); break; }
            default: { auto o = op(mgl::TxOpKind::AdjustTrack); o.track = "LEAD"; o.engine = rng() % 3 ? "contour_wave" : "nope"; ops.push_back(o); break; }
            }
        }
        mgl::Transaction tx{mgl::revisionOf(p), ops};
        const std::string before = dump(p);
        auto dry = mgl::previewTransaction(p, tx);
        QCOMPARE(dump(p), before);
        auto copy = p;
        auto real = mgl::applyTransaction(copy, tx);
        QCOMPARE(dry.ok, real.ok);
        QCOMPARE(firstError(dry.diagnostics), firstError(real.diagnostics));
        if (real.ok) QVERIFY(dry.planPaths == real.diff.planPaths);
        ++agree;
    }
    QCOMPARE(agree, 60);
}

void TestMglPreview::boundedTime() {
    std::string t = "MGL 1\nTEMPO 120\nKEY C_MAJOR\nSECTION S1 1000 BARS { ENERGY 0.4 }\nSECTION S2 1000 BARS { ENERGY 0.8 }\n"
                    "HARMONY { C | F | G | C }\nTHEME M { MOTIF C5 E5 G5; RHYTHM 1/8 1/8 1/4 }\n";
    const char* engines[][2] = {{"bass_octave", "bass"}, {"contour_arch", "lead"}, {"comp_block", "piano"}, {"pad_voice_led", "pad"},
                                {"arp_up", "arpeggio"}, {"drums_rock", "drums"}, {"contour_wave", "lead"}};
    for (int k = 0; k < 7; ++k) t += std::string("TRACK T") + std::to_string(k) + " { ENGINE " + engines[k][0] + "; ROLE " + engines[k][1] + " }\n";
    t += "TRACK THEMED { ROLE lead; THEME M }\n";
    const auto d = parseOk(t);
    gCalls = 0;
    // With the default limit the conservative bound (7 engine tracks x 8,000 beats x 32 = 1,792,000) refuses the plan early.
    auto refused = mgl::previewCompile(d, countingOptions());
    QVERIFY(!refused.ok && hasDiag(refused.diagnostics, "mgl.preview.too_large"));
    QCOMPARE(refused.estimate.engineNoteUpperBound, std::size_t(7 * 8000 * 32));
    mgl::PreviewOptions big = countingOptions();
    big.limits.maxNotes = 10'000'000;
    QElapsedTimer timer;
    timer.start();
    auto r = mgl::previewCompile(d, big);
    const auto ms = timer.elapsed();
    QVERIFY2(r.ok, describe(r.diagnostics).c_str());
    QCOMPARE(gCalls.load(), 0);
    QCOMPARE(r.estimate.bars, 2000);
    QCOMPARE(r.estimate.themeNotes, std::size_t(2000 * 2 * 3));  // 1/2 bar per motif cycle: 2 cycles x 3 notes per bar
    qInfo("2,000-bar, 8-track preview: %lld ms", static_cast<long long>(ms));
    QVERIFY2(ms < 1000, "preview of a 2,000-bar plan must stay under 1 s");
}

MG_QTEST_GUILESS_MAIN(test_mgl_preview, TestMglPreview)
#include "test_mgl_preview.moc"
