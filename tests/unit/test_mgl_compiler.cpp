// MG-157 MGL compiler: validated plan -> score of record (mg::Composition) with diagnostics and a source map.
// Acceptance: no duplicate score data model; same seed => identical canonical MIDI. The generator-free fixture
// tests/fixtures/mgl/compile/exact.mgl is checked against a hand-computed oracle; the reference plan against structural
// rules and a recorded MIDI digest (regression lock). Slots are defined out of line (moc and raw strings).
#include "mg_test_main.h"
#include <QtTest>

#include <QElapsedTimer>
#include <QFile>

#include <algorithm>
#include <cmath>
#include <map>
#include <random>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "midigenesis/core/score.h"
#include "midigenesis/core/validate.h"
#include "midigenesis/generators/math.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/analysis/analysis.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/format.h"
#include "midigenesis/mgl/schema.h"
#include "midigenesis/mgl/semantic.h"
#include "midigenesis/mgl/motif.h"
#include "midigenesis/mgl/parser.h"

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
    if (!r.ok()) qFatal("parse failed: %s", describe(r.diagnostics).c_str());
    return *r.document;
}
mgl::Document fixtureDoc(const QString& rel) { return parseOk(readFile(fixture(rel))); }
Json oracle() {
    auto j = Json::parse(readFile(fixture("compile/oracle.json")));
    if (!j.ok()) qFatal("oracle json");
    return j.value();
}
std::vector<std::uint8_t> midiBytes(const Composition& c) { return midi::writeSmf(midi::compositionToSmf(c)); }
std::string dump(const Composition& c) { return toJson(c).dump(2); }
mgl::CompileResult compileOk(const mgl::Document& d, std::uint64_t seed = 1, const Composition* base = nullptr) {
    mgl::CompileOptions o;
    o.seed = seed;
    o.base = base;
    auto r = mgl::compile(d, o);
    if (!r.ok()) qFatal("compile failed: %s", describe(r.diagnostics).c_str());
    return r;
}
bool hasDiag(const std::vector<mgl::Diagnostic>& ds, const std::string& code, const std::string& path = {}) {
    return std::any_of(ds.begin(), ds.end(), [&](const mgl::Diagnostic& d) { return d.code == code && (path.empty() || d.path == path); });
}
std::size_t noteCount(const Composition& c) {
    std::size_t n = 0;
    for (const auto& t : c.tracks) n += t.notes.size();
    return n;
}
// Every note id in exactly one Notes entry; one entry per track, section and chord; plan paths point at existing nodes.
void checkSourceMap(const mgl::CompileResult& r, const mgl::Document& d) {
    const Composition& c = *r.composition;
    std::map<StableId, int> seen;
    std::size_t tracks = 0, sections = 0, chords = 0;
    auto index = [](const std::string& path, const std::string& prefix) -> long long {
        if (path.rfind(prefix, 0) != 0) return -1;
        return std::stoll(path.substr(prefix.size()));
    };
    for (const auto& e : r.sourceMap.entries) {
        switch (e.kind) {
        case mgl::SourceKind::Track: ++tracks; break;
        case mgl::SourceKind::Section: ++sections; break;
        case mgl::SourceKind::Chord: ++chords; break;
        case mgl::SourceKind::Notes:
            for (auto id : e.noteIds) ++seen[id];
            QVERIFY(std::is_sorted(e.noteIds.begin(), e.noteIds.end()));
            break;
        }
        if (e.astPath.empty()) { QCOMPARE(e.origin, std::string("base_lock")); continue; }
        if (long long i = index(e.astPath, "/tracks/"); i >= 0) QVERIFY2(i < static_cast<long long>(d.tracks.size()), e.astPath.c_str());
        else if (long long s = index(e.astPath, "/sections/"); s >= 0) QVERIFY2(s < static_cast<long long>(d.sections.size()), e.astPath.c_str());
        else if (long long h = index(e.astPath, "/harmonies/"); h >= 0) QVERIFY2(h < static_cast<long long>(d.harmonies.size()), e.astPath.c_str());
        else if (long long p = index(e.astPath, "/patches/"); p >= 0) QVERIFY2(p < static_cast<long long>(d.patches.size()), e.astPath.c_str());
        else QFAIL(("unexpected plan path " + e.astPath).c_str());
    }
    QCOMPARE(tracks, c.tracks.size());
    QCOMPARE(sections, c.sections.size());
    QCOMPARE(chords, c.chords.size());
    std::size_t total = 0;
    for (const auto& t : c.tracks)
        for (const auto& n : t.notes) {
            ++total;
            QVERIFY2(seen[n.id] == 1, ("note id " + std::to_string(n.id)).c_str());
            QVERIFY(r.sourceMap.forNote(n.id) != nullptr);
        }
    QCOMPARE(seen.size(), total);
}
const Track* track(const Composition& c, const std::string& name) {
    for (const auto& t : c.tracks)
        if (t.name == name) return &t;
    return nullptr;
}
}  // namespace

class TestMglCompiler : public QObject {
    Q_OBJECT
private slots:
    void exactOracle();
    void exactIsSeedIndependent();
    void deterministicMidi();
    void referenceDigest();
    void referenceStructure();
    void sourceMapCoverage();
    void noDuplicateScoreModel();
    void negativeManifest();
    void engineFailureAndClipping();
    void noteLimit();
    void unrealizedHarmonyIntents();
    void modulateWritesScoreKeyChanges();
    void planWithoutSections();
    void patchFilledTrackIsNotEmpty();
    void recompilePreservesLocks();
    void recompileRefusesLockConflicts();
    void requestProjection();
    void randomPlansProperty();
    void themeNotesAreTaggedAndRegistered();  // MG-615
    void overrideThemeRoundTrips();           // MG-617
    void overrideThemeErrors();               // MG-617
    void overrideThemeCompiles();             // MG-617
    void overrideThemeChorusEditMovesMelody();  // MG-617
};

