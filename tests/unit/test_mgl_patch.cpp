// MG-155 MGL exact note directives: explicit notes, velocity, articulation, controller and pitch-bend patches with
// bounded regions. Acceptance: valid MIDI and no unintended changes beyond the region. The base composition and the
// oracle are hand-written fixtures (tests/fixtures/mgl/patch/). Slots are defined out of line (moc and raw strings).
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
#include "midigenesis/midi/smf.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/mgl/patch.h"
#include "midigenesis/mgl/semantic.h"
#include "midigenesis/mgl/timeline.h"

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
const char* kHeader = "MGL 1\nPPQ 480\nTEMPO 120\nMETER 4/4\nSECTION S 8 BARS\n";
mgl::Document parseOk(const std::string& text) {
    auto r = mgl::parseAny(text);
    if (!r.ok()) qFatal("parse failed: %s", describe(r.diagnostics).c_str());
    return *r.document;
}
Composition base() {
    auto j = Json::parse(readFile(fixture("patch/base_composition.json")));
    if (!j.ok()) qFatal("fixture json");
    auto c = compositionFromJson(j.value());
    if (!c.ok()) qFatal("fixture composition: %s", c.error().message.c_str());
    return c.value();
}
mgl::MusicalTimeline timelineOf(const mgl::Document& d) {
    auto tl = mgl::buildTimeline(d);
    if (!tl.ok()) qFatal("timeline: %s", describe(tl.diagnostics).c_str());
    return *tl.timeline;
}
std::string dump(const Composition& c) { return toJson(c).dump(2); }
std::string articulationName(Articulation a) {
    static const char* names[] = {"normal", "staccato", "legato", "accent", "tenuto", "marcato"};
    return names[static_cast<int>(a)];
}
struct Region { std::string track; Tick start; Tick end; };
// Removes every event wholly inside a region (and, conservatively, controls at ticks inside), and the id counter.
// What remains must be identical before and after a patch.
Composition masked(Composition c, const std::vector<Region>& regions) {
    for (const auto& r : regions) {
        for (auto& t : c.tracks) {
            if (t.name != r.track) continue;
            std::erase_if(t.notes, [&](const Note& n) { return n.start >= r.start && n.end() <= r.end; });
            std::erase_if(t.controls, [&](const ControlEvent& e) { return e.tick >= r.start && e.tick < r.end; });
        }
    }
    c.nextId = 0;
    for (auto& t : c.tracks) t.sortEvents();
    return c;
}
void exportImportValid(const Composition& c) {
    const auto bytes = midi::writeSmf(midi::compositionToSmf(c));
    auto smf = midi::readSmf(bytes);
    QVERIFY2(smf.ok(), smf.ok() ? "" : smf.error().message.c_str());
    midi::ImportReport report;
    auto back = midi::smfToComposition(smf.value(), report);
    QVERIFY2(back.ok(), back.ok() ? "" : back.error().message.c_str());
    QCOMPARE(report.unmatchedNoteOffs + report.danglingNoteOns, 0);
    // Every note of the patched score survives with the same tick, length and pitch on its track.
    for (const auto& t : c.tracks) {
        auto it = std::find_if(back.value().tracks.begin(), back.value().tracks.end(), [&](const Track& x) { return x.name == t.name; });
        QVERIFY2(it != back.value().tracks.end(), t.name.c_str());
        QCOMPARE(it->notes.size(), t.notes.size());
        for (const auto& n : t.notes) {
            const bool found = std::any_of(it->notes.begin(), it->notes.end(), [&](const Note& m) {
                return m.start == n.start && m.duration == n.duration && m.pitch == n.pitch && m.velocity == n.velocity;
            });
            QVERIFY2(found, (t.name + " note at " + std::to_string(n.start)).c_str());
        }
    }
    QVERIFY2(!hasErrors(validateComposition(c)), formatDiagnostics(validateComposition(c)).c_str());
}
}  // namespace

class TestMglPatch : public QObject {
    Q_OBJECT
private slots:
    // Foundational
    void textAndJsonAgree();
    void canonicalRoundtrip();
    // US1
    void fixturePatchMatchesOracle();
    void nothingChangesOutsideRegions();
    void patchedScoreIsValidMidi();
    // US2
    void locksRefuseAndLeaveScoreUnchanged();
    // US3
    void expressionEdits();
    // Error paths, robustness
    void negativeManifest();
    void randomPatchProperty();
    void parserFuzz();
};

