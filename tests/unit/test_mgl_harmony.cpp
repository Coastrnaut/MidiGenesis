// MG-152 MGL harmony language: roman numerals and absolute chords, voicings, cadence goals, modulations and locked
// segments. Acceptance: transposed and mixed-meter fixtures preserve intent and lock boundaries. Oracles are
// hand-computed (tests/fixtures/mgl/harmony/oracle.json). Slots are defined out of line (moc and raw strings).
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
#include "midigenesis/mgl/harmony.h"
#include "midigenesis/mgl/lexer.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/mgl/semantic.h"
#include "midigenesis/mgl/timeline.h"
#include "midigenesis/theory/theory.h"

using namespace mg;
using namespace mg::mgl;

namespace {
std::string readFile(const QString& path) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return {};
    std::string s = f.readAll().toStdString();
    s.erase(std::remove(s.begin(), s.end(), '\r'), s.end());
    return s;
}
QString fixture(const QString& rel) { return QStringLiteral(MG_FIXTURE_DIR) + "/mgl/" + rel; }
std::string describe(const std::vector<Diagnostic>& ds) {
    std::string s;
    for (const auto& d : ds) s += formatDiagnostic(d) + " [" + d.path + "]\n";
    return s;
}
Document parseOk(const std::string& text) {
    auto r = parseAny(text);
    if (!r.ok()) qFatal("parse failed: %s", describe(r.diagnostics).c_str());
    return *r.document;
}
struct Realized {
    Document doc;
    MusicalTimeline timeline;
    HarmonyRealization harmony;
};
Realized realizeOk(const Document& doc) {
    auto sem = validateSemantics(doc);
    if (!sem.ok()) qFatal("semantics failed: %s", describe(sem.diagnostics).c_str());
    auto tl = buildTimeline(doc);
    if (!tl.ok()) qFatal("timeline failed: %s", describe(tl.diagnostics).c_str());
    auto h = realizeHarmony(doc, *tl.timeline);
    if (!h.ok()) qFatal("harmony failed: %s", describe(h.diagnostics).c_str());
    return Realized{doc, *tl.timeline, h};
}
const char* kFixtures[] = {"common_time", "mixed_meter", "pickup_compound"};
Document fixtureDoc(const char* name) { return parseOk(readFile(fixture(QString("harmony/%1.mgl").arg(name)))); }
int pcOf(int v) { return ((v % 12) + 12) % 12; }

std::vector<std::pair<Tick, Tick>> lockedRegions(const HarmonyRealization& h) {
    std::vector<std::pair<Tick, Tick>> out;
    for (const auto& s : h.spans) {
        if (!s.locked) continue;
        if (!out.empty() && out.back().second == s.start) out.back().second = s.end;
        else out.emplace_back(s.start, s.end);
    }
    return out;
}
std::string compositionDump(const Composition& c) { return toJson(c).dump(2); }
}  // namespace

class TestMglHarmony : public QObject {
    Q_OBJECT
private slots:
    // Foundational: notation, lexer, schema, parser
    void romanNotation();
    void lexerRomanWords();
    void jsonAndTextFormsAgree();
    void canonicalRoundtrip();
    // US1
    void fixturesMatchOracle();
    void placementRules();
    // US2
    void lockBoundariesOnBarStarts();
    void chordEventsCarryLocks();
    void applyHarmonyRefusesLockedChange();
    // US3
    void transpositionPreservesIntent();
    void transposedFixtureSpelling();
    // US4
    void modulationKeyInForce();
    void cadenceGoals();
    void voicings();
    // Error paths, robustness
    void negativeManifest();
    void seededFuzz();
    void largePlanPerformance();
};