void TestMglCompiler::exactOracle() {
    const auto d = fixtureDoc("compile/exact.mgl");
    const auto r = compileOk(d, 1);
    const Composition& c = *r.composition;
    const Json o = oracle();
    QCOMPARE(c.timeMap.ppq(), 96);
    QCOMPARE(c.endTick(), static_cast<Tick>(o["end_tick"].asInt()));
    QCOMPARE(c.title, std::string("Exact Study"));
    QCOMPARE(c.key.tonic, 0);
    QCOMPARE(c.key.scale, std::string("major"));
    QCOMPARE(c.seed, std::uint64_t(1));
    const auto& secs = o["sections"].asArray();
    QCOMPARE(c.sections.size(), secs.size());
    for (std::size_t i = 0; i < secs.size(); ++i) {
        QCOMPARE(c.sections[i].label, secs[i]["label"].asString());
        QCOMPARE(c.sections[i].type, secs[i]["type"].asString());
        QCOMPARE(c.sections[i].startBar, static_cast<int>(secs[i]["startBar"].asInt()));
        QCOMPARE(c.sections[i].bars, static_cast<int>(secs[i]["bars"].asInt()));
    }
    const auto& chords = o["chords"].asArray();
    QCOMPARE(c.chords.size(), chords.size());
    for (std::size_t i = 0; i < chords.size(); ++i) {
        const auto& e = c.chords[i];
        QCOMPARE(e.start, static_cast<Tick>(chords[i]["start"].asInt()));
        QCOMPARE(e.duration, static_cast<Tick>(chords[i]["duration"].asInt()));
        QCOMPARE(e.symbol, chords[i]["symbol"].asString());
        QCOMPARE(e.root, static_cast<int>(chords[i]["root"].asInt()));
        QCOMPARE(e.locked, chords[i]["locked"].asBool());
        std::vector<int> pcs = e.pitchClasses, want;
        std::sort(pcs.begin(), pcs.end());
        for (const auto& p : chords[i]["pcs"].asArray()) want.push_back(static_cast<int>(p.asInt()));
        QVERIFY(pcs == want);
    }
    const auto& tracks = o["tracks"].asArray();
    QCOMPARE(c.tracks.size(), tracks.size());
    for (std::size_t i = 0; i < tracks.size(); ++i) {
        const Track& t = c.tracks[i];
        QCOMPARE(t.name, tracks[i]["name"].asString());
        QCOMPARE(t.id, static_cast<StableId>(tracks[i]["id"].asInt()));
        QCOMPARE(roleName(t.role), tracks[i]["role"].asString());
        QCOMPARE(t.channel, static_cast<int>(tracks[i]["channel"].asInt()));
        QCOMPARE(t.program, static_cast<int>(tracks[i]["program"].asInt()));
        const auto& notes = tracks[i]["notes"].asArray();
        QCOMPARE(t.notes.size(), notes.size());
        for (std::size_t k = 0; k < notes.size(); ++k) {
            const Note& n = t.notes[k];
            const std::string where = t.name + " note " + std::to_string(k);
            QVERIFY2(n.id == static_cast<StableId>(notes[k]["id"].asInt()), where.c_str());
            QVERIFY2(n.start == notes[k]["start"].asInt(), where.c_str());
            QVERIFY2(n.duration == notes[k]["duration"].asInt(), where.c_str());
            QVERIFY2(n.pitch == notes[k]["pitch"].asInt(), where.c_str());
            QVERIFY2(n.velocity == notes[k]["velocity"].asInt(), where.c_str());
        }
    }
    for (const auto& want : o["source_map"].asArray()) {
        bool found = false;
        for (const auto& e : r.sourceMap.entries) {
            if (e.kind != mgl::SourceKind::Notes || e.origin != want["origin"].asString() || e.section != want["section"].asString()) continue;
            std::vector<StableId> ids;
            for (const auto& id : want["noteIds"].asArray()) ids.push_back(static_cast<StableId>(id.asInt()));
            found = e.noteIds == ids && e.scorePath == want["scorePath"].asString() && e.astPath == want["astPath"].asString();
            if (found) break;
        }
        QVERIFY2(found, want.dump().c_str());
    }
    for (const auto& code : o["notes_codes"].asArray()) QVERIFY2(hasDiag(r.diagnostics, code.asString()), describe(r.diagnostics).c_str());
    QVERIFY(!mgl::hasErrors(r.diagnostics));
    QCOMPARE(r.patchReport.notesAdded, 1);
    QCOMPARE(c.metadata.at("mgl.compiler"), std::string(mgl::kCompilerId));
    QCOMPARE(c.metadata.at("mgl.seed"), std::string("1"));
    QCOMPARE(c.metadata.at("mgl.source_sha256"), sha256Hex(mgl::dumpCanonical(d)));
    QVERIFY(c.sections[0].bars == 2 && c.chords[1].locked);
    checkSourceMap(r, d);
}

void TestMglCompiler::exactIsSeedIndependent() {
    const auto d = fixtureDoc("compile/exact.mgl");
    auto a = *compileOk(d, 1).composition, b = *compileOk(d, 99).composition;
    QVERIFY(a.seed != b.seed);
    a.seed = b.seed;
    a.metadata.erase("mgl.seed");
    b.metadata.erase("mgl.seed");
    QCOMPARE(dump(a), dump(b));  // nothing generated, so only the recorded seed differs
}

void TestMglCompiler::deterministicMidi() {
    for (const QString& rel : {QStringLiteral("compile/reference.mgl"), QStringLiteral("arrangement/five_minute.mgl"), QStringLiteral("compile/exact.mgl")}) {
        const auto d = fixtureDoc(rel);
        auto json = mgl::loadJson(mgl::dumpCanonical(d));
        QVERIFY(json.ok());
        for (std::uint64_t seed : {1ull, 7ull, 2026ull}) {
            const auto first = compileOk(d, seed);
            const auto bytes = midiBytes(*first.composition);
            QVERIFY(!bytes.empty());
            for (int k = 0; k < 2; ++k) {
                const auto again = compileOk(d, seed);
                QVERIFY2(midiBytes(*again.composition) == bytes, rel.toStdString().c_str());
                QCOMPARE(dump(*again.composition), dump(*first.composition));
            }
            QVERIFY2(midiBytes(*compileOk(*json.document, seed).composition) == bytes, "text and JSON forms must compile identically");
        }
    }
    const auto ref = fixtureDoc("compile/reference.mgl");
    QVERIFY(midiBytes(*compileOk(ref, 1).composition) != midiBytes(*compileOk(ref, 7).composition));
}