void TestMglPatch::textAndJsonAgree() {
    const mgl::Document text = parseOk(std::string(kHeader) +
                                       "PATCH TRACK LEAD BARS 5..6 { CLEAR; CLEAR CONTROLS; NOTE D5 AT BAR 5 BEAT 3/2 LENGTH 1/8. VELOCITY 96 ARTICULATION STACCATO;"
                                       " VELOCITY 70; ARTICULATION accent; CC 64 = 127 AT BAR 5; BEND -200 AT BAR 6 BEAT 2 }");
    const mgl::Document json = parseOk(
        R"({"mgl_version":1,"ppq":480,"tempos":[{"bpm":120}],"meters":[{"numerator":4,"denominator":4}],"sections":[{"name":"S","bars":8}],
            "patches":[{"track":"LEAD","from":5,"to":6,"ops":[{"op":"clear","target":"all"},{"op":"clear","target":"controls"},
              {"op":"note","pitch":"D5","at":{"bar":5,"beat":"3/2"},"length":"1/8.","velocity":96,"articulation":"staccato"},
              {"op":"velocity","velocity":70},{"op":"articulation","articulation":"accent"},
              {"op":"cc","controller":64,"value":127,"at":{"bar":5}},{"op":"bend","value":-200,"at":{"bar":6,"beat":"2"}}]}]})");
    QVERIFY2(mgl::sameAst(text, json), (mgl::dumpCanonical(text) + "\n---\n" + mgl::dumpCanonical(json)).c_str());
    QCOMPARE(text.patches[0].ops.size(), std::size_t(7));
    QCOMPARE(*text.patches[0].ops[0].target, std::string("all"));  // CLEAR defaults to all
}

void TestMglPatch::canonicalRoundtrip() {
    const mgl::Document d = parseOk(readFile(fixture("patch/patches.mgl")));
    const std::string canon = mgl::dumpCanonical(d);
    auto again = mgl::loadJson(canon);
    QVERIFY2(again.ok(), describe(again.diagnostics).c_str());
    QVERIFY(mgl::sameAst(d, *again.document));
    QCOMPARE(mgl::dumpCanonical(*again.document), canon);
    QVERIFY2(mgl::validateSemantics(d).ok(), describe(mgl::validateSemantics(d).diagnostics).c_str());
}

void TestMglPatch::fixturePatchMatchesOracle() {
    const mgl::Document d = parseOk(readFile(fixture("patch/patches.mgl")));
    Composition c = base();
    auto r = mgl::applyPatches(c, d, timelineOf(d));
    QVERIFY2(r.ok, describe(r.diagnostics).c_str());
    const Json o = Json::parse(readFile(fixture("patch/oracle.json"))).value();
    auto check = [&](const std::string& trackName, const Json& want, const Json& region) {
        const Track* t = nullptr;
        for (const auto& x : c.tracks) if (x.name == trackName) t = &x;
        QVERIFY(t);
        const Tick rs = region.asArray()[0].asInt(), re = region.asArray()[1].asInt();
        std::vector<const Note*> inside;
        for (const auto& n : t->notes) if (n.start >= rs && n.end() <= re) inside.push_back(&n);
        QCOMPARE(inside.size(), want.asArray().size());
        for (std::size_t i = 0; i < inside.size(); ++i) {
            const auto& w = want.asArray()[i].asArray();
            const Note& n = *inside[i];
            const std::string where = trackName + " note " + std::to_string(i);
            QVERIFY2(n.id == static_cast<StableId>(w[0].asInt()) && n.start == w[1].asInt() && n.duration == w[2].asInt(), where.c_str());
            QVERIFY2(n.pitch == w[3].asInt() && n.velocity == w[4].asInt() && articulationName(n.articulation) == w[5].asString(), where.c_str());
            QVERIFY(!n.locked);
        }
    };
    check("LEAD", o["leadInside"], o["regions"]["LEAD"]);
    check("BASS", o["bassInside"], o["regions"]["BASS"]);
    const Track& lead = c.tracks[0];
    std::vector<std::vector<std::int64_t>> controls;
    for (const auto& e : lead.controls)
        if (e.tick >= 7680 && e.tick < 11520) controls.push_back({e.tick, static_cast<int>(e.type), e.a, e.b});
    std::vector<std::vector<std::int64_t>> want;
    for (const auto& e : o["leadControlsInside"].asArray()) {
        std::vector<std::int64_t> row;
        for (const auto& v : e.asArray()) row.push_back(v.asInt());
        want.push_back(row);
    }
    QCOMPARE(controls, want);
    QCOMPARE(static_cast<std::int64_t>(c.nextId), o["nextId"].asInt());
    const Json& rep = o["report"];
    QCOMPARE(r.report.notesAdded, static_cast<int>(rep["notesAdded"].asInt()));
    QCOMPARE(r.report.notesRemoved, static_cast<int>(rep["notesRemoved"].asInt()));
    QCOMPARE(r.report.notesModified, static_cast<int>(rep["notesModified"].asInt()));
    QCOMPARE(r.report.controlsAdded, static_cast<int>(rep["controlsAdded"].asInt()));
    QCOMPARE(r.report.controlsReplaced, static_cast<int>(rep["controlsReplaced"].asInt()));
    QCOMPARE(r.report.controlsRemoved, static_cast<int>(rep["controlsRemoved"].asInt()));
    QCOMPARE(static_cast<std::int64_t>(mgl::countCode(r.diagnostics, "mgl.patch.boundary_note")), rep["warnings"].asInt());
    // Boundary-crossing notes are untouched.
    for (const auto& idv : o["boundaryNoteIds"].asArray())
        QVERIFY(std::any_of(lead.notes.begin(), lead.notes.end(), [&](const Note& n) { return n.id == static_cast<StableId>(idv.asInt()) && n.velocity == 80; }));
}

