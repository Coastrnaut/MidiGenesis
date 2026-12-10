// MG-097, MG-098, MG-100..MG-104, MG-106 export tests (written before implementation). Writes a reference bundle
// into MG_ARTIFACT_DIR for the independent Python oracle test (oracle.export_bundle).
#include "mg_test_main.h"
#include <QDir>
#include <QTemporaryDir>
#include <QXmlStreamReader>
#include <QtTest>

#include <filesystem>
#include <set>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/project.h"
#include "midigenesis/export/package.h"
#include "midigenesis/midi/smf.h"

using namespace mg;
using namespace mg::exporter;

namespace {
gen::ComposeRequest req() { gen::ComposeRequest r; r.preset = "synthwave"; r.form = "intro:4,verse:8,chorus:8,outro:4"; r.seed = 21; return r; }
}  // namespace

class TestExport : public QObject {
    Q_OBJECT
private slots:
    void scheduleIsSampleAccurateAndBalanced() {
        auto c = gen::composeSong(req()).value();
        auto ev = schedule(c, 44100);
        std::map<StableId, int> balance;
        std::size_t last = 0;
        for (auto& e : ev) { QVERIFY(e.sample >= last); last = e.sample; balance[e.note] += e.noteOn ? 1 : -1; }
        for (auto& [id, b] : balance) QCOMPARE(b, 0);  // every on has an off: no stuck notes
        const auto& n = c.tracks[0].notes[0];
        auto on = std::find_if(ev.begin(), ev.end(), [&](auto& e) { return e.note == n.id && e.noteOn; });
        QCOMPARE(on->sample, static_cast<std::size_t>(std::llround(c.timeMap.tickToSeconds(n.start) * 44100)));
        OscillatorBackend osc;
        QVERIFY(osc.available());
        QVERIFY(osc.render(c, {}).ok());
    }
    void soundFontGateFallsBack() {
        auto none = chooseBackend({}, false);
        QCOMPARE(QString::fromStdString(none.backend->name()), QString(audio::kInstrumentSetId));
        QVERIFY(none.reason.find("fallback") != std::string::npos);
        auto m = parseSoundFontManifest(R"({"soundfonts":[{"name":"x","file":"x.sf2","license":"unknown","sha256":"","approved":false}]})");
        QVERIFY(m.ok());
        auto unapproved = chooseBackend(m.value(), true);
        QCOMPARE(QString::fromStdString(unapproved.backend->name()), QString(audio::kInstrumentSetId));
        auto bad = parseSoundFontManifest(R"({"soundfonts":[{"name":"x","approved":true}]})");
        QVERIFY(!bad.ok());  // approved without license/approver refused
        auto empty = parseSoundFontManifest(R"({"schema":"midigenesis.soundfont-manifest","soundfonts":[]})");
        QVERIFY(empty.ok());
        QVERIFY(empty.value().empty());  // nothing bundled
    }
    void wavRenderVerified() {
        auto c = gen::composeSong(req()).value();
        QTemporaryDir dir;
        std::string path = dir.filePath("preview.wav").toStdString();
        auto rep = renderWav(c, path);
        QVERIFY(rep.ok());
        auto bytes = midi::readFileBytes(path, 512u << 20).value();
        auto info = audio::parseWav(bytes);
        QVERIFY(info.ok());
        QCOMPARE(info.value().sampleRate, 44100);
        QCOMPARE(info.value().channels, 2);
        QCOMPARE(info.value().bitsPerSample, 16);
        double expected = c.timeMap.tickToSeconds(c.endTick()) + 1.0;
        QVERIFY(std::abs(info.value().seconds - expected) < 0.001);
        QCOMPARE(rep.value().clippedSamples, std::size_t(0));
        QVERIFY(!audio::parseWav({'R', 'I', 'F', 'F'}).ok());
    }
    void variationsChangeOnlyOneRole() {
        auto c = gen::composeSong(req()).value();
        QVERIFY(defaultVariations().size() >= 3);
        for (const auto& v : defaultVariations()) {
            auto var = makeVariation(c, v, 5);
            QVERIFY2(var.ok(), v.name.c_str());
            for (std::size_t i = 0; i < c.tracks.size(); ++i)
                if (c.tracks[i].role != v.role) QCOMPARE(var.value().tracks[i].notes, c.tracks[i].notes);
        }
        QCOMPARE(QString::fromStdString(safeFileName("../evil/..\\name:*?.mid")), QString("evil_name_.mid"));
        QCOMPARE(QString::fromStdString(safeFileName("CON")), QString("_CON"));
        QCOMPARE(QString::fromStdString(safeFileName("")), QString("untitled"));
    }
    void musicXmlWellFormedAndStructured() {
        Composition c;
        c.key = {7, "major"};
        c.timeMap.setTempo(0, 96);
        c.timeMap.setMeter(0, 3, 4);
        Track t; t.id = c.allocateId(); t.role = TrackRole::Lead; t.name = "Melody"; t.program = 73;
        t.notes = {{c.allocateId(), 0, 480, 67, 90}, {c.allocateId(), 480, 960, 71, 90}, {c.allocateId(), 1440 - 240, 960, 74, 90, Articulation::Staccato}};  // last note crosses the barline
        c.tracks.push_back(t);
        auto x = toMusicXml(c);
        QVERIFY(x.ok());
        QXmlStreamReader rd(QString::fromStdString(x.value().xml));
        int notes = 0, ties = 0; bool fifthsOk = false, beatsOk = false;
        while (!rd.atEnd()) {
            rd.readNext();
            if (rd.isStartElement()) {
                if (rd.name() == u"note") ++notes;
                if (rd.name() == u"tie") ++ties;
                if (rd.name() == u"fifths" && rd.readElementText() == "1") fifthsOk = true;
                else if (rd.name() == u"beats" && rd.readElementText() == "3") beatsOk = true;
            }
        }
        QVERIFY2(!rd.hasError(), rd.errorString().toUtf8().constData());
        QVERIFY(fifthsOk && beatsOk);
        QVERIFY(ties >= 2);                 // tie start + stop across the barline
        QVERIFY(notes >= 4);                // split note counts twice (+ rests)
        QCOMPARE(x.value().parts, 1);
        QVERIFY(checkMusicXmlStructure(x.value().xml).empty());
        QVERIFY(!checkMusicXmlStructure("<score-partwise><part id=\"P1\"/></score-partwise>").empty());  // part-list missing
        gen::ComposeRequest r = req();
        auto song = gen::composeSong(r).value();
        auto sx = toMusicXml(song);
        QVERIFY(sx.ok());
        QVERIFY(!sx.value().unsupported.empty());  // velocities/microtiming reported, not silently dropped
        QVERIFY(checkMusicXmlStructure(sx.value().xml).empty());
    }
    void bundleAtomicWithManifestAndReferenceArtifacts() {
        auto r = req();
        auto c = gen::composeSong(r).value();
        QTemporaryDir dir;
        BundleOptions opt;
        opt.weights = analysis::weightProfileFor("synthwave").value();
        auto b = exportBundle(c, &r, dir.path().toStdString(), "Composition_0001", opt);
        QVERIFY2(b.ok(), b.ok() ? "" : b.error().message.c_str());
        std::set<std::string> want = {"full_composition.mid", "preview.wav", "composition.json", "chord_progression.json", "musical_structure.json", "generation_settings.json",
                                      "quality_report.json", "manifest.json", "score.musicxml"};
        for (auto& f : want) QVERIFY2(QFile::exists(QString::fromStdString(b.value().directory + "/" + f)), f.c_str());
        QVERIFY(QDir(QString::fromStdString(b.value().directory + "/tracks")).entryList({"*.mid"}).size() == static_cast<int>(c.tracks.size()));
        QVERIFY(QDir(QString::fromStdString(b.value().directory + "/variations")).entryList({"*.mid"}).size() >= 3);
        auto manifest = Json::parse(readText(b.value().directory + "/manifest.json").value()).value();
        for (const auto& [file, hash] : manifest["files"].asObject()) {
            auto bytes = midi::readFileBytes(b.value().directory + "/" + file, 512u << 20).value();
            QCOMPARE(QString::fromStdString(sha256Hex(bytes)), QString::fromStdString(hash.asString()));
        }
        // Research mismatch item 10 (C08): what the MusicXML score cannot carry is returned to the caller and written to
        // quality_report.json (the same list), never dropped silently; the structure check result is recorded too.
        {
            auto mx = toMusicXml(c).value();
            QVERIFY(!b.value().musicXmlUnsupported.empty());
            QVERIFY(b.value().musicXmlUnsupported == mx.unsupported);
            auto q = Json::parse(readText(b.value().directory + "/quality_report.json").value()).value();
            QCOMPARE(q["musicxmlUnsupported"].size(), mx.unsupported.size());
            QVERIFY(q["musicxmlStructureIssues"].isArray() && q["musicxmlStructureIssues"].size() == 0);
            BundleOptions noXml = opt;
            noXml.includeMusicXml = false;
            noXml.renderAudio = false;
            auto nb = exportBundle(c, &r, dir.path().toStdString(), "Composition_noxml", noXml);
            QVERIFY(nb.ok() && nb.value().musicXmlUnsupported.empty());
        }
        // partial failure must not overwrite an existing bundle
        auto before = readText(b.value().directory + "/manifest.json").value();
        BundleOptions failing = opt; failing.failAfterFile = "chord_progression.json";
        failing.replace = true;  // MG-1041: a replace that fails while staging leaves the old bundle unchanged
        auto c2 = c; c2.title = "Changed";
        QVERIFY(!exportBundle(c2, &r, dir.path().toStdString(), "Composition_0001", failing).ok());
        QCOMPARE(readText(b.value().directory + "/manifest.json").value(), before);
        QVERIFY(!QDir(dir.path()).entryList(QDir::Dirs | QDir::NoDotAndDotDot).filter(".partial").size());
        // reference artifacts for the independent oracle
        QDir().mkpath(MG_ARTIFACT_DIR);
        QDir(QString(MG_ARTIFACT_DIR) + "/Composition_ref").removeRecursively();
        QVERIFY(exportBundle(c, &r, MG_ARTIFACT_DIR, "Composition_ref", opt).ok());
    }
    void reproducibilityManifestReproduces() {
        auto r = req();
        auto c = gen::composeSong(r).value();
        auto m = reproducibilityManifest(c, &r, {{"compiler", "test"}});
        QVERIFY(m["deterministic"].asBool());
        QCOMPARE(m["request"]["seed"].asInt(), std::int64_t(21));
        QVERIFY(m["engines"].size() == c.tracks.size());
        std::string sha = sha256Hex(midi::writeSmf(midi::compositionToSmf(c)));
        auto ok = reproduce(m, sha);
        QVERIFY2(ok.identical, ok.reason.c_str());
        auto bad = reproduce(m, std::string(64, '0'));
        QVERIFY(!bad.identical);
        Json neural = m;
        neural["engines"]["Lead"] = "neural:legacy_infill";
        neural["deterministic"] = false;
        auto nd = reproduce(neural, sha);
        QVERIFY(!nd.deterministic);
        QVERIFY(nd.reason.find("nondeterministic") != std::string::npos);
    }
    // MG-138: a saved round-1 project whose track names a removed neural engine is labelled nondeterministic legacy content.
    void legacyNeuralTrackIsNondeterministic() {
        gen::ComposeRequest req; req.preset = "jazz"; req.seed = 3;
        auto c = gen::composeSong(req).value();
        c.tracks[0].engine = "neural:legacy_model";
        auto m = exporter::reproducibilityManifest(c, &req, {});
        QCOMPARE(m["deterministic"].asBool(), false);
        QCOMPARE(m["engines"][c.tracks[0].name].asString(), std::string("neural:legacy_model"));
    }
};

MG_QTEST_GUILESS_MAIN(test_export, TestExport)
#include "test_export.moc"