void TestMglCompiler::referenceDigest() {
    const auto r = compileOk(fixtureDoc("compile/reference.mgl"), 2026);
    const std::string digest = sha256Hex(midiBytes(*r.composition));
    const std::string want = oracle()["reference_midi_sha256"].asString();
    QVERIFY2(digest == want, ("reference MIDI sha256 " + digest + " != recorded " + want).c_str());
}

void TestMglCompiler::referenceStructure() {
    const auto d = fixtureDoc("compile/reference.mgl");
    const auto r = compileOk(d, 2026);
    const Composition& c = *r.composition;
    QCOMPARE(c.sections.size(), std::size_t(2));
    QCOMPARE(c.sections[1].startBar, 8);
    QCOMPARE(c.chords.size(), std::size_t(24));
    const Tick bar = c.timeMap.barToTick(1);
    const Tick introEnd = 8 * bar, end = 24 * bar;
    const Track* bass = track(c, "BASS");
    const Track* lead = track(c, "LEAD");
    const Track* hook = track(c, "HOOK");
    QVERIFY(bass && lead && hook);
    QVERIFY(!bass->notes.empty() && !lead->notes.empty() && !hook->notes.empty());
    for (const auto& n : bass->notes) {
        QVERIFY(n.pitch >= 38 && n.pitch <= 50);  // REGISTER D2..D3
        QVERIFY(n.start >= 0 && n.end() <= end);
        if (n.start >= 7 * bar && n.end() <= 8 * bar) QCOMPARE(n.velocity, 70);  // PATCH BARS 8..8 VELOCITY 70
    }
    QVERIFY(std::any_of(bass->controls.begin(), bass->controls.end(), [&](const ControlEvent& e) { return e.tick == 7 * bar && e.a == 64 && e.b == 127; }));
    for (const auto& n : lead->notes) QVERIFY(n.start >= introEnd && n.end() <= end);  // SECTIONS THEME
    // MG-637: DEVELOPMENT SEQUENTIAL moves statement k (one bar each) by k mod 3 scale steps of D minor.
    const std::vector<std::set<int>> statements = {{74, 77, 81, 79}, {76, 79, 82, 81}, {77, 81, 84, 82}};
    for (const auto& n : hook->notes) {
        QVERIFY(n.start >= 0 && n.end() <= introEnd);  // SECTIONS INTRO
        const auto k = static_cast<std::size_t>(n.start / bar) % 3;
        QVERIFY2(statements[k].count(n.pitch) == 1, std::to_string(n.pitch).c_str());
    }
    QCOMPARE(hook->notes.size(), std::size_t(4 * 8));  // 1 bar motif, 8 bars
    bool waveCell = false;
    for (const auto& e : r.sourceMap.entries)
        if (e.kind == mgl::SourceKind::Notes && e.section == "THEME" && e.scorePath == "/tracks/1") waveCell = e.origin == "contour_wave";
    QVERIFY2(waveCell, "override engine must generate the LEAD THEME cell");
    // MG-637: VARIATION and DEVELOPMENT are realized (no note, no no-effect warning). MG-1401: BASS's FOLLOW HARMONY (no
    // target, no mode) on an ENGINE track whose sections play main is realized too, so it reports nothing.
    QVERIFY(!hasDiag(r.diagnostics, "mgl.compile.unrealized", "/tracks/1/variation"));
    QVERIFY(!hasDiag(r.diagnostics, "mgl.compile.no_effect", "/tracks/1/variation"));
    QVERIFY(!hasDiag(r.diagnostics, "mgl.compile.unrealized", "/tracks/0/follow"));
    QVERIFY(!hasDiag(r.diagnostics, "mgl.compile.no_effect", "/tracks/0/follow"));
    QVERIFY(!hasDiag(r.diagnostics, "mgl.compile.unrealized", "/themes/0/development"));
    QVERIFY(!hasDiag(r.diagnostics, "mgl.compile.no_effect", "/themes/0/development"));
    QVERIFY(!mgl::hasErrors(r.diagnostics));
    QVERIFY(!hasErrors(validateComposition(c)));
}

void TestMglCompiler::sourceMapCoverage() {
    for (const QString& rel : {QStringLiteral("compile/reference.mgl"), QStringLiteral("arrangement/five_minute.mgl"), QStringLiteral("compile/exact.mgl")}) {
        const auto d = fixtureDoc(rel);
        checkSourceMap(compileOk(d, 3), d);
    }
}

void TestMglCompiler::noDuplicateScoreModel() {
    // The compile result's only notes are those of the mg::Composition; the source map holds ids, and the composition
    // round-trips through the existing score serializer unchanged.
    const auto d = fixtureDoc("compile/reference.mgl");
    const auto r = compileOk(d, 5);
    std::size_t mapped = 0;
    for (const auto& e : r.sourceMap.entries) mapped += e.noteIds.size();
    QCOMPARE(mapped, noteCount(*r.composition));
    auto back = compositionFromJson(toJson(*r.composition));
    QVERIFY(back.ok());
    QCOMPARE(dump(back.value()), dump(*r.composition));
    QVERIFY(midiBytes(back.value()) == midiBytes(*r.composition));
}

void TestMglCompiler::negativeManifest() {
    auto j = Json::parse(readFile(fixture("compile/cases.json")));
    QVERIFY(j.ok());
    int n = 0;
    for (const auto& cs : j.value()["cases"].asArray()) {
        const std::string name = cs["name"].asString();
        auto parsed = mgl::parseText(cs["mgl"].asString());
        QVERIFY2(parsed.ok(), (name + ": " + describe(parsed.diagnostics)).c_str());
        auto r = mgl::compile(*parsed.document);
        QVERIFY2(!r.ok(), name.c_str());
        QVERIFY2(hasDiag(r.diagnostics, cs["code"].asString()), (name + ": " + describe(r.diagnostics)).c_str());
        QVERIFY(r.sourceMap.entries.empty());
        ++n;
    }
    QVERIFY(n >= 8);
}

