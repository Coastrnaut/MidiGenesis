// MG-153 MGL motif language: pitch/interval/rest/duration motifs, exact transforms, phrases and recurrence references.
// Acceptance: stable motif identity and exact transforms; circular references refused. Oracles and golden identities
// come from tests/fixtures/mgl/motif/ (computed outside the implementation); the test also re-derives identities with
// its own FNV-1a. Slots are defined out of line (moc and raw strings).
#include "mg_test_main.h"
#include <QtTest>

#include <QElapsedTimer>
#include <QFile>

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <random>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/mgl/motif.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/mgl/semantic.h"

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
MotifResolution resolveOk(const Document& d) {
    auto sem = validateSemantics(d);
    if (!sem.ok()) qFatal("semantics failed: %s", describe(sem.diagnostics).c_str());
    auto r = resolveMotifs(d);
    if (!r.ok()) qFatal("motifs failed: %s", describe(r.diagnostics).c_str());
    return r;
}
Json oracle() { return Json::parse(readFile(fixture("motif/oracle.json"))).value(); }
Json golden() { return Json::parse(readFile(fixture("motif/golden.json"))).value(); }

// Independent identity oracle (FNV-1a 64, offset basis 14695981039346656037, prime 1099511628211).
std::string fnvIdentity(const std::string& content) {
    std::uint64_t h = 14695981039346656037ull;
    for (unsigned char c : content) { h ^= c; h *= 1099511628211ull; }
    char buf[32];
    std::snprintf(buf, sizeof buf, "mot1-%016llx", static_cast<unsigned long long>(h));
    return buf;
}
std::vector<MotifNote> notesOf(const Json& arr) {
    std::vector<MotifNote> out;
    for (const auto& n : arr.asArray()) {
        MotifNote m;
        if (!n.asArray()[0].isNull()) m.pitch = static_cast<int>(n.asArray()[0].asInt());
        m.length = parseBeat(n.asArray()[1].asString()).value();
        out.push_back(m);
    }
    return out;
}
MotifTransform op(const char* name) { MotifTransform t; t.op = name; return t; }
MotifTransform transpose(int n) { auto t = op("transpose"); t.semitones = n; return t; }
MotifTransform invert(const char* axis) { auto t = op("invert"); t.axis = axis; return t; }
MotifTransform scale(const char* name, Rational f) { auto t = op(name); t.factor = f; return t; }
MotifTransform fragment(int a, int b) { auto t = op("fragment"); t.from = a; t.to = b; return t; }
std::vector<MotifNote> applyOk(const std::vector<MotifNote>& n, const MotifTransform& t) {
    auto r = applyTransform(n, t);
    if (!r.ok()) qFatal("transform failed: %s", r.error().message.c_str());
    return r.value();
}
const Document& fixtureDoc() {
    static const Document d = parseOk(readFile(fixture("motif/motifs.mgl")));
    return d;
}
}  // namespace

class TestMglMotif : public QObject {
    Q_OBJECT
private slots:
    // Foundational
    void textAndJsonAgree();
    void canonicalRoundtrip();
    // US1
    void resolvedMotifsMatchOracle();
    void defaultsAndRests();
    // US2
    void goldenIdentities();
    void identityIgnoresNameSpellingAndForm();
    // US3
    void transformOracle();
    void transformLaws();
    void transformErrors();
    void lineage();
    // US4
    void phrasesAndRecurrences();
    void cyclesRefused();
    void limits();
    // Error paths, robustness
    void negativeManifest();
    void seededFuzz();
};