void TestMglHarmony::romanNotation() {
    for (const char* ok : {"I", "ii", "iii", "IV", "V7", "vi", "viio7", "bVII", "#iv", "V7/V", "V/ii", "IVmaj7", "ii7", "III+", "Isus4"})
        QVERIFY2(isRomanNumeral(ok), ok);
    for (const char* bad : {"", "C", "Dm", "X", "V/", "V/X", "bb", "#", "V7/V/V", "V-7", "v(9)", "Bb"})
        QVERIFY2(!isRomanNumeral(bad), bad);
    // Chord symbols and roman numerals never overlap.
    for (const char* chord : {"C", "Dm", "Bb", "F#m7", "C/E", "G7"}) QVERIFY2(!isRomanNumeral(chord), chord);
}

void TestMglHarmony::lexerRomanWords() {
    auto r = lex("V7/V #iv bVII viio7 Dm/F IV");
    QVERIFY2(r.ok(), describe(r.diagnostics).c_str());
    std::vector<std::string> texts;
    for (const auto& t : r.tokens) if (t.kind != TokenKind::EndOfInput) texts.push_back(t.text);
    QCOMPARE(texts, (std::vector<std::string>{"V7/V", "#iv", "bVII", "viio7", "Dm/F", "IV"}));
    // '#' not followed by a numeral letter stays a lexical error (historical behaviour).
    auto hash = lex("# comment");
    QVERIFY(!hash.ok());
    QCOMPARE(hash.diagnostics[0].code, std::string("mgl.lex.unexpected_char"));
    for (const char* kw : {"CADENCE", "LOCK", "MODULATE", "VOICING"}) QVERIFY2(isKeyword(kw), kw);
}

void TestMglHarmony::jsonAndTextFormsAgree() {
    const Document text = fixtureDoc("mixed_meter");
    const Document json = parseOk(
        R"({"mgl_version":1,"key":{"tonic":"C","mode":"major"},
            "meters":[{"numerator":4,"denominator":4},{"numerator":7,"denominator":8,"bar":3},{"numerator":3,"denominator":4,"bar":5}],
            "sections":[{"name":"A","bars":6}],
            "harmonies":[{"name":"main","bars":[["I"],["F","G"],["vi"],["Dm","G7"],{"repeat":1,"bars":[["V7"],["i"]]}],
              "modulations":[{"bar":5,"key":{"tonic":"A","mode":"minor"}}],
              "locks":[{"from":2,"to":3},{"from":3,"to":3}],
              "cadences":[{"type":"authentic","bar":6}],
              "voicing":"drop2"}]})");
    QVERIFY2(sameAst(text, json), (dumpCanonical(text) + "\n---\n" + dumpCanonical(json)).c_str());
    QCOMPARE(text.harmonies[0].locks.size(), std::size_t(2));
    QCOMPARE(*text.harmonies[0].voicing, std::string("drop2"));
    QCOMPARE(text.harmonies[0].modulations[0].tonic, std::string("A"));
    QCOMPARE(text.harmonies[0].cadences[0].type, std::string("authentic"));
}

void TestMglHarmony::canonicalRoundtrip() {
    for (const char* name : kFixtures) {
        const Document d = fixtureDoc(name);
        const std::string canon = dumpCanonical(d);
        auto again = loadJson(canon);
        QVERIFY2(again.ok(), describe(again.diagnostics).c_str());
        QVERIFY(sameAst(d, *again.document));
        QCOMPARE(dumpCanonical(*again.document), canon);
    }
    // A harmony without the new items serializes exactly as before (no new keys).
    const Document plain = parseOk("MGL 1\nHARMONY { Dm | Bb }");
    QCOMPARE(dumpCanonical(plain), std::string("{\n  \"harmonies\": [\n    {\n      \"bars\": [\n        [\n          \"Dm\"\n        ],\n"
                                               "        [\n          \"Bb\"\n        ]\n      ],\n      \"name\": \"main\"\n    }\n  ],\n"
                                               "  \"mgl_version\": 1\n}\n"));
}