void TestMglCompiler::engineFailureAndClipping() {
    gen::GeneratorRegistry reg;
    gen::StrategyInfo bad{"test_fail", "Test fail", 1, "melody", {TrackRole::Lead}, "fails", "original", {}};
    QVERIFY(reg.add(bad, [](const gen::StrategyInput&, RandomStream&) -> Result<std::vector<Note>> { return Error{"test.fail", "deliberate"}; }).ok());
    gen::StrategyInfo wide{"test_wide", "Test wide", 1, "melody", {TrackRole::Lead}, "spills", "original", {}};
    QVERIFY(reg.add(wide, [](const gen::StrategyInput& in, RandomStream&) -> Result<std::vector<Note>> {
        const Tick s = in.ctx.timeMap.barToTick(in.startBar), e = in.ctx.timeMap.barToTick(in.startBar + in.bars);
        std::vector<Note> v;
        Note a; a.start = s - 10; a.duration = 20; a.pitch = 60; v.push_back(a);   // starts before the section: dropped
        Note b; b.start = s; b.duration = 10; b.pitch = 62; v.push_back(b);        // kept
        Note x; x.start = e - 5; x.duration = 50; x.pitch = 64; v.push_back(x);    // cut to 5 ticks
        Note y; y.start = e; y.duration = 10; y.pitch = 65; v.push_back(y);        // after the section: dropped
        return v;
    }).ok());
    mgl::CompileOptions o;
    o.registry = &reg;
    // MG-636: strict compiles keep the error; by default the section falls back (no chain engine is registered here, so
    // the section stays silent) and the fallback is announced as a warning.
    mgl::CompileOptions strict = o;
    strict.engineFallback = false;
    auto failing = mgl::compile(parseOk("MGL 1\nSECTION S 2 BARS\nTRACK A { ENGINE test_fail; ROLE lead }\n"), strict);
    QVERIFY(!failing.ok());
    QVERIFY2(hasDiag(failing.diagnostics, "mgl.compile.engine_failed", "/tracks/0"), describe(failing.diagnostics).c_str());
    auto fellBack = mgl::compile(parseOk("MGL 1\nSECTION S 2 BARS\nTRACK A { ENGINE test_fail; ROLE lead }\n"), o);
    QVERIFY2(fellBack.ok(), describe(fellBack.diagnostics).c_str());
    QVERIFY2(hasDiag(fellBack.diagnostics, "mgl.compile.engine_fallback", "/tracks/0"), describe(fellBack.diagnostics).c_str());
    QVERIFY(!hasDiag(fellBack.diagnostics, "mgl.compile.engine_failed"));
    QVERIFY(fellBack.composition->tracks[0].notes.empty());
    auto clipped = mgl::compile(parseOk("MGL 1\nSECTION S 2 BARS\nSECTION T 1 BARS\nTRACK A { ENGINE test_wide; ROLE lead }\n"), o);
    QVERIFY2(clipped.ok(), describe(clipped.diagnostics).c_str());
    // The registry already confines engine output to the requested bars (MG-051); the compiler re-checks defensively.
    QVERIFY(!hasDiag(clipped.diagnostics, "mgl.compile.clipped"));
    const Track& t = clipped.composition->tracks[0];
    QCOMPARE(t.notes.size(), std::size_t(4));
    QCOMPARE(t.notes[0].start, Tick(0));
    QCOMPARE(t.notes[1].start, Tick(2 * 1920 - 5));
    QCOMPARE(t.notes[1].duration, Tick(5));
    QCOMPARE(t.notes[2].start, Tick(2 * 1920));
    QCOMPARE(t.notes[3].end(), Tick(3 * 1920));
}

void TestMglCompiler::noteLimit() {
    mgl::CompileOptions o;
    o.limits.maxNotes = 3;
    auto r = mgl::compile(fixtureDoc("compile/exact.mgl"), o);
    QVERIFY(!r.ok());
    QVERIFY(hasDiag(r.diagnostics, "mgl.compile.too_large"));
}

void TestMglCompiler::unrealizedHarmonyIntents() {
    auto r = mgl::compile(parseOk("MGL 1\nKEY C_MAJOR\nSECTION S 4 BARS\nHARMONY { I | IV | V | I; VOICING OPEN; MODULATE G_MAJOR AT BAR 3; CADENCE AUTHENTIC }\n"));
    QVERIFY2(r.ok(), describe(r.diagnostics).c_str());
    // MG-637: VOICING and CADENCE are no-effect warnings here (no track plays the harmony). Research mismatch item 10: MODULATE is realized as a score
    // key change, so it is no longer an unrealized note.
    QVERIFY(hasDiag(r.diagnostics, "mgl.compile.no_effect", "/harmonies/0/voicing"));
    QVERIFY(!hasDiag(r.diagnostics, "mgl.compile.unrealized", "/harmonies/0/modulations"));
    QCOMPARE(r.composition->keyChanges, (std::vector<KeyChange>{KeyChange{2, KeySignature{7, "major"}}}));
    QVERIFY(hasDiag(r.diagnostics, "mgl.compile.no_effect", "/harmonies/0/cadences"));
    QCOMPARE(r.composition->chords.size(), std::size_t(4));
}