void TestMglMotif::textAndJsonAgree() {
    const Document text = parseOk("MGL 1\nTHEME M { INTERVALS D5 3 R -4; RHYTHM 1/4 1/8 1/8 1/2; TRANSFORM AUGMENT 3/2; TRANSFORM FRAGMENT 1..2 }\n"
                                  "THEME N FROM M { TRANSFORM transpose -2; TRANSFORM Invert D5; TRANSFORM RETROGRADE; TRANSFORM DIMINISH 2 }\n"
                                  "PHRASE P { M; REST 1/8.; N TRANSPOSE 12 RETROGRADE; M }");
    const Document json = parseOk(
        R"({"mgl_version":1,
            "themes":[{"name":"M","intervals":{"start":"D5","steps":[3,"r",-4]},"rhythm":["1/4","1/8","1/8","1/2"],
                       "transforms":[{"op":"augment","factor":"3/2"},{"op":"fragment","from":1,"to":2}]},
                      {"name":"N","from":"M","transforms":[{"op":"transpose","semitones":-2},{"op":"invert","axis":"D5"},{"op":"retrograde"},
                                                            {"op":"diminish","factor":"2"}]}],
            "phrases":[{"name":"P","items":[{"ref":"M"},{"rest":"1/8."},
                       {"ref":"N","transforms":[{"op":"transpose","semitones":12},{"op":"retrograde"}]},{"ref":"M"}]}]})");
    QVERIFY2(sameAst(text, json), (dumpCanonical(text) + "\n---\n" + dumpCanonical(json)).c_str());
    QCOMPARE(text.phrases.size(), std::size_t(1));
    QCOMPARE(text.phrases[0].items.size(), std::size_t(4));
    QVERIFY(text.phrases[0].items[1].rest.has_value());
    QCOMPARE(text.themes[0].intervals->steps.size(), std::size_t(3));
    QVERIFY(!text.themes[0].intervals->steps[1].has_value());
    QCOMPARE(*text.themes[0].transforms[0].factor, Rational(3, 2));
}

void TestMglMotif::canonicalRoundtrip() {
    const Document& d = fixtureDoc();
    const std::string canon = dumpCanonical(d);
    auto again = loadJson(canon);
    QVERIFY2(again.ok(), describe(again.diagnostics).c_str());
    QVERIFY(sameAst(d, *again.document));
    QCOMPARE(dumpCanonical(*again.document), canon);
    // A theme without the new items serializes exactly as before.
    QCOMPARE(dumpCanonical(parseOk("MGL 1\nTHEME T { MOTIF C4 }")),
             std::string("{\n  \"mgl_version\": 1,\n  \"themes\": [\n    {\n      \"motif\": [\n        \"C4\"\n      ],\n      \"name\": \"T\"\n    }\n  ]\n}\n"));
}

void TestMglMotif::resolvedMotifsMatchOracle() {
    const auto r = resolveOk(fixtureDoc());
    const Json o = oracle();
    for (const auto& [name, want] : o["motifs"].asObject()) {
        QVERIFY2(r.motifs.count(name), name.c_str());
        QVERIFY2(r.motifs.at(name).notes == notesOf(want["notes"]), name.c_str());
        QCOMPARE(motifContent(r.motifs.at(name).notes), want["content"].asString());
    }
    for (const auto& [name, want] : o["phrases"].asObject()) {
        QVERIFY2(r.phrases.count(name), name.c_str());
        QVERIFY2(r.phrases.at(name).notes == notesOf(want["notes"]), name.c_str());
    }
}

void TestMglMotif::defaultsAndRests() {
    const auto r = resolveOk(parseOk("MGL 1\nTHEME A { MOTIF C4 R E4 }\nTHEME B { INTERVALS C4 R 4 R -4 }\nTHEME E { }"));
    QCOMPARE(r.motifs.at("A").notes.size(), std::size_t(3));
    for (const auto& n : r.motifs.at("A").notes) QCOMPARE(n.length, Rational(1, 4));
    QVERIFY(!r.motifs.at("A").notes[1].pitch);
    // Steps after a rest are relative to the previous sounding pitch.
    const auto& b = r.motifs.at("B").notes;
    QCOMPARE(b.size(), std::size_t(5));
    QCOMPARE(*b[2].pitch, 64);
    QCOMPARE(*b[4].pitch, 60);
    QVERIFY(r.motifs.at("E").notes.empty());
    QCOMPARE(r.motifs.at("E").identity, golden()["EMPTY"].asString());
    // Rests are unchanged by pitch transforms.
    const auto t = applyOk(r.motifs.at("A").notes, transpose(7));
    QVERIFY(!t[1].pitch);
    QCOMPARE(*t[2].pitch, 71);
}

