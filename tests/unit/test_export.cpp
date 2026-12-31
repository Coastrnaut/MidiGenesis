// MG-097, MG-098, MG-100..MG-104, MG-106 export tests (written before implementation). Writes a reference bundle
// into MG_ARTIFACT_DIR. The independent check of a bundle is mg_oracle_bundle (governance.r6_oracle_smf_parity).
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
        // MG-097 FR-001: where one note ends and the next starts at the same sample, the end comes first. The later note is
        // stored first and the other one starting there is lower, so neither the stored order nor the pitch gives this order.
        Composition two;
        Track t; t.id = two.allocateId();
        const StableId later = two.allocateId(), first = two.allocateId(), low = two.allocateId();
        t.notes = {{later, 480, 480, 60, 90}, {first, 0, 480, 60, 90}, {low, 480, 480, 48, 90}};
        two.tracks.push_back(t);
        const auto order = schedule(two, 44100);
        QCOMPARE(order.size(), std::size_t(6));
        QCOMPARE(order[1].sample, order[3].sample);
        QVERIFY(order[1].note == first && !order[1].noteOn);
        QVERIFY(order[2].noteOn && order[3].noteOn);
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
    // MG-101 FR-001: every part file has the song's tempo changes and metres at the song's ticks, not only the first tempo.
    void partFilesShareTheTimeline() {
        Composition c;
        c.timeMap.setTempo(0, 96);
        c.timeMap.setMeter(1, 3, 4);
        c.timeMap.setTempo(c.timeMap.barToTick(2), 140);
        for (int i = 0; i < 2; ++i) {
            Track t; t.id = c.allocateId(); t.name = i ? "Low" : "High"; t.role = i ? TrackRole::Bass : TrackRole::Lead; t.channel = i;
            for (int k = 0; k < 8; ++k) t.notes.push_back({c.allocateId(), k * 960 + i * 240, 240, 60 - 12 * i, 90});
            c.tracks.push_back(t);
        }
        QTemporaryDir dir;
        BundleOptions opt;
        opt.renderAudio = false;
        auto b = exportBundle(c, nullptr, dir.path().toStdString(), "two_tempos", opt);
        QVERIFY2(b.ok(), b.ok() ? "" : b.error().message.c_str());
        using Timeline = std::vector<std::pair<Tick, std::vector<std::uint8_t>>>;
        auto timeline = [](const std::string& path) {
            Timeline out;
            const auto smf = midi::readSmf(midi::readFileBytes(path, 1u << 20).value()).value();
            for (const auto& e : smf.tracks[0].events)
                if (e.isMeta() && (e.metaType == 0x51 || e.metaType == 0x58)) out.push_back({e.tick, e.data});
            return out;
        };
        const Timeline song = timeline(b.value().directory + "/full_composition.mid");
        QCOMPARE(song.size(), std::size_t(4));  // two tempos, two metres
        const QDir parts(QString::fromStdString(b.value().directory + "/tracks"));
        const auto files = parts.entryList({"*.mid"});
        QCOMPARE(files.size(), 2);
        for (const QString& f : files) QVERIFY2(timeline(parts.filePath(f).toStdString()) == song, qPrintable(f));
    }
    // MG-106 FR-003: an engine that is not in the catalogue is named in the manifest, and the song is not called reproducible.
    void missingEngineIsNamed() {
        auto r = req();
        auto c = gen::composeSong(r).value();
        c.tracks[0].engine = "an_engine_that_is_gone";
        const auto m = reproducibilityManifest(c, &r, {});
        QCOMPARE(m["missingAssets"].size(), std::size_t(1));
        QCOMPARE(m["missingAssets"].asArray()[0].asString(), std::string("an_engine_that_is_gone"));
        QCOMPARE(m["deterministic"].asBool(), false);
        const auto check = reproduce(m, sha256Hex(midi::writeSmf(midi::compositionToSmf(c))));
        QVERIFY(!check.identical && !check.deterministic);
        QVERIFY(check.missingAssets == std::vector<std::string>{"an_engine_that_is_gone"});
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