void TestMglHarmony::fixturesMatchOracle() {
    auto oracle = Json::parse(readFile(fixture("harmony/oracle.json")));
    QVERIFY(oracle.ok());
    for (const char* name : kFixtures) {
        const Realized r = realizeOk(fixtureDoc(name));
        const auto& want = oracle.value()[name]["spans"].asArray();
        QVERIFY2(r.harmony.spans.size() == want.size(), name);
        for (std::size_t i = 0; i < want.size(); ++i) {
            const auto& w = want[i].asArray();
            const ChordSpan& s = r.harmony.spans[i];
            const std::string where = std::string(name) + " span " + std::to_string(i);
            QVERIFY2(s.start == w[0].asInt() && s.end == w[1].asInt(), where.c_str());
            QVERIFY2(s.symbol == w[2].asString(), (where + " symbol " + s.symbol).c_str());
            QVERIFY2(s.text == w[3].asString(), where.c_str());
            QVERIFY2(s.harmonyBar == w[4].asInt(), where.c_str());
            QVERIFY2(s.locked == w[5].asBool(), where.c_str());
            QVERIFY2(s.key.tonic + " " + s.key.mode == w[6].asString(), where.c_str());
            QVERIFY2(s.roman == isRomanNumeral(s.text), where.c_str());
        }
    }
}

void TestMglHarmony::placementRules() {
    // No sections: the first harmony is placed from bar 1 for its own length.
    auto a = realizeOk(parseOk("MGL 1\nHARMONY first { C | G }\nHARMONY second { F }"));
    QCOMPARE(a.harmony.spans.size(), std::size_t(2));
    QCOMPARE(a.harmony.spans[1].start, Tick(1920));
    QCOMPARE(a.harmony.spans[0].harmony, std::string("first"));
    // A section without HARMONY uses "main" when declared; otherwise it carries no harmony.
    auto b = realizeOk(parseOk("MGL 1\nSECTION A 2 BARS\nSECTION B 1 BARS { HARMONY other }\nHARMONY main { C }\nHARMONY other { Am }"));
    QCOMPARE(b.harmony.spans.size(), std::size_t(3));
    QCOMPARE(b.harmony.spans[1].symbol, std::string("C"));
    QCOMPARE(b.harmony.spans[2].symbol, std::string("Am"));
    QCOMPARE(b.harmony.spans[2].bar, 3);
    auto c = realizeOk(parseOk("MGL 1\nSECTION A 2 BARS\nHARMONY other { Am }"));
    QVERIFY(c.harmony.spans.empty());
    // Three chords split a 4/4 bar into exact thirds; repeat groups unroll.
    auto d = realizeOk(parseOk("MGL 1\nHARMONY { C F G | [ Am | Dm ] x2 }"));
    QCOMPARE(d.harmony.spans.size(), std::size_t(7));
    QCOMPARE(d.harmony.spans[1].start, Tick(640));
    QCOMPARE(d.harmony.spans[6].harmonyBar, 5);
    QCOMPARE(expandHarmonyBars(d.doc.harmonies[0]).size(), std::size_t(5));
}

void TestMglHarmony::lockBoundariesOnBarStarts() {
    auto oracle = Json::parse(readFile(fixture("harmony/oracle.json")));
    QVERIFY(oracle.ok());
    for (const char* name : kFixtures) {
        const Realized r = realizeOk(fixtureDoc(name));
        const auto regions = lockedRegions(r.harmony);
        const auto& want = oracle.value()[name]["lockedRegions"].asArray();
        QVERIFY2(regions.size() == want.size(), name);
        for (std::size_t i = 0; i < want.size(); ++i) {
            QCOMPARE(regions[i].first, Tick(want[i].asArray()[0].asInt()));
            QCOMPARE(regions[i].second, Tick(want[i].asArray()[1].asInt()));
        }
        // Every locked span starts and ends exactly on timeline bar boundaries.
        for (const auto& s : r.harmony.spans) {
            if (!s.locked) continue;
            QCOMPARE(s.start >= r.timeline.barStart(s.bar).value(), true);
            QCOMPARE(s.end <= r.timeline.barStart(s.bar + 1).value(), true);
        }
        for (const auto& [start, end] : regions) {
            bool startOk = false, endOk = false;
            for (int bar = r.timeline.firstBar(); bar <= 64; ++bar) {
                startOk = startOk || r.timeline.barStart(bar).value() == start;
                endOk = endOk || r.timeline.barStart(bar).value() == end;
            }
            QVERIFY2(startOk && endOk, name);
        }
    }
}