void TestMglMotif::goldenIdentities() {
    const auto r = resolveOk(fixtureDoc());
    const Json g = golden();
    const Json o = oracle();
    int checked = 0;
    for (const auto& [key, value] : g.asObject()) {
        if (key == "_comment" || key == "EMPTY") continue;
        const bool phrase = key.rfind("PHRASE ", 0) == 0;
        const std::string name = phrase ? key.substr(7) : key;
        const std::string got = phrase ? r.phrases.at(name).identity : r.motifs.at(name).identity;
        QVERIFY2(got == value.asString(), (key + ": " + got).c_str());
        // The golden value is reproducible from the oracle content by an independent FNV-1a.
        const Json& entry = phrase ? o["phrases"][name] : o["motifs"][name];
        QCOMPARE(fnvIdentity(entry["content"].asString()), value.asString());
        ++checked;
    }
    QCOMPARE(checked, 13);
    QCOMPARE(motifIdentity({}), g["EMPTY"].asString());
    QCOMPARE(motifIdentity({}), fnvIdentity("mot1|"));
}

void TestMglMotif::identityIgnoresNameSpellingAndForm() {
    const auto r = resolveOk(fixtureDoc());
    QCOMPARE(r.motifs.at("SHARP").identity, r.motifs.at("FLAT").identity);
    QCOMPARE(r.motifs.at("MAIN").identity, r.motifs.at("MAIN_IV").identity);
    // Any change of one pitch or one length changes the identity.
    auto notes = r.motifs.at("MAIN").notes;
    const std::string base = motifIdentity(notes);
    notes[0].pitch = 75;
    QVERIFY(motifIdentity(notes) != base);
    notes = r.motifs.at("MAIN").notes;
    notes[3].length = Rational(1, 4);
    QVERIFY(motifIdentity(notes) != base);
    notes = r.motifs.at("MAIN").notes;
    notes[2].pitch = 79;  // rest becomes a note
    QVERIFY(motifIdentity(notes) != base);
    // Renaming the theme keeps the identity.
    const auto renamed = resolveOk(parseOk("MGL 1\nTHEME OTHER_NAME { MOTIF D5 F5 R A5; RHYTHM 1/4 1/8 1/8 1/2 }"));
    QCOMPARE(renamed.motifs.at("OTHER_NAME").identity, base);
}

void TestMglMotif::transformOracle() {
    std::vector<MotifNote> m = {{74, Rational(1, 4)}, {77, Rational(1, 8)}, {81, Rational(1, 2)}};
    const auto inv = applyOk(m, invert("D5"));
    QCOMPARE(*inv[0].pitch, 74);
    QCOMPARE(*inv[1].pitch, 71);
    QCOMPARE(*inv[2].pitch, 67);
    const auto aug = applyOk(m, scale("augment", Rational(3, 2)));
    QCOMPARE(aug[0].length, Rational(3, 8));
    QCOMPARE(aug[1].length, Rational(3, 16));
    const auto dim = applyOk(m, scale("diminish", Rational(3)));
    QCOMPARE(dim[2].length, Rational(1, 6));
    const auto frag = applyOk(m, fragment(2, 3));
    QCOMPARE(frag.size(), std::size_t(2));
    QCOMPARE(*frag[0].pitch, 77);
    const auto ret = applyOk(m, op("retrograde"));
    QCOMPARE(*ret[0].pitch, 81);
    QCOMPARE(ret[0].length, Rational(1, 2));
    const auto tr = applyOk(m, transpose(-12));
    QCOMPARE(*tr[2].pitch, 69);
}

void TestMglMotif::transformLaws() {
    std::mt19937 rng(153);
    const Rational lengths[] = {Rational(1, 4), Rational(1, 8), Rational(3, 16), Rational(1, 12), Rational(1, 2), Rational(5, 32)};
    const Rational factors[] = {Rational(2), Rational(3, 2), Rational(5, 4), Rational(3), Rational(1, 2)};
    for (int iter = 0; iter < 1000; ++iter) {
        std::vector<MotifNote> m;
        const int n = 1 + static_cast<int>(rng() % 12);
        for (int k = 0; k < n; ++k) {
            MotifNote note;
            if (rng() % 5 != 0) note.pitch = 40 + static_cast<int>(rng() % 41);
            note.length = lengths[rng() % 6];
            m.push_back(note);
        }
        const std::string id = motifIdentity(m);
        QVERIFY(applyOk(applyOk(m, op("retrograde")), op("retrograde")) == m);
        QVERIFY(applyOk(applyOk(m, invert("C4")), invert("C4")) == m);
        const int s = static_cast<int>(rng() % 21) - 10;
        QVERIFY(applyOk(applyOk(m, transpose(s)), transpose(-s)) == m);
        const Rational f = factors[rng() % 5];
        QVERIFY(applyOk(applyOk(m, scale("augment", f)), scale("diminish", f)) == m);
        QVERIFY(applyOk(m, fragment(1, n)) == m);
        QCOMPARE(motifIdentity(applyOk(applyOk(m, op("retrograde")), op("retrograde"))), id);
        // Total length scales exactly.
        QCOMPARE(totalLength(applyOk(m, scale("augment", f))), totalLength(m) * f);
    }
}

