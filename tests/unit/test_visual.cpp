// MG-130 visual interchange and MG-131 audiovisual export tests (written before implementation).
// Writes a reference audiovisual export into MG_ARTIFACT_DIR/AV_ref for the independent Python adapter
// (oracle.visual_av) and the regenerated fixture candidate visual_events_v1.generated.json.
#include "mg_test_main.h"
#include <QDir>
#include <QTemporaryDir>
#include <QtTest>

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <set>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/project.h"
#include "midigenesis/export/visual.h"
#include "midigenesis/generators/song.h"
#include "midigenesis/midi/smf.h"

using namespace mg;
using namespace mg::exporter;

namespace {
gen::ComposeRequest req() {
    gen::ComposeRequest r;
    r.preset = "synthwave";
    r.form = "intro:4,verse:8,chorus:8,outro:4";
    r.seed = 21;
    return r;
}

// Small hand-built composition behind the checked-in fixture: tempo change, two sections, muted track.
Composition fixtureComposition() {
    Composition c;
    c.title = "Visual fixture";
    c.timeMap.setTempo(0, 120);
    c.timeMap.setTempo(3840, 90);  // bar 2
    c.timeMap.setMeter(0, 4, 4);
    c.sections = {{"intro", "intro", 0, 2, 0.3, 0.2}, {"theme", "chorus", 2, 2, 0.8, 0.6}};
    Track drums; drums.id = c.allocateId(); drums.name = "Drums"; drums.role = TrackRole::Drums; drums.channel = kPercussionChannel;
    for (Tick t = 0; t < 4 * 1920; t += 480) drums.notes.push_back({c.allocateId(), t, 120, (t % 1920 == 0) ? 36 : 42, (t % 1920 == 0) ? 110 : 70});
    Track lead; lead.id = c.allocateId(); lead.name = "Lead"; lead.role = TrackRole::Lead; lead.channel = 0; lead.program = 80;
    lead.notes = {{c.allocateId(), 0, 960, 72, 100}, {c.allocateId(), 3840, 480, 76, 120}, {c.allocateId(), 4080, 480, 79, 90},
                  {c.allocateId(), 4320, 480, 81, 90}, {c.allocateId(), 5760, 1920, 84, 127}};
    Track pad; pad.id = c.allocateId(); pad.name = "Pad"; pad.role = TrackRole::Pad; pad.channel = 1; pad.program = 88; pad.muted = true;
    pad.notes = {{c.allocateId(), 1920, 1920, 60, 127}};
    c.tracks = {drums, lead, pad};
    return c;
}

Json readJsonFile(const QString& path) {
    auto txt = readText(path.toStdString());
    if (!txt.ok()) return Json();
    auto j = Json::parse(txt.value());
    return j.ok() ? j.value() : Json();
}
}  // namespace