void TestMglHarmony::chordEventsCarryLocks() {
    const Realized r = realizeOk(fixtureDoc("common_time"));
    const auto events = toChordEvents(r.harmony);
    QCOMPARE(events.size(), r.harmony.spans.size());
    QCOMPARE(events[0].symbol, std::string("Dm"));
    QCOMPARE(events[0].roman, std::string("i"));
    QCOMPARE(events[0].root, 2);
    QCOMPARE(events[0].pitchClasses, (std::vector<int>{2, 5, 9}));
    QVERIFY(events[0].locked && events[1].locked && !events[2].locked);
    QCOMPARE(events[3].start, Tick(4800));
    QCOMPARE(events[3].duration, Tick(960));
    const Realized m = realizeOk(fixtureDoc("mixed_meter"));
    const auto me = toChordEvents(m.harmony);
    QCOMPARE(me[1].roman, std::string(""));  // absolute chords carry no roman text
    QCOMPARE(me[1].symbol, std::string("F"));
}

void TestMglHarmony::applyHarmonyRefusesLockedChange() {
    const auto locked = toChordEvents(realizeOk(fixtureDoc("common_time")).harmony);
    Composition c;
    c.title = "lock test";
    QVERIFY(applyHarmony(c, locked).ok());
    QCOMPARE(c.chords.size(), locked.size());
    const std::string before = compositionDump(c);
    // A different opening would change locked chords: refused, nothing changes.
    const auto other = toChordEvents(realizeOk(parseOk("MGL 1\nKEY D_MINOR\nHARMONY { iv | VI | iv V7 | i }")).harmony);
    auto refused = applyHarmony(c, other);
    QVERIFY(!refused.ok());
    QCOMPARE(refused.error().code, std::string("mgl.harm.locked"));
    QCOMPARE(compositionDump(c), before);
    // Dropping a locked chord entirely is also a change.
    auto shorter = locked;
    shorter.erase(shorter.begin());
    QCOMPARE(applyHarmony(c, shorter).error().code, std::string("mgl.harm.locked"));
    QCOMPARE(compositionDump(c), before);
    // Reproducing the locked chords while changing unlocked ones is allowed.
    const auto unlockedChange = toChordEvents(realizeOk(parseOk("MGL 1\nKEY D_MINOR\nHARMONY { i | VI | ii V | i }")).harmony);
    QVERIFY(applyHarmony(c, unlockedChange).ok());
    QCOMPARE(c.chords[2].symbol, std::string("Em"));
    QVERIFY(c.chords[0].locked && c.chords[1].locked);  // a harmony write never removes an existing lock
    QVERIFY(!c.chords[2].locked);
}