void TestMglMotif::transformErrors() {
    const std::vector<MotifNote> m = {{127, Rational(1, 4)}, {std::nullopt, Rational(1, 4)}};
    QCOMPARE(applyTransform(m, transpose(1)).error().code, std::string("mgl.motif.range"));
    QCOMPARE(applyTransform(m, invert("C0")).error().code, std::string("mgl.motif.range"));
    QCOMPARE(applyTransform(m, fragment(0, 1)).error().code, std::string("mgl.motif.fragment_range"));
    QCOMPARE(applyTransform(m, scale("augment", Rational(65))).error().code, std::string("mgl.motif.factor"));
    QCOMPARE(applyTransform(m, scale("diminish", Rational(1, 65))).error().code, std::string("mgl.motif.factor"));
    QCOMPARE(applyTransform(m, op("transpose")).error().code, std::string("mgl.motif.argument"));
    auto extra = op("retrograde");
    extra.axis = "C4";
    QCOMPARE(applyTransform(m, extra).error().code, std::string("mgl.motif.argument"));
    QCOMPARE(applyTransform(m, op("wiggle")).error().code, std::string("mgl.motif.argument"));
    QCOMPARE(applyTransform(m, invert("H4")).error().code, std::string("mgl.motif.argument"));
    // Repeated extreme scaling is refused before the exact fraction can overflow.
    std::vector<MotifNote> one = {{60, Rational(1, 4)}};
    bool refused = false;
    for (int k = 0; k < 20 && !refused; ++k) {
        auto r = applyTransform(one, scale("diminish", Rational(64)));
        if (!r.ok()) { refused = true; QCOMPARE(r.error().code, std::string("mgl.motif.factor")); }
        else one = r.value();
    }
    QVERIFY(refused);
}

void TestMglMotif::lineage() {
    const auto r = resolveOk(fixtureDoc());
    QCOMPARE(r.motifs.at("ANSWER").lineage, (std::vector<std::string>{"MAIN", "invert(D5)", "retrograde"}));
    QCOMPARE(r.motifs.at("QUICK").lineage, (std::vector<std::string>{"MAIN", "augment(3/2)", "transpose(-2)", "diminish(3)"}));
    QCOMPARE(r.motifs.at("MAIN").lineage, (std::vector<std::string>{}));
    // T017: a FROM theme with its own pitches uses its own content; transforms apply; lineage names the source.
    const auto own = resolveOk(parseOk("MGL 1\nTHEME SRC { MOTIF C4 D4 }\nTHEME V FROM SRC { MOTIF E4 G4; RHYTHM 1/8 1/8; TRANSFORM TRANSPOSE 2 }"));
    QCOMPARE(*own.motifs.at("V").notes[0].pitch, 66);
    QCOMPARE(*own.motifs.at("V").notes[1].pitch, 69);
    QCOMPARE(own.motifs.at("V").notes[1].length, Rational(1, 8));
    QCOMPARE(own.motifs.at("V").lineage, (std::vector<std::string>{"SRC", "transpose(2)"}));
    // T016: a transformed phrase reference contributes only its own recurrence record.
    const auto nest = resolveOk(parseOk("MGL 1\nTHEME M { MOTIF C4 }\nPHRASE IN { M; M }\nPHRASE OUT { IN; IN RETROGRADE }"));
    const auto& rec = nest.phrases.at("OUT").recurrences;
    QCOMPARE(rec.size(), std::size_t(4));  // IN + its 2 nested, then the transformed IN alone
    QCOMPARE(rec[3].ref, std::string("IN"));
    QCOMPARE(rec[3].offset, Rational(1, 2));
    QCOMPARE(rec[3].depth, 0);
}