// Research mismatch item 10 (C08): MODULATE creates song key changes (score key map, SMF key signature meta) at the
// bar where the key in force changes, including the return to the plan key when the progression cycles; plans without
// MODULATE get no key changes (the notes do not depend on the key map: core.mgl_modulate_key pins them).
void TestMglCompiler::modulateWritesScoreKeyChanges() {
    const std::string head = "MGL 1\nKEY C_MAJOR\nSECTION A 4 BARS\nSECTION B 4 BARS\nTRACK P { ENGINE pad_voice_led; ROLE PAD }\n";
    auto r = compileOk(parseOk(head + "HARMONY { I | IV | V | I; MODULATE G_MAJOR AT BAR 3 }\n"));
    const Composition& c = *r.composition;
    QCOMPARE(c.key, (KeySignature{0, "major"}));
    const std::vector<KeyChange> want{KeyChange{2, KeySignature{7, "major"}}, KeyChange{4, KeySignature{0, "major"}},
                                      KeyChange{6, KeySignature{7, "major"}}};
    QCOMPARE(c.keyChanges, want);
    QVERIFY(!mg::hasErrors(validateComposition(c)));
    // key signature meta events (0x59) on the conductor track: song key at 0, then one per change
    auto f = midi::compositionToSmf(c);
    std::vector<std::pair<Tick, int>> keys;
    for (const auto& e : f.tracks[0].events)
        if (e.isMeta() && e.metaType == 0x59) keys.emplace_back(e.tick, static_cast<int>(static_cast<std::int8_t>(e.data[0])));
    QCOMPARE(keys, (std::vector<std::pair<Tick, int>>{{0, 0}, {2 * 1920, 1}, {4 * 1920, 0}, {6 * 1920, 1}}));
    // the key map survives the project round trip
    auto back = compositionFromJson(toJson(c));
    QVERIFY(back.ok());
    QCOMPARE(back.value().keyChanges, want);
    // a plan without MODULATE has no key changes
    auto plain = compileOk(parseOk(head + "HARMONY { I | IV | V | I }\n"));
    QVERIFY(plain.composition->keyChanges.empty());

    // a modulation at the first bar sets the song key itself (no duplicate key change at bar 0)
    auto first = compileOk(parseOk("MGL 1\nKEY C_MAJOR\nSECTION A 2 BARS\nHARMONY { i | v; MODULATE A_MINOR AT BAR 1 }\n"));
    QCOMPARE(first.composition->key, (KeySignature{9, "minor"}));
    QVERIFY(first.composition->keyChanges.empty());

    // the corpus exercise with a modulation carries its key change (D major, A major from bar 5)
    auto ex = compileOk(parseOk(readFile(fixture("corpus/exercises/ex04_modulation.mgl"))));
    QCOMPARE(ex.composition->keyChanges, (std::vector<KeyChange>{KeyChange{4, KeySignature{9, "major"}}}));
}

void TestMglCompiler::patchFilledTrackIsNotEmpty() {
    auto r = mgl::compile(parseOk("MGL 1\nSECTION S 1 BARS\nTRACK A { ROLE lead }\nTRACK B { ROLE pad }\nPATCH TRACK A BARS 1..1 { NOTE C4 AT BAR 1 LENGTH 1/4 }\n"));
    QVERIFY2(r.ok(), describe(r.diagnostics).c_str());
    QVERIFY(!hasDiag(r.diagnostics, "mgl.compile.empty_track", "/tracks/0"));
    QVERIFY(hasDiag(r.diagnostics, "mgl.compile.empty_track", "/tracks/1"));
}

void TestMglCompiler::planWithoutSections() {
    auto r = mgl::compile(parseOk("MGL 1\nCOMPOSITION \"Empty\"\nTEMPO 90\nTRACK A { ENGINE contour_arch }\n"));
    QVERIFY2(r.ok(), describe(r.diagnostics).c_str());
    QVERIFY(hasDiag(r.diagnostics, "mgl.compile.no_sections"));
    QCOMPARE(noteCount(*r.composition), std::size_t(0));
    QCOMPARE(r.composition->tracks.size(), std::size_t(1));
}

void TestMglCompiler::recompilePreservesLocks() {
    const auto d = fixtureDoc("compile/reference.mgl");
    Composition base = *compileOk(d, 1).composition;
    Track* lead = nullptr;
    for (auto& t : base.tracks)
        if (t.name == "LEAD") lead = &t;
    QVERIFY(lead);
    lead->locked = true;
    Track* bass = nullptr;
    for (auto& t : base.tracks)
        if (t.name == "BASS") bass = &t;
    QVERIFY(bass && bass->notes.size() > 10);
    std::vector<Note> lockedNotes;
    for (std::size_t i = 0; i < bass->notes.size(); i += 5) {
        bass->notes[i].locked = true;
        lockedNotes.push_back(bass->notes[i]);
    }
    base.sections[1].locked = true;
    base.chords[2].locked = true;
    const std::string before = dump(base);
    const auto r = compileOk(d, 2, &base);
    QCOMPARE(dump(base), before);  // the base is never modified
    const Composition& c = *r.composition;
    const Track* lead2 = track(c, "LEAD");
    QVERIFY(lead2);
    QVERIFY(*lead2 == *lead);
    const Track* bass2 = track(c, "BASS");
    for (const auto& n : lockedNotes) QVERIFY2(std::find(bass2->notes.begin(), bass2->notes.end(), n) != bass2->notes.end(), "locked note lost");
    for (const auto& n : bass2->notes)
        for (const auto& l : lockedNotes)
            if (n.id != l.id && n.pitch == l.pitch) QVERIFY(!(n.start < l.end() && l.start < n.end()));
    QVERIFY(c.sections[1].locked && c.sections[1] == base.sections[1] && c.chords[2].locked);
    QVERIFY(c.chords[2] == base.chords[2]);
    std::set<StableId> ids;
    for (const auto& t : c.tracks)
        for (const auto& n : t.notes) QVERIFY(ids.insert(n.id).second);
    QVERIFY(c.nextId > *ids.rbegin());
    checkSourceMap(r, d);
    QVERIFY(!hasErrors(validateComposition(c)));
}