void TestMglHarmony::transpositionPreservesIntent() {
    int compared = 0;
    for (const char* name : kFixtures) {
        const Realized base = realizeOk(fixtureDoc(name));
        for (int k = -11; k <= 11; ++k) {
            auto t = transposeHarmony(base.doc, k);
            QVERIFY2(t.ok(), name);
            const Realized moved = realizeOk(t.value());
            QVERIFY2(moved.harmony.spans.size() == base.harmony.spans.size(), name);
            for (std::size_t i = 0; i < base.harmony.spans.size(); ++i) {
                const ChordSpan& a = base.harmony.spans[i];
                const ChordSpan& b = moved.harmony.spans[i];
                const std::string where = std::string(name) + " k=" + std::to_string(k) + " span " + std::to_string(i);
                QVERIFY2(a.start == b.start && a.end == b.end && a.bar == b.bar, where.c_str());
                QVERIFY2(a.harmonyBar == b.harmonyBar && a.locked == b.locked && a.roman == b.roman, where.c_str());
                QVERIFY2(a.quality == b.quality, where.c_str());
                if (a.roman) QVERIFY2(a.text == b.text, where.c_str());
                QVERIFY2(b.root == pcOf(a.root + k), where.c_str());
                QVERIFY2((a.bass < 0) == (b.bass < 0) && (a.bass < 0 || b.bass == pcOf(a.bass + k)), where.c_str());
                QVERIFY2(theory::pitchClassFromName(b.key.tonic).value() == pcOf(theory::pitchClassFromName(a.key.tonic).value() + k), where.c_str());
                QVERIFY2(a.key.mode == b.key.mode, where.c_str());
                QVERIFY2(a.voicing.size() == b.voicing.size(), where.c_str());
                ++compared;
            }
            QCOMPARE(lockedRegions(moved.harmony), lockedRegions(base.harmony));
            QCOMPARE(t.value().harmonies.size(), base.doc.harmonies.size());
            for (std::size_t h = 0; h < base.doc.harmonies.size(); ++h) {
                QCOMPARE(t.value().harmonies[h].voicing, base.doc.harmonies[h].voicing);
                QCOMPARE(t.value().harmonies[h].cadences.size(), base.doc.harmonies[h].cadences.size());
                QCOMPARE(t.value().harmonies[h].locks.size(), base.doc.harmonies[h].locks.size());
            }
        }
    }
    QVERIFY(compared >= 23 * 19);
    QVERIFY(transposeHarmony(Document{}, 24).ok());
    QCOMPARE(transposeHarmony(Document{}, 25).error().code, std::string("mgl.harm.transpose_range"));
}

void TestMglHarmony::transposedFixtureSpelling() {
    auto t = transposeHarmony(fixtureDoc("common_time"), 2);
    QVERIFY(t.ok());
    QCOMPARE(t.value().key->tonic, std::string("E"));
    const Realized r = realizeOk(t.value());
    QCOMPARE(r.harmony.spans[2].text, std::string("iv"));
    QCOMPARE(r.harmony.spans[2].symbol, std::string("Am"));
    QCOMPARE(r.harmony.spans[1].symbol, std::string("C"));
    auto m = transposeHarmony(fixtureDoc("mixed_meter"), 2);
    QVERIFY(m.ok());
    QCOMPARE(m.value().harmonies[0].bars[1].chords, (std::vector<std::string>{"G", "A"}));
    QCOMPARE(m.value().harmonies[0].modulations[0].tonic, std::string("B"));
    auto flat = transposeHarmony(parseOk("MGL 1\nKEY C_MAJOR\nHARMONY { C/E | G7 }"), 5);
    QVERIFY(flat.ok());
    QCOMPARE(flat.value().key->tonic, std::string("F"));
    QCOMPARE(flat.value().harmonies[0].bars[0].chords[0], std::string("F/A"));
    QCOMPARE(flat.value().harmonies[0].bars[1].chords[0], std::string("C7"));
    auto back = transposeHarmony(transposeHarmony(fixtureDoc("mixed_meter"), 7).value(), -7);
    QVERIFY(back.ok());
    QVERIFY(sameAst(back.value(), fixtureDoc("mixed_meter")));
}