void TestMglMotif::phrasesAndRecurrences() {
    const auto r = resolveOk(fixtureDoc());
    const Json o = oracle();
    for (const char* name : {"A", "B", "R"}) {
        const auto& got = r.phrases.at(name).recurrences;
        const auto& want = o["phrases"][name]["recurrences"].asArray();
        QVERIFY2(got.size() == want.size(), name);
        for (std::size_t i = 0; i < want.size(); ++i) {
            const std::string where = std::string(name) + " recurrence " + std::to_string(i);
            QVERIFY2(got[i].ref == want[i]["ref"].asString(), where.c_str());
            QVERIFY2(got[i].sourceIdentity == want[i]["source"].asString(), where.c_str());
            QVERIFY2(got[i].identity == want[i]["identity"].asString(), where.c_str());
            const std::string off = want[i]["offset"].asString();
            const Rational wantOffset = off == "0" ? Rational(0) : parseBeat(off).value();  // parseBeat accepts positive values only
            QVERIFY2(got[i].offset == wantOffset, where.c_str());
            QVERIFY2(got[i].depth == want[i]["depth"].asInt(), where.c_str());
        }
    }
    // Spec US4/AC1: three references to MAIN, two identical and one transformed with the same source identity.
    const auto& rec = r.phrases.at("R").recurrences;
    QCOMPARE(rec[0].identity, rec[1].identity);
    QVERIFY(rec[2].identity != rec[0].identity);
    QCOMPARE(rec[2].sourceIdentity, rec[0].sourceIdentity);
    QCOMPARE(totalLength(r.phrases.at("B").notes), Rational(37, 8));
}

void TestMglMotif::cyclesRefused() {
    // Standalone resolution reports theme FROM cycles itself; the semantic pass leaves them to mgl.sem.cycle (no duplicates).
    const Document d = parseOk("MGL 1\nTHEME P FROM Q { TRANSFORM RETROGRADE }\nTHEME Q FROM P { }\nTHEME OK { MOTIF C4 }");
    const auto alone = resolveMotifs(d);
    QCOMPARE(countCode(alone.diagnostics, "mgl.motif.cycle"), std::size_t(1));
    QVERIFY(alone.motifs.count("OK"));
    QVERIFY(!alone.motifs.count("P") && !alone.motifs.count("Q"));
    const auto sem = validateSemantics(d);
    QCOMPARE(countCode(sem.diagnostics, "mgl.sem.cycle"), std::size_t(1));
    QCOMPARE(countCode(sem.diagnostics, "mgl.motif.cycle"), std::size_t(0));
    // A phrase that references a cyclic phrase is not resolved, but acyclic siblings are.
    const auto p = resolveMotifs(parseOk("MGL 1\nTHEME M { MOTIF C4 }\nPHRASE A { B }\nPHRASE B { C; M }\nPHRASE C { B }\nPHRASE D { M; M }"));
    QCOMPARE(countCode(p.diagnostics, "mgl.motif.cycle"), std::size_t(1));
    QVERIFY(p.phrases.count("D") && !p.phrases.count("A"));
    // Acyclic diamond references are fine.
    QVERIFY(resolveMotifs(parseOk("MGL 1\nTHEME M { MOTIF C4 }\nPHRASE L { M }\nPHRASE R { M }\nPHRASE TOP { L; R; L }")).ok());
}

void TestMglMotif::limits() {
    auto chain = [](int n) {
        std::string t = "MGL 1\nTHEME M { MOTIF C4 }\n";
        for (int k = 0; k < n; ++k) t += "PHRASE P" + std::to_string(k) + " { " + (k + 1 < n ? "P" + std::to_string(k + 1) : std::string("M")) + " }\n";
        return t;
    };
    QElapsedTimer timer;
    timer.start();
    QVERIFY(resolveMotifs(parseOk(chain(60))).ok());
    const auto deep = resolveMotifs(parseOk(chain(80)));
    QVERIFY(countCode(deep.diagnostics, "mgl.motif.too_deep") >= 1);
    std::string big = "MGL 1\nTHEME M { MOTIF";
    for (int k = 0; k < 100; ++k) big += " C4";
    big += " }\nPHRASE P1 { M; M; M; M; M; M; M; M; M; M }\nPHRASE P2 { P1; P1; P1; P1; P1; P1; P1; P1; P1; P1 }\n";
    const auto ok = resolveMotifs(parseOk(big));
    QVERIFY2(ok.ok(), describe(ok.diagnostics).c_str());
    QCOMPARE(ok.phrases.at("P2").notes.size(), kMaxMotifItems);  // exactly at the limit: accepted
    QCOMPARE(ok.phrases.at("P2").recurrences.size(), std::size_t(110));
    const auto tooLong = resolveMotifs(parseOk(big + "PHRASE P3 { P2; M }\n"));
    QCOMPARE(countCode(tooLong.diagnostics, "mgl.motif.too_long"), std::size_t(1));
    QVERIFY(tooLong.phrases.count("P2") && !tooLong.phrases.count("P3"));
    QVERIFY2(timer.elapsed() < 5000, "limits test too slow");
}