void TestMglCompiler::recompileRefusesLockConflicts() {
    const auto d = fixtureDoc("compile/reference.mgl");
    const Composition fresh = *compileOk(d, 1).composition;
    auto refused = [&](const Composition& base, const mgl::Document& plan, const std::string& code) {
        mgl::CompileOptions o;
        o.base = &base;
        const std::string before = dump(base);
        auto r = mgl::compile(plan, o);
        QVERIFY2(!r.ok(), code.c_str());
        QVERIFY2(hasDiag(r.diagnostics, code), (code + ": " + describe(r.diagnostics)).c_str());
        QCOMPARE(dump(base), before);
    };
    {  // locked chord changed by the plan
        Composition b = fresh;
        b.chords[0].locked = true;
        auto changed = d;
        changed.harmonies[0].bars[0].chords[0] = "Gm";
        refused(b, changed, "mgl.compile.locked_chord");
    }
    {  // locked section moved by the plan
        Composition b = fresh;
        b.sections[1].locked = true;
        auto changed = d;
        changed.sections[0].bars = 4;
        refused(b, changed, "mgl.compile.locked_section");
    }
    {  // locked track missing from the plan
        Composition b = fresh;
        b.tracks[2].locked = true;
        auto changed = d;
        changed.tracks.pop_back();
        refused(b, changed, "mgl.compile.locked_track");
    }
    {  // base with another time map
        Composition b = fresh;
        auto changed = d;
        changed.ppq = 960;
        refused(b, changed, "mgl.compile.timeline_mismatch");
    }
    {  // patch over a locked base note (the patch lock rules still apply)
        Composition b = fresh;
        for (auto& t : b.tracks)
            if (t.name == "BASS")
                for (auto& n : t.notes)
                    if (n.start >= 7 * 1920 && n.end() <= 8 * 1920) n.locked = true;
        auto changed = d;
        changed.patches[0].ops[0].velocity = 71;  // the base already carries velocity 70 from the same patch
        refused(b, changed, "mgl.patch.locked_note");
    }
}

void TestMglCompiler::requestProjection() {
    const auto p = mgl::toComposeRequest(fixtureDoc("compile/reference.mgl"), 42);
    const auto& r = p.request;
    QCOMPARE(r.title, std::string("Original Study"));
    QVERIFY(r.tempo && *r.tempo == 128.0);
    QVERIFY(r.key && r.key->tonic == 2 && r.key->scale == "minor");
    QCOMPARE(r.meterNumerator, 4);
    QCOMPARE(r.meterDenominator, 4);
    QCOMPARE(r.sections.size(), std::size_t(2));
    QCOMPARE(r.sections[0].label, std::string("INTRO"));
    QCOMPARE(r.sections[0].type, std::string("intro"));
    QCOMPARE(r.sections[0].bars, 8);
    QCOMPARE(r.sections[0].energy, 0.3);
    QCOMPARE(r.sections[1].label, std::string("THEME"));
    QCOMPARE(r.sections[1].energy, 0.8);
    QVERIFY(r.roles == (std::vector<TrackRole>{TrackRole::Bass, TrackRole::Lead}));
    QCOMPARE(r.strategyOverride.at(TrackRole::Bass), std::string("bass_octave"));
    QCOMPARE(r.strategyOverride.at(TrackRole::Lead), std::string("contour_arch"));
    QCOMPARE(r.seed, std::uint64_t(42));
    QVERIFY(!mgl::hasErrors(p.diagnostics));
    for (const std::string path : {"/harmonies", "/themes", "/patches", "/tracks/0/register", "/tracks/1/overrides", "/tracks/2"})
        QVERIFY2(hasDiag(p.diagnostics, "mgl.compile.request_lossy", path), (path + "\n" + describe(p.diagnostics)).c_str());
    auto song = gen::composeSong(r);
    QVERIFY2(song.ok(), song.ok() ? "" : song.error().message.c_str());
}

void TestMglCompiler::randomPlansProperty() {
    const std::vector<std::pair<std::string, std::string>> engines = {
        {"bass_octave", "bass"}, {"contour_arch", "lead"}, {"contour_wave", "lead"}, {"comp_block", "piano"}, {"pad_voice_led", "pad"}, {"arp_up", "arpeggio"}};
    const std::vector<std::string> chords = {"C", "Dm", "Em", "F", "G", "Am"};
    std::mt19937 rng(1570);
    QElapsedTimer timer;
    timer.start();
    for (int iter = 0; iter < 40; ++iter) {
        std::string t = "MGL 1\nTEMPO " + std::to_string(80 + rng() % 80) + "\nKEY C_MAJOR\n";
        if (rng() % 3 == 0) t += "METER 3/4\n";
        const int nsec = 1 + static_cast<int>(rng() % 3);
        for (int s = 0; s < nsec; ++s) t += "SECTION S" + std::to_string(s) + " " + std::to_string(1 + rng() % 4) + " BARS { ENERGY 0." + std::to_string(1 + rng() % 9) + " }\n";
        t += "HARMONY {";
        const int nb = 1 + static_cast<int>(rng() % 4);
        for (int b = 0; b < nb; ++b) t += std::string(b ? " | " : " ") + chords[rng() % chords.size()];
        t += " }\nTHEME M { MOTIF C5 E5 R G5; RHYTHM 1/8 1/8 1/8 1/8 }\n";
        const int ntr = 1 + static_cast<int>(rng() % 4);
        for (int k = 0; k < ntr; ++k) {
            if (rng() % 4 == 0) { t += "TRACK T" + std::to_string(k) + " { ROLE lead; THEME M }\n"; continue; }
            const auto& e = engines[rng() % engines.size()];
            t += "TRACK T" + std::to_string(k) + " { ENGINE " + e.first + "; ROLE " + e.second + " }\n";
        }
        const auto d = parseOk(t);
        const std::uint64_t seed = rng();
        const auto a = compileOk(d, seed);
        const auto b = compileOk(d, seed);
        QVERIFY2(midiBytes(*a.composition) == midiBytes(*b.composition), t.c_str());
        checkSourceMap(a, d);
        QVERIFY2(!hasErrors(validateComposition(*a.composition)), t.c_str());
        const Composition& c = *a.composition;
        for (const auto& e : a.sourceMap.entries) {
            if (e.kind != mgl::SourceKind::Notes || e.section.empty()) continue;
            const auto sec = std::find_if(c.sections.begin(), c.sections.end(), [&](const Section& s) { return s.label == e.section; });
            QVERIFY(sec != c.sections.end());
            const Tick s0 = c.timeMap.barToTick(sec->startBar), s1 = c.timeMap.barToTick(sec->startBar + sec->bars);
            for (const auto& tr : c.tracks)
                for (const auto& n : tr.notes)
                    if (std::binary_search(e.noteIds.begin(), e.noteIds.end(), n.id)) QVERIFY2(n.start >= s0 && n.end() <= s1, t.c_str());
        }
    }
    qInfo("40 random plans compiled twice in %lld ms", static_cast<long long>(timer.elapsed()));
    QElapsedTimer one;
    one.start();
    compileOk(fixtureDoc("compile/reference.mgl"), 1);
    const auto ms = one.elapsed();
    qInfo("reference plan compile: %lld ms", static_cast<long long>(ms));
    QVERIFY2(ms < 1000, "reference compile must stay under 1 s (plan performance goal)");
}

