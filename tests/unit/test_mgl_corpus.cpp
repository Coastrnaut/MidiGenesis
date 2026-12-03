// MG-165 MGL corpus: original five-minute song plans and short exercises. For every plan listed in
// tests/fixtures/mgl/corpus/corpus.json: zero errors and warnings, canonical text, only realized constructs, duration bounds,
// deterministic compile whose SMF SHA-256 equals the pinned fingerprint; manifest completeness; originality guards (unique
// titles outside a deny list of well-known works, no free text but titles, theme material unique within the corpus and
// distinct from every other fixture). Guards are not proof of non-infringement; the plans are original material written for
// MidiGenesis (provenance in the manifest). Slots are defined out of line.
#include "mg_test_main.h"
#include <QDirIterator>
#include <QFile>
#include <QtTest>

#include <algorithm>
#include <cstring>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/analysis/analysis.h"
#include "midigenesis/core/project.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/format.h"
#include "midigenesis/mgl/motif.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/mgl/preview.h"

using namespace mg;
namespace mgl = mg::mgl;

namespace {
const QString kCorpus = QString(MG_FIXTURE_DIR) + "/mgl/corpus";

std::string readFile(const QString& path) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return {};
    std::string s = f.readAll().toStdString();
    std::string out;
    for (char c : s) if (c != '\r') out += c;  // CRLF checkouts compare equal
    return out;
}

std::string joined(const std::vector<mgl::Diagnostic>& ds) {
    std::string out;
    for (const auto& d : ds) out += mgl::formatDiagnostic(d) + "\n";
    return out;
}