void TestMglMotif::negativeManifest() {
    auto manifest = Json::parse(readFile(fixture("motif/cases.json")));
    QVERIFY(manifest.ok());
    QVERIFY(manifest.value().asArray().size() >= 30);
    for (const auto& c : manifest.value().asArray()) {
        const std::string name = c["name"].asString();
        std::vector<Diagnostic> ds;
        auto parsed = parseAny(c["input"].asString());
        if (!parsed.ok()) {
            ds = parsed.diagnostics;
        } else {
            auto sem = validateSemantics(*parsed.document);
            ds = sem.ok() ? resolveMotifs(*parsed.document).diagnostics : sem.diagnostics;
        }
        QVERIFY2(hasErrors(ds), (name + ": expected an error").c_str());
        for (const auto& e : c["expect"].asArray()) {
            const std::string want = e.asString();
            const auto at = want.find('@');
            const std::string code = want.substr(0, at);
            const auto it = std::find_if(ds.begin(), ds.end(), [&](const Diagnostic& d) {
                return d.code == code && (at == std::string::npos || d.path == want.substr(at + 1));
            });
            QVERIFY2(it != ds.end(), (name + ": missing " + want + "\n" + describe(ds)).c_str());
            if (c.contains("message")) QVERIFY2(it->message.find(c["message"].asString()) != std::string::npos, (name + ": " + it->message).c_str());
            if (c.contains("hint")) QVERIFY2(it->hint == c["hint"].asString(), (name + ": " + it->hint).c_str());
        }
        for (const auto& d : ds) QVERIFY2(!d.message.empty(), name.c_str());
    }
}

void TestMglMotif::seededFuzz() {
    const std::vector<std::string> vocab = {"MOTIF", "C4", "R", "INTERVALS", "2", "-3", "RHYTHM", "1/4", "TRANSFORM", "TRANSPOSE", "INVERT", "D5",
                                            "RETROGRADE", "AUGMENT", "3/2", "DIMINISH", "FRAGMENT", "1..2", ";", "}", "{", "PHRASE", "REST",
                                            "M", "P", "..", "THEME", "FROM"};
    std::mt19937 rng(1530);
    int accepted = 0;
    for (int iter = 0; iter < 3000; ++iter) {
        std::string text = "MGL 1\nTHEME M { MOTIF C4 D4";
        // Mutate one of the two statements per iteration (or neither) so a share of the inputs stays valid.
        const unsigned mode = rng() % 3;
        const int n = mode == 1 ? static_cast<int>(rng() % 12) : 0;
        for (int k = 0; k < n; ++k) text += " " + vocab[rng() % vocab.size()];
        text += " }\nPHRASE P { M";
        const int m = mode == 2 ? static_cast<int>(rng() % 6) : 0;
        for (int k = 0; k < m; ++k) text += " " + vocab[rng() % vocab.size()];
        if (rng() % 4) text += " }";
        auto r = parseText(text);
        if (!r.ok()) { QVERIFY(hasErrors(r.diagnostics)); continue; }
        ++accepted;
        const std::string canon = dumpCanonical(*r.document);
        auto again = loadJson(canon);
        QVERIFY2(again.ok() && dumpCanonical(*again.document) == canon, text.c_str());
        (void)validateSemantics(*r.document);
        (void)resolveMotifs(*r.document);
    }
    QVERIFY(accepted > 50);
}

MG_QTEST_GUILESS_MAIN(test_mgl_motif, TestMglMotif)
#include "test_mgl_motif.moc"