void TestMglPatch::nothingChangesOutsideRegions() {
    const mgl::Document d = parseOk(readFile(fixture("patch/patches.mgl")));
    const Composition before = base();
    Composition after = before;
    QVERIFY(mgl::applyPatches(after, d, timelineOf(d)).ok);
    const std::vector<Region> regions = {{"LEAD", 7680, 11520}, {"BASS", 1920, 3840}};
    QCOMPARE(dump(masked(after, regions)), dump(masked(before, regions)));
    QVERIFY(dump(after) != dump(before));
}

void TestMglPatch::patchedScoreIsValidMidi() {
    const mgl::Document d = parseOk(readFile(fixture("patch/patches.mgl")));
    Composition c = base();
    QVERIFY(mgl::applyPatches(c, d, timelineOf(d)).ok);
    exportImportValid(c);
    // Composition save/load keeps the patch.
    auto loaded = compositionFromJson(toJson(c));
    QVERIFY(loaded.ok());
    QCOMPARE(dump(loaded.value()), dump(c));
}

void TestMglPatch::locksRefuseAndLeaveScoreUnchanged() {
    struct Case { const char* body; const char* code; };
    const std::vector<Case> cases = {
        {"PATCH TRACK PAD BAR 1 { VELOCITY 1 }", "mgl.patch.locked_track"},
        {"PATCH TRACK LEAD BAR 2 { CLEAR }", "mgl.patch.locked_note"},
        {"PATCH TRACK LEAD BAR 3 { VELOCITY 10 }", "mgl.patch.locked_note"},
        {"PATCH TRACK LEAD BAR 3 { ARTICULATION tenuto }", "mgl.patch.locked_note"},
        {"PATCH TRACK LEAD BAR 4 { NOTE C4 AT BAR 4 LENGTH 1/4 }", "mgl.patch.locked_chord"},
        {"PATCH TRACK LEAD BARS 3..4 { CLEAR NOTES }", "mgl.patch.locked_chord"},
        {"PATCH TRACK LEAD BAR 7 { CC 1 = 10 AT BAR 7 }", "mgl.patch.locked_section"},
        {"PATCH TRACK BASS BAR 1 { VELOCITY 20 }\nPATCH TRACK LEAD BARS 6..7 { VELOCITY 20 }", "mgl.patch.locked_section"},
    };
    const Composition original = base();
    for (const auto& k : cases) {
        const mgl::Document d = parseOk(std::string(kHeader) + k.body);
        QVERIFY2(mgl::validateSemantics(d).ok(), k.body);
        Composition c = original;
        auto r = mgl::applyPatches(c, d, timelineOf(d));
        QVERIFY2(!r.ok, k.body);
        QVERIFY2(mgl::countCode(r.diagnostics, k.code) >= 1, (std::string(k.body) + "\n" + describe(r.diagnostics)).c_str());
        QVERIFY2(dump(c) == dump(original), k.body);  // transactional: nothing changed, the first patch included
    }
    // Expression edits in a region with a locked chord are allowed (they do not change harmony).
    const mgl::Document ok = parseOk(std::string(kHeader) + "PATCH TRACK LEAD BAR 4 { CC 11 = 90 AT BAR 4; BEND 100 AT BAR 4 BEAT 2 }");
    Composition c = original;
    QVERIFY(mgl::applyPatches(c, ok, timelineOf(ok)).ok);
    // Setting the same velocity a locked note already has is not a change.
    const mgl::Document same = parseOk(std::string(kHeader) + "PATCH TRACK LEAD BAR 3 { VELOCITY 80 }");
    Composition c2 = original;
    auto r2 = mgl::applyPatches(c2, same, timelineOf(same));
    QVERIFY2(r2.ok, describe(r2.diagnostics).c_str());
    QCOMPARE(r2.report.notesModified, 0);
}