// MG-615: played THEMEs and PHRASEs become project motifs (id = name, first use over unmuted cells) and every tiled note
// carries the motif id; engine notes stay untagged; unplayed and muted-only themes are not registered.
void TestMglCompiler::themeNotesAreTaggedAndRegistered() {
    const auto d = parseOk(R"MGL(MGL 1
COMPOSITION "Theme tags"
KEY C_MAJOR
TEMPO 100
SECTION A 2 BARS
SECTION B 2 BARS
HARMONY { C | F | G | C }
THEME MAIN { MOTIF C5 R E5 F#5 G4; RHYTHM 1/4 1/4 1/4 1/8 1/8 }
THEME SPARE { MOTIF D5 E5; RHYTHM 1/2 1/2 }
THEME HUSH { MOTIF A4 B4; RHYTHM 1/2 1/2 }
PHRASE LINE { MAIN; REST 1/2 }
TRACK LEAD { ROLE LEAD; THEME MAIN }
TRACK ECHO { ROLE LEAD; THEME LINE; SECTIONS B }
TRACK QUIET { ROLE LEAD; THEME HUSH; IN A { MUTE }; SECTIONS A }
TRACK BASS { ENGINE bass_octave; ROLE BASS; REGISTER C2..C3 }
)MGL");
    const auto r = compileOk(d, 3);
    const Composition& c = *r.composition;
    std::vector<std::string> ids;
    for (const auto& m : c.motifs) ids.push_back(m.id);
    QCOMPARE(ids, (std::vector<std::string>{"MAIN", "LINE"}));
    const MotifDef& main = c.motifs[0];
    // pitched notes only; diatonic offsets from C5 in C major (F#5 is chromatic -> degree of F5); ticks at PPQ 480
    QCOMPARE(main.degrees, (std::vector<int>{0, 2, 3, -3}));
    QCOMPARE(main.durations, (std::vector<Tick>{480, 480, 240, 240}));
    QVERIFY2(main.provenance.rfind("mgl theme MAIN mot1-", 0) == 0, main.provenance.c_str());
    QVERIFY2(c.motifs[1].provenance.rfind("mgl phrase LINE mot1-", 0) == 0, c.motifs[1].provenance.c_str());
    const Track* lead = track(c, "LEAD");
    const Track* echo = track(c, "ECHO");
    const Track* bass = track(c, "BASS");
    QVERIFY(lead && echo && bass);
    QVERIFY(!lead->notes.empty() && !echo->notes.empty() && !bass->notes.empty());
    for (const auto& n : lead->notes) QCOMPARE(n.motifId, std::string("MAIN"));
    for (const auto& n : echo->notes) QCOMPARE(n.motifId, std::string("LINE"));
    for (const auto& n : bass->notes) QVERIFY(n.motifId.empty());
    // deterministic: same plan and seed give identical motifs and tags
    QCOMPARE(dump(*compileOk(d, 3).composition), dump(c));
    // engine-only plans register nothing
    const auto e = compileOk(parseOk("MGL 1\nSECTION A 2 BARS\nHARMONY { C | G }\nTRACK BASS { ENGINE bass_octave; ROLE BASS; REGISTER C2..C3 }\n"), 1);
    QVERIFY(e.composition->motifs.empty());
}

// MG-617: IN <SECTION> { THEME X } - one track carries verse and chorus themes.
namespace {
const char* kSplitPlan = R"MGL(MGL 1
COMPOSITION "Split themes"
KEY C_MAJOR
TEMPO 100
SECTION VERSE 2 BARS
SECTION CHORUS 2 BARS
HARMONY { C | F | G | C }
THEME V { MOTIF C5 D5 E5 D5; RHYTHM 1/4 1/4 1/4 1/4 }
THEME H { MOTIF G5 E5 C5 A5; RHYTHM 1/4 1/4 1/4 1/4 }
TRACK VOX { ROLE LEAD; THEME V; IN CHORUS { THEME H } }
TRACK LOW { ENGINE bass_octave; ROLE BASS; REGISTER C2..C3; IN CHORUS { THEME V } }
)MGL";
}  // namespace

void TestMglCompiler::overrideThemeRoundTrips() {
    const auto d = parseOk(kSplitPlan);
    QCOMPARE(d.tracks.size(), std::size_t(2));
    QCOMPARE(d.tracks[0].overrides.size(), std::size_t(1));
    QVERIFY(d.tracks[0].overrides[0].theme && *d.tracks[0].overrides[0].theme == "H");
    const auto f = mgl::formatText(d);
    QVERIFY2(f.ok(), describe(f.diagnostics).c_str());
    QVERIFY2(f.text->find("IN CHORUS { THEME H }") != std::string::npos, f.text->c_str());
    const auto again = parseOk(*f.text);
    QVERIFY(mgl::sameAst(d, again));
    QCOMPARE(*mgl::formatText(again).text, *f.text);  // idempotent
    // canonical order inside IN: ENGINE, THEME, DENSITY, ...
    const auto o = parseOk("MGL 1\nSECTION A 1 BARS\nTHEME T { MOTIF C5; RHYTHM 1/1 }\nTRACK X { ROLE LEAD; IN A { DENSITY 0.5; THEME T; ENGINE bass_octave } }\n");
    const auto fo = mgl::formatText(o);
    QVERIFY2(fo.ok() && fo.text->find("IN A { ENGINE bass_octave; THEME T; DENSITY 0.5 }") != std::string::npos, fo.text ? fo.text->c_str() : "");
    // JSON form round trip and schema
    const Json j = mgl::toJson(d);
    QCOMPARE(j["tracks"].asArray()[0]["overrides"].asArray()[0]["theme"].asString(), std::string("H"));
    const auto back = mgl::fromJson(j);
    QVERIFY2(back.ok(), describe(back.diagnostics).c_str());
    QVERIFY(mgl::sameAst(d, *back.document));
    const auto sd = mgl::validateJsonSchema(mgl::mglJsonSchema(), j);
    QVERIFY2(sd.empty(), describe(sd).c_str());
    QVERIFY(mgl::formatSource(mgl::dumpCanonical(d), mgl::OutputForm::Text).text == f.text);
}