void TestMglHarmony::modulationKeyInForce() {
    const Realized r = realizeOk(parseOk("MGL 1\nKEY D_MINOR\nHARMONY { i | i | i ; MODULATE A_MINOR AT BAR 2; MODULATE F_MAJOR AT BAR 3 }"));
    QCOMPARE(r.harmony.spans[0].symbol, std::string("Dm"));
    QCOMPARE(r.harmony.spans[1].symbol, std::string("Am"));
    QCOMPARE(r.harmony.spans[2].symbol, std::string("Fm"));  // lowercase i in a major key is minor
    QCOMPARE(r.harmony.spans[2].key.mode, std::string("major"));
    // Modulation alone gives romans a key even without a document key.
    const Realized k = realizeOk(parseOk("MGL 1\nHARMONY { I ; MODULATE G_MAJOR AT BAR 1 }"));
    QCOMPARE(k.harmony.spans[0].symbol, std::string("G"));
}

void TestMglHarmony::cadenceGoals() {
    QVERIFY(validateSemantics(parseOk("MGL 1\nKEY D_MINOR\nHARMONY { iv | V | i ; CADENCE AUTHENTIC }")).ok());
    QVERIFY(validateSemantics(parseOk("MGL 1\nKEY C_MAJOR\nHARMONY { I | V | vi ; CADENCE DECEPTIVE }")).ok());
    QVERIFY(validateSemantics(parseOk("MGL 1\nKEY C_MAJOR\nHARMONY { I | IV | I | ii V ; CADENCE PLAGAL AT BAR 3; CADENCE HALF }")).ok());
    // MG-4137: chord names are read in the key in force and checked too; a wrong goal by name is a warning with the same
    // code, so the plan still opens (C -> Dm is I -> ii, not a cadence).
    auto named = validateSemantics(parseOk("MGL 1\nKEY C_MAJOR\nHARMONY { C | Dm ; CADENCE AUTHENTIC }"));
    QVERIFY(named.ok());
    QCOMPARE(countCode(named.diagnostics, "mgl.harm.cadence_mismatch"), std::size_t(1));
    QVERIFY(validateSemantics(parseOk("MGL 1\nKEY C_MAJOR\nHARMONY { C | G7 | C ; CADENCE AUTHENTIC }")).ok());
    auto bad = validateSemantics(parseOk("MGL 1\nKEY C_MAJOR\nHARMONY { I | V | vi ; CADENCE AUTHENTIC }"));
    QCOMPARE(countCode(bad.diagnostics, "mgl.harm.cadence_mismatch"), std::size_t(1));
}

void TestMglHarmony::voicings() {
    struct Case { const char* voicing; const char* chord; std::vector<int> want; };
    const std::vector<Case> cases = {
        {"CLOSE", "Cmaj7", {60, 64, 67, 71}}, {"OPEN", "Cmaj7", {60, 67, 71, 76}}, {"DROP2", "Cmaj7", {55, 60, 64, 71}},
        {"DROP3", "Cmaj7", {52, 60, 67, 71}}, {"SPREAD", "Cmaj7", {48, 64, 67, 71}}, {"CLOSE", "C", {60, 64, 67}},
        {"DROP3", "C", {48, 52, 67}},  // MG-2035: three voices: drop 2 and 3 (second and third from the top down)
        {"OPEN", "Am", {69, 76, 84}},  // A3 is above middle C: close = 69 72 76, 2nd-lowest raised
    };
    for (const auto& c : cases) {
        const Realized r = realizeOk(parseOk(std::string("MGL 1\nHARMONY { ") + c.chord + " ; VOICING " + c.voicing + " }"));
        QVERIFY2(r.harmony.spans.size() == 1, c.voicing);
        QVERIFY2(r.harmony.spans[0].voicing == c.want, (std::string(c.voicing) + " " + c.chord).c_str());
    }
    const Realized dflt = realizeOk(parseOk("MGL 1\nHARMONY { Cmaj7 }"));
    QCOMPARE(dflt.harmony.spans[0].voicing, (std::vector<int>{60, 64, 67, 71}));  // default is close
}