std::string lower(std::string s) {
    for (auto& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

// Titles of widely known works (lowercase). A corpus title equal to one of these is refused.
const std::set<std::string> kDenyTitles = {
    "yesterday", "imagine", "bohemian rhapsody", "hey jude", "let it be", "smells like teen spirit", "billie jean", "thriller",
    "hotel california", "stairway to heaven", "purple rain", "like a rolling stone", "respect", "superstition", "take five",
    "so what", "autumn leaves", "fly me to the moon", "my way", "wonderwall", "hallelujah", "happy birthday to you",
    "white christmas", "yellow submarine", "satisfaction", "halo", "shape of you", "despacito", "blinding lights", "clair de lune"};

std::string midiSha(const Composition& c) {
    const auto bytes = midi::writeSmf(midi::compositionToSmf(c));
    return sha256Hex(bytes);
}

struct Loaded {
    std::string file, kind, family, purpose, sha;
    std::uint64_t seed = 1;
    std::string text;
};

std::vector<Loaded> manifest(Json* rootOut = nullptr) {
    auto j = Json::parse(readFile(kCorpus + "/corpus.json"));
    std::vector<Loaded> out;
    if (!j.ok()) return out;
    if (rootOut) *rootOut = j.value();
    for (const auto& e : j.value()["entries"].asArray()) {
        Loaded l;
        l.file = e["file"].asString();
        l.kind = e["kind"].asString();
        l.family = e["family"].asString();
        l.purpose = e["purpose"].asString();
        l.seed = static_cast<std::uint64_t>(e["seed"].asInt(1));
        l.sha = e["midi_sha256"].asString();
        l.text = readFile(kCorpus + "/" + QString::fromStdString(l.file));
        out.push_back(std::move(l));
    }
    return out;
}
}  // namespace

class TestMglCorpus : public QObject {
    Q_OBJECT
private slots:
    void manifestIsCompleteAndConsistent();
    void everyPlanValidatesCleanly();
    void songsLastFiveMinutesAndExercisesAreShort();
    void everyPlanCompilesAndReproducesItsPin();
    void originalityGuards();
    void themeRecurrenceIsMeasured();  // MG-615
};

void TestMglCorpus::manifestIsCompleteAndConsistent() {
    Json root;
    const auto entries = manifest(&root);
    QCOMPARE(root["version"].asInt(), std::int64_t(1));
    QVERIFY(root["provenance"].asString().find("original") != std::string::npos);
    std::set<std::string> listed, songFamilies;
    std::size_t songs = 0, exercises = 0;
    for (const auto& e : entries) {
        QVERIFY2(listed.insert(e.file).second, ("listed twice: " + e.file).c_str());
        QVERIFY2(!e.text.empty(), ("missing file: " + e.file).c_str());
        QVERIFY2(e.kind == "song" || e.kind == "exercise", e.file.c_str());
        QVERIFY2(!e.family.empty() && !e.purpose.empty(), e.file.c_str());
        QVERIFY2(e.sha.size() == 64, (e.file + " pin must be 64 hex characters").c_str());
        if (e.kind == "song") { ++songs; songFamilies.insert(e.family); }
        else ++exercises;
    }
    QDirIterator it(kCorpus, {"*.mgl"}, QDir::Files, QDirIterator::Subdirectories);
    std::size_t onDisk = 0;
    while (it.hasNext()) {
        const std::string rel = QDir(kCorpus).relativeFilePath(it.next()).toStdString();
        ++onDisk;
        QVERIFY2(listed.count(rel) == 1, ("plan not in the manifest: " + rel).c_str());
    }
    QCOMPARE(onDisk, entries.size());
    QVERIFY2(songs >= 8 && songFamilies.size() >= 8, std::to_string(songFamilies.size()).c_str());
    QVERIFY(exercises >= 12);
}

void TestMglCorpus::everyPlanValidatesCleanly() {
    for (const auto& e : manifest()) {
        auto p = mgl::parseText(e.text);
        QVERIFY2(p.ok(), (e.file + "\n" + joined(p.diagnostics)).c_str());
        auto f = mgl::formatText(*p.document);
        QVERIFY2(f.ok() && *f.text == e.text, (e.file + " is not canonical:\n" + f.text.value_or("")).c_str());
        auto pv = mgl::previewCompile(*p.document);
        for (const auto& d : pv.diagnostics)
            QVERIFY2(d.severity == mgl::Severity::Note, (e.file + "\n" + joined(pv.diagnostics)).c_str());
        mgl::CompileOptions o;
        o.seed = e.seed;
        auto c = mgl::compile(*p.document, o);
        QVERIFY2(c.ok(), (e.file + "\n" + joined(c.diagnostics)).c_str());
        for (const auto& d : c.diagnostics) {
            QVERIFY2(d.severity == mgl::Severity::Note, (e.file + "\n" + joined(c.diagnostics)).c_str());
            // recorded-only constructs (MG-164 matrix) would teach intent the compiler ignores
            bool recorded = false;
            for (const char* suffix : {"/variation", "/development", "/voicing", "/energy_to", "/follow"})
                recorded = recorded || (d.path.size() >= std::strlen(suffix) && d.path.compare(d.path.size() - std::strlen(suffix), std::string::npos, suffix) == 0);
            QVERIFY2(!(d.code == "mgl.compile.unrealized" && recorded), (e.file + " uses a recorded-only construct: " + mgl::formatDiagnostic(d)).c_str());
        }
        std::size_t notes = 0;
        for (const auto& t : c.composition->tracks) notes += t.notes.size();
        QVERIFY2(notes > 0, e.file.c_str());
    }
}

void TestMglCorpus::songsLastFiveMinutesAndExercisesAreShort() {
    for (const auto& e : manifest()) {
        auto p = mgl::parseText(e.text);
        QVERIFY(p.ok());
        auto pv = mgl::previewCompile(*p.document);
        if (e.kind == "song") {
            QVERIFY2(pv.estimate.seconds >= 285.0 && pv.estimate.seconds <= 315.0, (e.file + " lasts " + std::to_string(pv.estimate.seconds) + " s").c_str());
        } else {
            QVERIFY2(pv.estimate.bars >= 1 && pv.estimate.bars <= 8, (e.file + " has " + std::to_string(pv.estimate.bars) + " bars").c_str());
        }
    }
}

void TestMglCorpus::everyPlanCompilesAndReproducesItsPin() {
    for (const auto& e : manifest()) {
        auto p = mgl::parseText(e.text);
        QVERIFY(p.ok());
        mgl::CompileOptions o;
        o.seed = e.seed;
        auto a = mgl::compile(*p.document, o), b = mgl::compile(*p.document, o);
        QVERIFY2(a.ok() && b.ok(), e.file.c_str());
        const std::string sa = midiSha(*a.composition), sb = midiSha(*b.composition);
        QCOMPARE(sa, sb);
        QVERIFY2(sa == e.sha, (e.file + ": pinned " + e.sha + ", compiled " + sa).c_str());
        // the bytes read back as a valid MIDI file
        auto back = midi::readSmf(midi::writeSmf(midi::compositionToSmf(*a.composition)));
        QVERIFY2(back.ok(), e.file.c_str());
    }
}

void TestMglCorpus::originalityGuards() {
    std::set<std::string> titles, identities;
    for (const auto& e : manifest()) {
        auto p = mgl::parseText(e.text);
        QVERIFY(p.ok());
        QVERIFY2(p.document->title && !p.document->title->empty(), e.file.c_str());
        const std::string t = lower(*p.document->title);
        QVERIFY2(titles.insert(t).second, ("duplicate title " + t).c_str());
        QVERIFY2(!kDenyTitles.count(t), ("title of a well-known work: " + t).c_str());
        QCOMPARE(std::count(e.text.begin(), e.text.end(), '"'), std::ptrdiff_t(2));  // the title is the only string (no lyrics)
        for (const char* banned : {"http", "www.", "://", "\\", "lyric", "cover", "style of", "feat."})
            QVERIFY2(lower(e.text).find(banned) == std::string::npos, (e.file + " contains '" + banned + "'").c_str());
        auto motifs = mgl::resolveMotifs(*p.document);
        for (const auto& [name, m] : motifs.motifs) QVERIFY2(identities.insert(m.identity).second, (e.file + ": theme " + name + " duplicates corpus material").c_str());
    }
    // theme material differs from every other MGL fixture
    QDirIterator it(QString(MG_FIXTURE_DIR) + "/mgl", {"*.mgl"}, QDir::Files, QDirIterator::Subdirectories);
    std::size_t compared = 0;
    while (it.hasNext()) {
        const QString path = it.next();
        if (path.contains("/corpus/")) continue;
        auto p = mgl::parseText(readFile(path));
        if (!p.ok()) continue;
        for (const auto& [name, m] : mgl::resolveMotifs(*p.document).motifs) {
            ++compared;
            QVERIFY2(!identities.count(m.identity), (path.toStdString() + ": theme " + name + " equals corpus material").c_str());
        }
    }
    QVERIFY(compared >= 5);
}

// MG-615 acceptance (research EP-3): written themes are measured. The pop song's chorus HOOK plays in 3 of 10 sections
// (>= 0.3); every corpus song that plays a THEME or PHRASE reports a known theme recurrence above 0.
void TestMglCorpus::themeRecurrenceIsMeasured() {
    std::size_t withThemes = 0;
    for (const auto& e : manifest()) {
        if (e.kind != "song") continue;
        auto p = mgl::parseText(e.text);
        QVERIFY(p.ok());
        mgl::CompileOptions o;
        o.seed = e.seed;
        auto r = mgl::compile(*p.document, o);
        QVERIFY2(r.ok(), e.file.c_str());
        const auto m = analysis::findMetric(analysis::computeMetrics(*r.composition), "longform.theme_recurrence");
        QVERIFY(m.has_value());
        const bool playsTheme = std::any_of(p.document->tracks.begin(), p.document->tracks.end(), [](const mgl::TrackStmt& t) { return t.theme && !t.engine; });
        if (!playsTheme) {
            QVERIFY2(m->unknown, (e.file + ": engine-only song must report unknown").c_str());
            continue;
        }
        ++withThemes;
        QVERIFY2(!m->unknown && m->value > 0.0, (e.file + ": " + m->explanation).c_str());
        if (e.file == "songs/pop_bright_window.mgl") {
            QVERIFY2(m->value >= 0.3 - 1e-9, m->explanation.c_str());
            QVERIFY2(m->explanation.find("HOOK") != std::string::npos && m->explanation.find("3 of 10") != std::string::npos, m->explanation.c_str());
        }
    }
    QCOMPARE(withThemes, std::size_t(4));
}

MG_QTEST_APPLESS_MAIN(test_mgl_corpus, TestMglCorpus)
#include "test_mgl_corpus.moc"