void TestMglCompiler::overrideThemeErrors() {
    auto unknown = parseOk("MGL 1\nSECTION A 1 BARS\nSECTION B 1 BARS\nTHEME HOOK { MOTIF C5; RHYTHM 1/1 }\nTRACK X { ROLE LEAD; THEME HOOK; IN B { THEME HOKK } }\n");
    const auto sem = mgl::validateSemantics(unknown);
    QVERIFY2(hasDiag(sem.diagnostics, "mgl.sem.unknown_reference", "/tracks/0/overrides/0/theme"), describe(sem.diagnostics).c_str());
    QVERIFY(std::any_of(sem.diagnostics.begin(), sem.diagnostics.end(), [](const mgl::Diagnostic& x) { return x.hint.find("HOOK") != std::string::npos; }));
    QVERIFY(!mgl::compile(unknown, {}).ok());
    const auto dup = mgl::parseText("MGL 1\nSECTION A 1 BARS\nTHEME T { MOTIF C5; RHYTHM 1/1 }\nTRACK X { ROLE LEAD; IN A { THEME T; THEME T } }\n");
    QVERIFY2(hasDiag(dup.diagnostics, "mgl.parse.duplicate_item"), describe(dup.diagnostics).c_str());
    const auto missing = mgl::parseText("MGL 1\nSECTION A 1 BARS\nTRACK X { ROLE LEAD; IN A { THEME } }\n");
    QVERIFY(!missing.ok());
    // an override with both ENGINE and THEME uses the engine and says the theme is ignored
    const auto both = compileOk(parseOk("MGL 1\nSECTION A 2 BARS\nHARMONY { C | G }\nTHEME T { MOTIF C5; RHYTHM 1/1 }\n"
                                        "TRACK B { ROLE BASS; REGISTER C2..C3; IN A { ENGINE bass_octave; THEME T } }\n"));
    QVERIFY2(hasDiag(both.diagnostics, "mgl.compile.no_effect", "/tracks/0/overrides/0/theme"), describe(both.diagnostics).c_str());  // MG-1401
    QVERIFY(!hasDiag(both.diagnostics, "mgl.compile.unrealized", "/tracks/0/overrides/0/theme"));
    for (const auto& n : track(*both.composition, "B")->notes) QVERIFY(n.motifId.empty());
}

void TestMglCompiler::overrideThemeCompiles() {
    const auto r = compileOk(parseOk(kSplitPlan), 5);
    const Composition& c = *r.composition;
    const Tick chorus = c.timeMap.barToTick(2);
    const Track* vox = track(c, "VOX");
    QVERIFY(vox);
    QCOMPARE(vox->notes.size(), std::size_t(16));
    std::vector<int> verse, hook;
    for (const auto& n : vox->notes) {
        if (n.start < chorus) { QCOMPARE(n.motifId, std::string("V")); verse.push_back(n.pitch); }
        else { QCOMPARE(n.motifId, std::string("H")); hook.push_back(n.pitch); }
    }
    QCOMPARE(verse, (std::vector<int>{72, 74, 76, 74, 72, 74, 76, 74}));
    QCOMPARE(hook, (std::vector<int>{79, 76, 72, 81, 79, 76, 72, 81}));
    // an ENGINE track plays the override theme in that section and its engine elsewhere
    const Track* low = track(c, "LOW");
    QVERIFY(low);
    std::size_t tagged = 0, untagged = 0;
    for (const auto& n : low->notes) {
        if (n.start >= chorus) { QCOMPARE(n.motifId, std::string("V")); ++tagged; }
        else { QVERIFY(n.motifId.empty()); ++untagged; }
    }
    QCOMPARE(tagged, std::size_t(8));
    QVERIFY(untagged > 0);
    std::vector<std::string> ids;
    for (const auto& m : c.motifs) ids.push_back(m.id);
    QCOMPARE(ids, (std::vector<std::string>{"V", "H"}));
    QVERIFY(!hasDiag(r.diagnostics, "mgl.compile.empty_track"));
    QCOMPARE(dump(*compileOk(parseOk(kSplitPlan), 5).composition), dump(c));  // deterministic
}

void TestMglCompiler::overrideThemeChorusEditMovesMelody() {
    std::string plan = kSplitPlan;
    const auto m1 = analysis::computeMetrics(*compileOk(parseOk(plan), 1).composition);
    plan.replace(plan.find("G5 E5 C5 A5"), 11, "C5 C6 C5 C6");
    const auto m2 = analysis::computeMetrics(*compileOk(parseOk(plan), 1).composition);
    int changed = 0;
    for (const char* id : {"melody.stepwise_ratio", "melody.interval_entropy", "melody.range_usage"}) {
        const auto a = analysis::findMetric(m1, id), b = analysis::findMetric(m2, id);
        QVERIFY(a && b && !a->unknown && !b->unknown);
        if (std::abs(a->value - b->value) > 0.02) ++changed;
    }
    QVERIFY(changed >= 1);
}

MG_QTEST_GUILESS_MAIN(test_mgl_compiler, TestMglCompiler)
#include "test_mgl_compiler.moc"