void TestMglHarmony::negativeManifest() {
    auto manifest = Json::parse(readFile(fixture("harmony/cases.json")));
    QVERIFY(manifest.ok());
    QVERIFY(manifest.value().asArray().size() >= 25);
    for (const auto& c : manifest.value().asArray()) {
        const std::string name = c["name"].asString();
        std::vector<Diagnostic> ds;
        auto parsed = parseAny(c["input"].asString());
        if (!parsed.ok()) {
            ds = parsed.diagnostics;
        } else {
            auto sem = validateSemantics(*parsed.document);
            if (!sem.ok()) {
                ds = sem.diagnostics;
            } else {
                auto tl = buildTimeline(*parsed.document);
                QVERIFY2(tl.ok(), name.c_str());
                ds = realizeHarmony(*parsed.document, *tl.timeline).diagnostics;
            }
        }
        QVERIFY2(hasErrors(ds), (name + ": expected an error").c_str());
        for (const auto& e : c["expect"].asArray()) {
            const std::string want = e.asString();
            const auto at = want.find('@');
            const std::string code = want.substr(0, at);
            const bool found = std::any_of(ds.begin(), ds.end(), [&](const Diagnostic& d) {
                return d.code == code && (at == std::string::npos || d.path == want.substr(at + 1));
            });
            QVERIFY2(found, (name + ": missing " + want + "\n" + describe(ds)).c_str());
        }
        for (const auto& d : ds) QVERIFY2(!d.message.empty(), name.c_str());
    }
}

void TestMglHarmony::seededFuzz() {
    const std::vector<std::string> vocab = {"I", "ii", "V7", "V7/V", "bVII", "#iv", "viio7", "C", "Dm", "G7", "|", "[", "]", "x2", ";",
                                            "VOICING", "DROP2", "CADENCE", "HALF", "AT", "BAR", "3", "MODULATE", "A_MINOR", "LOCK",
                                            "BARS", "1..2", "2", "}", "{", "..", "#", "/"};
    std::mt19937 rng(152);
    int accepted = 0;
    for (int iter = 0; iter < 3000; ++iter) {
        std::string text = "MGL 1\nKEY C_MAJOR\nHARMONY { I | V";
        const int n = static_cast<int>(rng() % 14);
        for (int k = 0; k < n; ++k) text += " " + vocab[rng() % vocab.size()];
        if (rng() % 2) text += " }";
        auto r = parseText(text);
        if (!r.ok()) { QVERIFY(hasErrors(r.diagnostics)); continue; }
        ++accepted;
        const std::string canon = dumpCanonical(*r.document);
        auto again = loadJson(canon);
        QVERIFY2(again.ok() && dumpCanonical(*again.document) == canon, text.c_str());
        auto sem = validateSemantics(*r.document);
        if (!sem.ok()) continue;
        auto tl = buildTimeline(*r.document);
        if (tl.ok()) (void)realizeHarmony(*r.document, *tl.timeline);
    }
    QVERIFY(accepted > 50);
}

void TestMglHarmony::largePlanPerformance() {
    std::string text = "MGL 1\nKEY C_MAJOR\nMETER 4/4\nMETER 7/8 AT BAR 300\nSECTION A 1024 BARS\nHARMONY { I | vi | ii7 V7 | I ; LOCK BARS 1..2; CADENCE AUTHENTIC }";
    const Document d = parseOk(text);
    QElapsedTimer timer;
    timer.start();
    const Realized r = realizeOk(d);
    const qint64 ms = timer.elapsed();
    QCOMPARE(r.harmony.spans.size(), std::size_t(1024 + 256));
    QVERIFY2(ms < 2000, qPrintable(QString("realization took %1 ms").arg(ms)));
    qInfo("1024-bar realization: %lld ms", static_cast<long long>(ms));
}

MG_QTEST_GUILESS_MAIN(test_mgl_harmony, TestMglHarmony)
#include "test_mgl_harmony.moc"