class TestVisual : public QObject {
    Q_OBJECT
private slots:
    void interchangeMatchesTimeMap() {
        auto c = gen::composeSong(req()).value();
        Json doc = visualEvents(c);
        QCOMPARE(QString::fromStdString(doc["schema"].asString()), QString(kVisualSchema));
        QCOMPARE(doc["version"].asInt(), std::int64_t(kVisualSchemaVersion));
        QCOMPARE(doc["ppq"].asInt(), std::int64_t(c.timeMap.ppq()));
        QCOMPARE(doc["durationSeconds"].asDouble(), c.timeMap.tickToSeconds(c.endTick()));
        // Tempo map
        QCOMPARE(doc["tempoMap"].size(), c.timeMap.tempos().size());
        // Per-track onsets carry exact TimeMap seconds.
        std::size_t notes = 0;
        QCOMPARE(doc["tracks"].size(), c.tracks.size());
        for (std::size_t i = 0; i < c.tracks.size(); ++i) {
            const auto& t = c.tracks[i];
            const Json& jt = doc["tracks"].asArray()[i];
            QCOMPARE(QString::fromStdString(jt["role"].asString()), QString::fromStdString(roleName(t.role)));
            QCOMPARE(jt["onsets"].size(), t.notes.size());
            for (std::size_t k = 0; k < t.notes.size(); ++k) {
                const Json& o = jt["onsets"].asArray()[k];
                QCOMPARE(o["tick"].asInt(), t.notes[k].start);
                QCOMPARE(o["seconds"].asDouble(), c.timeMap.tickToSeconds(t.notes[k].start));
                QCOMPARE(o["pitch"].asInt(), std::int64_t(t.notes[k].pitch));
                QCOMPARE(o["velocity"].asInt(), std::int64_t(t.notes[k].velocity));
            }
            notes += t.notes.size();
        }
        QVERIFY(notes > 0);
        // Sections
        QCOMPARE(doc["sections"].size(), c.sections.size());
        for (std::size_t i = 0; i < c.sections.size(); ++i) {
            const Json& s = doc["sections"].asArray()[i];
            Tick st = c.timeMap.barToTick(c.sections[i].startBar);
            QCOMPARE(s["startTick"].asInt(), st);
            QCOMPARE(s["startSeconds"].asDouble(), c.timeMap.tickToSeconds(st));
            QCOMPARE(QString::fromStdString(s["label"].asString()), QString::fromStdString(c.sections[i].label));
        }
        // Beats: strictly increasing, energy in [0,1] with a normalized maximum of 1.
        const auto& beats = doc["beats"].asArray();
        QVERIFY(beats.size() >= std::size_t(c.totalBars()) * 4);
        double last = -1.0, maxE = 0.0;
        for (const auto& b : beats) {
            QVERIFY(b["seconds"].asDouble() > last);
            last = b["seconds"].asDouble();
            QCOMPARE(b["seconds"].asDouble(), c.timeMap.tickToSeconds(b["tick"].asInt()));
            double e = b["energy"].asDouble();
            QVERIFY(e >= 0.0 && e <= 1.0);
            maxE = std::max(maxE, e);
        }
        QCOMPARE(maxE, 1.0);
        auto v = validateVisualEvents(doc);
        QVERIFY2(v.ok(), v.ok() ? "" : v.error().message.c_str());
        QCOMPARE(v.value().onsets, notes);
        QCOMPARE(v.value().beats, beats.size());
        // Deterministic output.
        QCOMPARE(QString::fromStdString(visualEvents(c).dump()), QString::fromStdString(doc.dump()));
    }
    void fixtureIsStableAndConsumable() {
        Json gen = visualEvents(fixtureComposition());
        QDir().mkpath(MG_ARTIFACT_DIR);
        QVERIFY(writeTextAtomic(std::string(MG_ARTIFACT_DIR) + "/visual_events_v1.generated.json", gen.dump(2) + "\n", false).ok());
        Json fixture = readJsonFile(QString(MG_FIXTURE_DIR) + "/visual_events_v1.json");
        QVERIFY(fixture.isObject());
        auto v = validateVisualEvents(fixture);
        QVERIFY2(v.ok(), v.ok() ? "" : v.error().message.c_str());
        QCOMPARE(v.value().version, 1);
        QCOMPARE(v.value().sections, std::size_t(2));
        QCOMPARE(v.value().tempoChanges, std::size_t(2));
        QCOMPARE(v.value().beats, std::size_t(16));
        QVERIFY2(fixture == gen, "checked-in fixture differs from generated interchange (see artifacts/visual_events_v1.generated.json)");
    }
    void unknownVersionAndMalformedRefused() {
        Json good = visualEvents(fixtureComposition());
        QVERIFY(validateVisualEvents(good).ok());
        Json v2 = good; v2["version"] = 2;
        auto r2 = validateVisualEvents(v2);
        QVERIFY(!r2.ok());
        QCOMPARE(QString::fromStdString(r2.error().code), QString("visual.unsupported_version"));
        Json v0 = good; v0["version"] = 0;
        QVERIFY(!validateVisualEvents(v0).ok());
        Json vs = good; vs["version"] = "1";
        QVERIFY(!validateVisualEvents(vs).ok());
        Json schema = good; schema["schema"] = "other.schema";
        QCOMPARE(QString::fromStdString(validateVisualEvents(schema).error().code), QString("visual.schema"));
        Json noBeats = good; noBeats.mutObject().erase("beats");
        QVERIFY(!validateVisualEvents(noBeats).ok());
        Json hot = good; hot["beats"].mutArray()[3]["energy"] = 1.5;
        QVERIFY(!validateVisualEvents(hot).ok());
        Json backwards = good; backwards["beats"].mutArray()[5]["seconds"] = 0.0;
        QVERIFY(!validateVisualEvents(backwards).ok());
        Json late = good; late["tracks"].mutArray()[0]["onsets"].mutArray()[0]["seconds"] = 1e9;
        QVERIFY(!validateVisualEvents(late).ok());
        QVERIFY(!validateVisualEvents(Json::array()).ok());
    }
    void energyFollowsDensityAndIgnoresMuted() {
        Composition c = fixtureComposition();
        Json doc = visualEvents(c);
        const auto& beats = doc["beats"].asArray();
        QCOMPARE(beats.size(), std::size_t(16));
        // Beat 8 (bar 2 downbeat): drum 110 + lead 120 is denser than beat 1 (drum 70 only).
        QVERIFY(beats[8]["energy"].asDouble() > beats[1]["energy"].asDouble());
        QVERIFY(beats[8]["downbeat"].asBool());
        QVERIFY(!beats[9]["downbeat"].asBool());
        QCOMPARE(beats[9]["bar"].asInt(), std::int64_t(2));
        QCOMPARE(beats[9]["beatInBar"].asInt(), std::int64_t(1));
        // The muted pad (velocity 127) at beat 4 contributes nothing: beat 4 = drum 110, beat 0 = drum 110 + lead 100.
        QVERIFY(std::abs(beats[4]["energy"].asDouble() / beats[0]["energy"].asDouble() - 110.0 / 210.0) < 1e-12);
        // Densest beat (bar 2 downbeat: 110 + 120 + 90) is the normalization reference.
        QCOMPARE(beats[8]["energy"].asDouble(), 1.0);
        QVERIFY(doc["tracks"].asArray()[2]["muted"].asBool());
        // Tempo change: beat 8 starts at 4.0 s, beat 9 at 4.0 + 60/90 s.
        QCOMPARE(beats[8]["seconds"].asDouble(), 4.0);
        QVERIFY(std::abs(beats[9]["seconds"].asDouble() - (4.0 + 60.0 / 90.0)) < 1e-6);  // 90 BPM stored as 666667 us/quarter
        // Empty composition: valid document, no beats or onsets.
        Composition empty;
        Json e = visualEvents(empty);
        auto ve = validateVisualEvents(e);
        QVERIFY(ve.ok());
        QCOMPARE(ve.value().beats, std::size_t(0));
        QCOMPARE(ve.value().onsets, std::size_t(0));
    }
    void audiovisualExportAlignedWithManifest() {
        auto c = gen::composeSong(req()).value();
        QTemporaryDir dir;
        AvOptions opt;
        auto r = exportAudiovisual(c, dir.path().toStdString(), "AV_0001", opt);
        QVERIFY2(r.ok(), r.ok() ? "" : r.error().message.c_str());
        std::set<std::string> want = {"composition.mid", "preview.wav", "visual_events.json", "av_manifest.json"};
        std::set<std::string> got(r.value().files.begin(), r.value().files.end());
        QVERIFY(got == want);
        QString base = QString::fromStdString(r.value().directory);
        Json man = readJsonFile(base + "/av_manifest.json");
        QCOMPARE(QString::fromStdString(man["schema"].asString()), QString(kAvManifestSchema));
        QCOMPARE(man["version"].asInt(), std::int64_t(kAvManifestVersion));
        QCOMPARE(man["files"].size(), std::size_t(3));  // the manifest does not hash itself
        for (const auto& [name, hash] : man["files"].asObject()) {
            auto bytes = midi::readFileBytes((base + "/" + QString::fromStdString(name)).toStdString(), 512u << 20);
            QVERIFY(bytes.ok());
            QCOMPARE(QString::fromStdString(sha256Hex(bytes.value())), QString::fromStdString(hash.asString()));
        }
        QCOMPARE(QString::fromStdString(sha256Hex(readText((base + "/av_manifest.json").toStdString()).value())),
                 QString::fromStdString(r.value().manifestSha256));
        QCOMPARE(man["video"]["encoded"].asBool(true), false);
        QCOMPARE(QString::fromStdString(man["integrations"]["visualcore"].asString()), QString("not_performed"));
        QCOMPARE(QString::fromStdString(man["integrations"]["projectm"].asString()), QString("not_performed"));
        // WAV + alignment.
        auto wav = audio::parseWav(midi::readFileBytes((base + "/preview.wav").toStdString(), 512u << 20).value());
        QVERIFY(wav.ok());
        QCOMPARE(man["audio"]["sampleRate"].asInt(), std::int64_t(wav.value().sampleRate));
        QCOMPARE(man["audio"]["frames"].asInt(), std::int64_t(wav.value().frames));
        const auto& al = r.value().alignment;
        QCOMPARE(al.size(), c.sections.size() + 1);
        QCOMPARE(QString::fromStdString(al[0].kind), QString("first_onset"));
        for (const auto& p : al) {
            QCOMPARE(p.seconds, c.timeMap.tickToSeconds(p.tick));
            QCOMPARE(p.sample, static_cast<std::size_t>(std::llround(p.seconds * opt.audio.sampleRate)));
            QVERIFY(p.sample < wav.value().frames);
        }
        for (std::size_t i = 0; i < c.sections.size(); ++i) QCOMPARE(al[i + 1].tick, c.timeMap.barToTick(c.sections[i].startBar));
        QVERIFY(r.value().firstOnsetErrorSamples <= 1.0);
        QCOMPARE(man["alignment"]["points"].size(), al.size());
        QVERIFY(man["alignment"]["maxErrorSamples"].asDouble(99) <= 1.0);
        Json ve = readJsonFile(base + "/visual_events.json");
        QVERIFY(validateVisualEvents(ve).ok());
        QVERIFY(ve == visualEvents(c));
        // Existing target refused; failure mid-export leaves nothing behind.
        QVERIFY(!exportAudiovisual(c, dir.path().toStdString(), "AV_0001", opt).ok());
        AvOptions failing; failing.failAfterFile = "preview.wav";
        QVERIFY(!exportAudiovisual(c, dir.path().toStdString(), "AV_0002", failing).ok());
        QVERIFY(!QDir(dir.filePath("AV_0002")).exists());
        QVERIFY(QDir(dir.path()).entryList(QDir::Dirs | QDir::NoDotAndDotDot) == QStringList{"AV_0001"});
        QVERIFY(!exportAudiovisual(c, dir.path().toStdString(), "../escape", opt).ok());
        QVERIFY(!exportAudiovisual(c, dir.path().toStdString(), "", opt).ok());
        // Reference export for the independent adapter oracle.
        QDir(QString(MG_ARTIFACT_DIR) + "/AV_ref").removeRecursively();
        QVERIFY(exportAudiovisual(c, MG_ARTIFACT_DIR, "AV_ref", opt).ok());
    }
    void delayedFirstOnsetMeasuredInAudio() {
        // First audible onset after silence and across a tempo change: the rendered audio must start within one
        // sample of round(seconds * rate), measured on the float buffer (not just recomputed).
        Composition c = fixtureComposition();
        for (auto& t : c.tracks) std::erase_if(t.notes, [](const Note& n) { return n.start < 4000; });
        QTemporaryDir dir;
        AvOptions opt;
        opt.audio.sampleRate = 48000;
        auto r = exportAudiovisual(c, dir.path().toStdString(), "AV_delayed", opt);
        QVERIFY2(r.ok(), r.ok() ? "" : r.error().message.c_str());
        const auto& first = r.value().alignment.front();
        QCOMPARE(first.tick, Tick(4080));  // lead note; drums resume at 4320
        QCOMPARE(first.sample, static_cast<std::size_t>(std::llround(c.timeMap.tickToSeconds(4080) * 48000)));
        QVERIFY(first.sample > 48000 * 4);
        QVERIFY(r.value().firstOnsetErrorSamples <= 1.0);
        QDir(QString(MG_ARTIFACT_DIR) + "/AV_ref_delayed").removeRecursively();
        QVERIFY(exportAudiovisual(c, MG_ARTIFACT_DIR, "AV_ref_delayed", opt).ok());
    }
};

MG_QTEST_GUILESS_MAIN(test_visual, TestVisual)
#include "test_visual.moc"
