// MG-166 MGL robustness: adversarial plans (deep references, explosive repeats, extreme numbers, invalid tick math, hostile
// strings) and seeded mutation campaigns over every MGL fixture (text and JSON) and over compiled SMF bytes must fail in a
// bounded way: typed refusals, no escaped exception, bounded time, bounded and sanitized diagnostics, formatter round trip
// for every plan that loads. Earlier MIDI behaviour: corpus exercises still decompile and recompile to the same events.
// Seeds and iteration counts are fixed, so any finding is reproducible. Slots are defined out of line.
#include "mg_test_main.h"
#include <QDirIterator>
#include <QFile>
#include <QtTest>

#include <algorithm>
#include <string>
#include <vector>

#include "midigenesis/midi/smf.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/decompiler.h"
#include "midigenesis/mgl/editor.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/mgl/preview.h"
#include "midigenesis/mgl/robustness.h"

using namespace mg;
namespace mgl = mg::mgl;

namespace {
std::string readFile(const QString& path) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return {};
    return f.readAll().toStdString();
}

std::string describe(const mgl::FuzzReport& r) {
    std::string out = "cases=" + std::to_string(r.cases) + " parsed=" + std::to_string(r.parsed) + " compiled=" + std::to_string(r.compiled) +
                      " refused=" + std::to_string(r.refused) + " max_s=" + std::to_string(r.maxCaseSeconds) + "\n";
    for (std::size_t i = 0; i < r.findings.size() && i < 10; ++i) {
        const auto& f = r.findings[i];
        out += f.kind + " in " + f.stage + " #" + std::to_string(f.index) + ": " + f.detail + "\n--- input ---\n" + f.input.substr(0, 4096) + "\n";
    }
    return out;
}

std::vector<std::string> fixtureSeeds() {
    std::vector<std::string> seeds;
    QDirIterator it(QString(MG_FIXTURE_DIR) + "/mgl", {"*.mgl", "*.json"}, QDir::Files, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        const QString p = it.next();
        if (p.contains("/corpus/songs/")) continue;  // five-minute plans are covered by the corpus suite; keep mutants small
        std::string s = readFile(p);
        if (!s.empty() && s.size() <= 64 * 1024) seeds.push_back(std::move(s));
    }
    std::sort(seeds.begin(), seeds.end());  // directory order is not guaranteed; campaigns must be reproducible
    return seeds;
}

mgl::FuzzOptions options(std::uint64_t seed, std::size_t iterations) {
    mgl::FuzzOptions o;
    o.seed = seed;
    o.iterations = iterations;
    o.caseSeconds = 20.0;  // Debug builds; a hang would exceed this by orders of magnitude
    o.maxNotes = 20000;
    return o;
}
}  // namespace

class TestMglRobustness : public QObject {
    Q_OBJECT
private slots:
    void mutationIsDeterministic();
    void adversarialCasesFailBounded();
    void textAndJsonFuzzCampaign();
    void smfFuzzCampaign();
    void diagnosticsAreSanitized();
    void corpusMidiRoundTripUnchanged();
};

void TestMglRobustness::mutationIsDeterministic() {
    const std::string src = "MGL 1\nSECTION S 2 BARS\nTRACK T { ENGINE bass_octave; ROLE BASS }\n";
    for (std::uint64_t seed : {1ull, 2ull, 99ull}) {
        RandomStream a(seed), b(seed);
        std::string x = src, y = src;
        for (int i = 0; i < 50; ++i) {
            x = mgl::mutateInput(x, a, 4096);
            y = mgl::mutateInput(y, b, 4096);
            QCOMPARE(x, y);
            QVERIFY(x.size() <= 4096);
        }
    }
    const auto seeds = fixtureSeeds();
    QVERIFY(seeds.size() >= 30);
    const auto r1 = mgl::fuzzInputs(seeds, options(7, 40)), r2 = mgl::fuzzInputs(seeds, options(7, 40));
    QCOMPARE(r1.cases, r2.cases);
    QCOMPARE(r1.parsed, r2.parsed);
    QCOMPARE(r1.compiled, r2.compiled);
}

void TestMglRobustness::adversarialCasesFailBounded() {
    const auto& cases = mgl::adversarialCases();
    QVERIFY(cases.size() >= 25);
    for (std::size_t i = 0; i < cases.size(); ++i) {
        const auto& c = cases[i];
        mgl::FuzzReport r;
        mgl::checkInput(c.text, options(1, 1), i, r);
        qInfo("%s: %.3f s", c.name.c_str(), r.maxCaseSeconds);
        QVERIFY2(r.ok(), (c.name + "\n" + describe(r)).c_str());
        if (c.expect.empty()) continue;
        // the refusal is typed: an error diagnostic with the expected code prefix from loading, preview or compile
        std::vector<mgl::Diagnostic> all;
        auto loaded = mgl::loadPlanSource(c.text);
        all = loaded.diagnostics;
        if (loaded.document) {
            mgl::PreviewOptions po;
            po.limits.maxNotes = 20000;
            auto pv = mgl::previewCompile(*loaded.document, po);
            all.insert(all.end(), pv.diagnostics.begin(), pv.diagnostics.end());
            if (pv.ok) {
                mgl::CompileOptions co;
                co.limits.maxNotes = 20000;
                auto cr = mgl::compile(*loaded.document, co);
                all.insert(all.end(), cr.diagnostics.begin(), cr.diagnostics.end());
            }
        }
        bool typed = false;
        std::string seen;
        for (const auto& d : all) {
            if (d.severity == mgl::Severity::Error && d.code.rfind(c.expect, 0) == 0) typed = true;
            seen += d.code + " ";
        }
        QVERIFY2(typed, (c.name + ": expected an error " + c.expect + "*, got: " + seen).c_str());
    }
}