void TestMglPatch::expressionEdits() {
    const mgl::Document d = parseOk(std::string(kHeader) + "PATCH TRACK BASS BARS 3..4 { VELOCITY 64; ARTICULATION accent; CC 7 = 100 AT BAR 3 BEAT 2; "
                                                           "CC 7 = 90 AT BAR 3 BEAT 2; BEND -8192 AT BAR 4 BEAT 4; CLEAR CONTROLS; BEND 8191 AT BAR 4 }");
    Composition c = base();
    auto r = mgl::applyPatches(c, d, timelineOf(d));
    QVERIFY2(r.ok, describe(r.diagnostics).c_str());
    const Track& bass = c.tracks[1];
    for (const auto& n : bass.notes) {
        const bool inside = n.start >= 3840 && n.end() <= 7680;
        QCOMPARE(n.velocity, inside ? 64 : 70);
        QCOMPARE(n.articulation, inside ? Articulation::Accent : Articulation::Normal);
    }
    QCOMPARE(bass.controls.size(), std::size_t(1));  // CLEAR CONTROLS removed the CC and the first bend
    QCOMPARE(bass.controls[0].tick, Tick(5760));
    QCOMPARE(bass.controls[0].type, ControlType::PitchBend);
    QCOMPARE(bass.controls[0].b, 8191);
    QCOMPARE(r.report.controlsReplaced, 1);  // the second CC 7 at the same tick
    QCOMPARE(r.report.controlsRemoved, 2);
    QCOMPARE(r.report.notesModified, 4);
    exportImportValid(c);
}

void TestMglPatch::negativeManifest() {
    auto manifest = Json::parse(readFile(fixture("patch/cases.json")));
    QVERIFY(manifest.ok());
    QVERIFY(manifest.value().asArray().size() >= 30);
    const Composition original = base();
    for (const auto& k : manifest.value().asArray()) {
        const std::string name = k["name"].asString();
        const std::string input = k.contains("json") ? k["json"].asString()
                                                     : (k.contains("header") ? k["header"].asString() : std::string(kHeader)) + k["body"].asString();
        std::vector<mgl::Diagnostic> ds;
        auto parsed = mgl::parseAny(input);
        const bool applyStage = k["stage"].asString() == "apply";
        if (!parsed.ok()) {
            QVERIFY2(!applyStage, (name + ": did not parse\n" + describe(parsed.diagnostics)).c_str());
            ds = parsed.diagnostics;
        } else {
            auto sem = mgl::validateSemantics(*parsed.document);
            if (!sem.ok()) {
                QVERIFY2(!applyStage, (name + ": semantic errors\n" + describe(sem.diagnostics)).c_str());
                ds = sem.diagnostics;
            } else {
                QVERIFY2(applyStage, (name + ": expected a static error").c_str());
                auto tl = mgl::buildTimeline(*parsed.document);
                QVERIFY2(tl.ok(), name.c_str());
                Composition c = original;
                auto r = mgl::applyPatches(c, *parsed.document, *tl.timeline);
                QVERIFY2(!r.ok, name.c_str());
                QVERIFY2(dump(c) == dump(original), (name + ": composition changed").c_str());
                ds = r.diagnostics;
            }
        }
        for (const auto& e : k["expect"].asArray()) {
            const std::string want = e.asString();
            const auto at = want.find('@');
            const std::string code = want.substr(0, at);
            const bool found = std::any_of(ds.begin(), ds.end(), [&](const mgl::Diagnostic& x) {
                return x.code == code && (at == std::string::npos || x.path == want.substr(at + 1));
            });
            QVERIFY2(found, (name + ": missing " + want + "\n" + describe(ds)).c_str());
        }
    }
}

void TestMglPatch::randomPatchProperty() {
    std::mt19937 rng(155);
    const Composition original = base();
    const char* tracks[] = {"LEAD", "BASS", "PAD"};
    const char* pitches[] = {"C4", "E4", "G4", "B4", "D5", "C2"};
    const char* lengths[] = {"1/4", "1/8", "1/2", "1/16", "1/8t"};
    const char* arts[] = {"normal", "staccato", "legato", "accent", "tenuto", "marcato"};
    int applied = 0, refused = 0;
    QElapsedTimer timer;
    timer.start();
    for (int iter = 0; iter < 1000; ++iter) {
        const int from = 1 + static_cast<int>(rng() % 8);
        const int to = std::min(8, from + static_cast<int>(rng() % 2));
        const std::string track = tracks[rng() % 3];
        std::string body = "PATCH TRACK " + track + " BARS " + std::to_string(from) + ".." + std::to_string(to) + " {";
        const int nops = 1 + static_cast<int>(rng() % 4);
        for (int k = 0; k < nops; ++k) {
            const int bar = from + static_cast<int>(rng() % (to - from + 1));
            const std::string at = " AT BAR " + std::to_string(bar) + " BEAT " + std::to_string(1 + rng() % 4);
            switch (rng() % 6) {
                case 0: body += std::string(" CLEAR ") + (rng() % 2 ? "NOTES" : "ALL"); break;
                case 1: body += std::string(" NOTE ") + pitches[rng() % 6] + at + " LENGTH " + lengths[rng() % 5] + " VELOCITY " + std::to_string(1 + rng() % 127); break;
                case 2: body += " VELOCITY " + std::to_string(1 + rng() % 127); break;
                case 3: body += std::string(" ARTICULATION ") + arts[rng() % 6]; break;
                case 4: body += " CC " + std::to_string(rng() % 128) + " = " + std::to_string(rng() % 128) + at; break;
                default: body += " BEND " + std::to_string(static_cast<int>(rng() % 16384) - 8192) + at; break;
            }
            if (k + 1 < nops) body += ";";
        }
        body += " }";
        const mgl::Document d = parseOk(std::string(kHeader) + body);
        QVERIFY2(mgl::validateSemantics(d).ok(), body.c_str());
        Composition c = original;
        auto r = mgl::applyPatches(c, d, timelineOf(d));
        if (!r.ok) {
            ++refused;
            QVERIFY2(dump(c) == dump(original), body.c_str());
            continue;
        }
        ++applied;
        const Tick rs = static_cast<Tick>(from - 1) * 1920, re = static_cast<Tick>(to) * 1920;
        QVERIFY2(dump(masked(c, {{track, rs, re}})) == dump(masked(original, {{track, rs, re}})), body.c_str());
        for (const auto& t : c.tracks)
            for (const auto& n : t.notes)
                QVERIFY(n.pitch >= 0 && n.pitch <= 127 && n.velocity >= 1 && n.velocity <= 127 && n.duration > 0);
        if (iter % 50 == 0) exportImportValid(c);
    }
    QVERIFY(applied > 200 && refused > 50);
    qInfo("random patches: %d applied, %d refused transactionally, %lld ms", applied, refused, static_cast<long long>(timer.elapsed()));
}

void TestMglPatch::parserFuzz() {
    const std::vector<std::string> vocab = {"CLEAR", "NOTES", "NOTE", "C4", "AT", "BAR", "5", "BEAT", "2", "LENGTH", "1/4", "VELOCITY", "90",
                                            "ARTICULATION", "staccato", "CC", "64", "=", "BEND", "-1", ";", "}", "{", ".."};
    std::mt19937 rng(1550);
    int accepted = 0;
    for (int iter = 0; iter < 3000; ++iter) {
        std::string text = std::string(kHeader) + "PATCH TRACK LEAD BARS 5..6 { CLEAR";
        const int n = rng() % 2 ? static_cast<int>(rng() % 10) : 0;
        for (int k = 0; k < n; ++k) text += " " + vocab[rng() % vocab.size()];
        if (rng() % 4) text += " }";
        auto r = mgl::parseText(text);
        if (!r.ok()) { QVERIFY(mgl::hasErrors(r.diagnostics)); continue; }
        ++accepted;
        const std::string canon = mgl::dumpCanonical(*r.document);
        auto again = mgl::loadJson(canon);
        QVERIFY2(again.ok() && mgl::dumpCanonical(*again.document) == canon, text.c_str());
    }
    QVERIFY(accepted > 50);
}

MG_QTEST_GUILESS_MAIN(test_mgl_patch, TestMglPatch)
#include "test_mgl_patch.moc"