void TestMglRobustness::textAndJsonFuzzCampaign() {
    const auto seeds = fixtureSeeds();
    const auto r = mgl::fuzzInputs(seeds, options(20261130, 600));
    QVERIFY2(r.ok(), describe(r).c_str());
    QCOMPARE(r.cases, std::size_t(600));
    QVERIFY2(r.parsed > 0 && r.compiled > 0 && r.refused > 0, describe(r).c_str());  // the campaign reaches every outcome
    qInfo("%s", describe(r).c_str());
    // single-step mutants keep more plans loadable, so the later stages (format, preview, compile) see more variety
    auto o = options(777, 400);
    o.maxMutations = 1;
    const auto shallow = mgl::fuzzInputs(seeds, o);
    QVERIFY2(shallow.ok(), describe(shallow).c_str());
    QVERIFY2(shallow.parsed >= 40 && shallow.compiled >= 10, describe(shallow).c_str());
    qInfo("%s", describe(shallow).c_str());
}

void TestMglRobustness::smfFuzzCampaign() {
    std::vector<std::vector<std::uint8_t>> seeds;
    QDirIterator it(QString(MG_FIXTURE_DIR) + "/mgl/corpus/exercises", {"*.mgl"}, QDir::Files);
    while (it.hasNext()) {
        auto p = mgl::parseText(readFile(it.next()));
        QVERIFY(p.ok());
        auto c = mgl::compile(*p.document);
        QVERIFY(c.ok());
        seeds.push_back(midi::writeSmf(midi::compositionToSmf(*c.composition)));
    }
    std::sort(seeds.begin(), seeds.end());
    QVERIFY(seeds.size() >= 12);
    const auto r = mgl::fuzzSmf(seeds, options(4242, 400));
    QVERIFY2(r.ok(), describe(r).c_str());
    QCOMPARE(r.cases, std::size_t(400));
    QVERIFY2(r.refused > 0, describe(r).c_str());
}

void TestMglRobustness::diagnosticsAreSanitized() {
    // a hostile JSON key (escape sequence, bidi override, 5000 characters) must not reach a terminal raw
    std::string key = "\\u001b[31m" + std::string(5000, 'k') + "\\u202e";
    auto r = mgl::loadPlanSource("{\"mgl_version\":1,\"" + key + "\":1}");
    QVERIFY(!r.document);
    QVERIFY(!r.diagnostics.empty());
    for (const auto& d : r.diagnostics) {
        QVERIFY2(mgl::isSanitized(d, 1024), d.message.substr(0, 200).c_str());
        const std::string line = mgl::formatDiagnostic(d);
        for (unsigned char ch : line) QVERIFY(ch >= 0x20 && ch != 0x7F);
    }
    // text input with control characters and invalid UTF-8
    auto t = mgl::loadPlanSource("MGL 1\nSECTION S\x01\x1b 1 BARS\nTRACK \xff\xfe { }\n");
    QVERIFY(!t.document);
    for (const auto& d : t.diagnostics) QVERIFY2(mgl::isSanitized(d, 1024), d.code.c_str());
    // the direct sanitizer: printable, valid UTF-8, bounded
    const std::string s = mgl::sanitizeText(std::string("a\x01" "b\x1b[0m\xff\xe2\x80\xae") + std::string(5000, 'x'), 64);
    QVERIFY(s.size() <= 64);
    mgl::Diagnostic probe;
    probe.message = s;
    QVERIFY(mgl::isSanitized(probe, 64));
    QVERIFY(s.rfind("a\\x01b\\x1b[0m\\xff\\u{202E}", 0) == 0);
}

void TestMglRobustness::corpusMidiRoundTripUnchanged() {
    QDirIterator it(QString(MG_FIXTURE_DIR) + "/mgl/corpus/exercises", {"*.mgl"}, QDir::Files);
    std::size_t checked = 0;
    while (it.hasNext()) {
        const QString path = it.next();
        auto p = mgl::parseText(readFile(path));
        QVERIFY(p.ok());
        auto c = mgl::compile(*p.document);
        QVERIFY(c.ok());
        const auto bytes = midi::writeSmf(midi::compositionToSmf(*c.composition));
        auto back = midi::readSmf(bytes);
        QVERIFY2(back.ok(), path.toStdString().c_str());
        auto d = mgl::decompileMidi(bytes);
        QVERIFY2(d.ok(), path.toStdString().c_str());
        auto again = mgl::compile(*d.document);
        QVERIFY2(again.ok(), path.toStdString().c_str());
        const auto before = mgl::roundtripProjection(*mgl::compile(*mgl::decompile(*c.composition).document).composition);
        const auto after = mgl::roundtripProjection(*again.composition);
        QVERIFY2(before.tracks.size() == after.tracks.size(), path.toStdString().c_str());
        for (std::size_t k = 0; k < before.tracks.size(); ++k) QVERIFY2(before.tracks[k].notes == after.tracks[k].notes, path.toStdString().c_str());
        ++checked;
    }
    QVERIFY(checked >= 12);
}

MG_QTEST_APPLESS_MAIN(test_mgl_robustness, TestMglRobustness)
#include "test_mgl_robustness.moc"
