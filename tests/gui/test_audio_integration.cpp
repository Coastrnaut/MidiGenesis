// MG-526 audio integration gate (studio level, offscreen, no audio device, no MIDI hardware, no network).
// One studio window per slot drives the phase's features together on one song (4 tracks incl. drums and a muted lead,
// 16 bars of 4/4, 120 BPM then 90 BPM from bar 9). Every printed line carries its evidence label:
//   [ACTUAL]  produced by the product renderer or exporter on this host (sample counts and SHA-256 fingerprints);
//   [LOGICAL] the transport ran without an output device (Options::audioDevice = false);
//   [MOCK]    the MG-521/MG-523 mock MIDI drivers (simulated device loss);
//   [OWNER-PENDING] listed, never executed: speaker listening, DAW import, hardware MIDI unplug, audio device loss.
#include "mg_test_main.h"
#include <QCheckBox>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QtTest>
#include <memory>

#include "export_assistant_dialog.h"
#include "instrument_preview.h"
#include "key_audition.h"
#include "mainwindow.h"
#include "midi_recorder.h"
#include "midigenesis/core/project.h"
#include "midigenesis/export/audio.h"
#include "midigenesis/export/mixer.h"
#include "midigenesis/midi/live.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/qt/midi_devices.h"
#include "track_mixer.h"
#include "transport_status.h"

using namespace mg;
using namespace mg::gui;
using mg::transport::TransportOwner;

namespace {

struct Rig {
    std::int64_t now = 0;
    qt::MockMidiOutputPort* out = nullptr;
    std::shared_ptr<qt::MockMidiOutputPort::Log> outLog;
    qt::MockMidiInputPort* in = nullptr;
};

MainWindow::Options opts(QTemporaryDir& d, Rig* rig) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.manifestDir = QString(MG_FIXTURE_DIR) + "/../../models/manifests";
    o.autosaveMs = 0;
    o.audioDevice = false;  // LOGICAL playback: no output device is opened
    o.midiInputPortFactory = [rig] {
        auto p = std::make_unique<qt::MockMidiInputPort>();
        p->setDevices({"Keys A"});
        rig->in = p.get();
        return std::unique_ptr<qt::MidiInputPort>(std::move(p));
    };
    o.midiOutputPortFactory = [rig] {
        auto p = std::make_unique<qt::MockMidiOutputPort>();
        p->setDevices({"Synth A"});
        p->setClock([rig] { return rig->now; });
        rig->out = p.get();
        rig->outLog = p->log();
        return std::unique_ptr<qt::MidiOutputPort>(std::move(p));
    };
    return o;
}

Composition gateSong() {
    Composition c;
    c.title = "Gate Song";
    c.timeMap.setTempo(0, 120);
    c.timeMap.setTempo(c.timeMap.barToTick(8), 90);
    const char* labels[] = {"intro", "verse", "bridge", "outro"};
    for (int s = 0; s < 4; ++s) c.sections.push_back({labels[s], s == 2 ? "bridge" : "verse", s * 4, 4, 0.5, 0.5, false});
    auto track = [&](const char* name, TrackRole role, int ch, int prog) {
        Track t;
        t.id = c.allocateId();
        t.name = name;
        t.role = role;
        t.channel = ch;
        t.program = prog;
        return t;
    };
    Track piano = track("Piano", TrackRole::Piano, 0, 0), bass = track("Bass", TrackRole::Bass, 1, 33),
          drums = track("Drums", TrackRole::Drums, 9, 0), lead = track("Lead", TrackRole::Lead, 2, 80);
    lead.muted = true;
    const int roots[] = {60, 65, 67, 62};
    for (int bar = 0; bar < 16; ++bar) {
        const Tick b0 = c.timeMap.barToTick(bar);
        const int root = roots[bar % 4];
        for (int iv : {0, 4, 7}) piano.notes.push_back({c.allocateId(), b0, 4 * 480 - 60, root + iv, 70});
        for (int k = 0; k < 4; ++k) {
            bass.notes.push_back({c.allocateId(), b0 + k * 480, 440, root - 24 + (k % 2) * 7, 90});
            drums.notes.push_back({c.allocateId(), b0 + k * 480, 120, k % 2 ? 38 : 36, 100});
            lead.notes.push_back({c.allocateId(), b0 + k * 480, 240, root + 12 + k, 80});
        }
    }
    c.tracks = {piano, bass, drums, lead};
    return c;
}

std::string pcmHash(const QByteArray& pcm) {
    return sha256Hex(std::vector<std::uint8_t>(reinterpret_cast<const std::uint8_t*>(pcm.constData()),
                                               reinterpret_cast<const std::uint8_t*>(pcm.constData()) + pcm.size()));
}
std::vector<std::uint8_t> toPcm16(const audio::Buffer& b) {
    const auto wav = audio::encodeWav16(b);
    return std::vector<std::uint8_t>(wav.end() - std::ptrdiff_t(b.samples.size() * 2), wav.end());
}
std::string json(StudioDocument* d) { return toJson(d->comp()).dump(); }
// What the studio renders for the song: the preview mix applied, with the selected instrument source.
Result<audio::Buffer> expectedSong(MainWindow& w) {
    const Composition c = exporter::applyPreviewMix(w.document()->comp(), w.trackMixer()->previewMix());
    const auto* be = w.instrumentPreview()->backend().get();
    return be ? be->render(c, {}) : audio::render(c, {});
}
QString source(MainWindow& w) {
    return w.instrumentPreview()->resolution().usingFluidSynth ? QStringLiteral("FluidSynth SoundFont") : QStringLiteral("original oscillator synth");
}
constexpr double kEndSeconds = 16.0 + 32.0 * 60.0 / 90.0;  // 37.333 s, tempo map of gateSong()

}  // namespace

class TestAudioIntegration : public QObject {
    Q_OBJECT
private slots:
    void fullSongPlayback() {
        QTemporaryDir d;
        Rig rig;
        MainWindow w(opts(d, &rig));
        w.document()->setComposition(gateSong(), "gate");
        w.togglePlayback();
        auto* t = w.transport();
        QVERIFY(t->isOwner(TransportOwner::Song));
        QVERIFY(t->isPlaying());
        const QByteArray pcm = t->player()->source()->pcm();
        const auto want = expectedSong(w);
        QVERIFY(want.ok());
        const auto wantPcm = toPcm16(want.value());
        QCOMPARE(std::size_t(pcm.size()), wantPcm.size());
        QVERIFY(std::equal(wantPcm.begin(), wantPcm.end(), reinterpret_cast<const std::uint8_t*>(pcm.constData())));
        const auto snap = t->snapshot();
        const double tail = audio::RenderOptions{}.tailSeconds;
        const double mapEnd = w.document()->comp().timeMap.tickToSeconds(w.document()->comp().endTick());
        QVERIFY(std::abs(mapEnd - kEndSeconds) < 1e-4);  // hand-computed oracle (90 BPM is stored in whole microseconds)
        QVERIFY2(std::abs(snap.duration - mapEnd - tail) <= 1.0 / 44100.0 + 1e-9, qPrintable(QString::number(snap.duration, 'f', 6)));
        const auto desc = audio::describe(want.value());
        QVERIFY(desc.peakDbfs > -40.0);  // not silent
        qInfo().noquote() << QString("[ACTUAL] song render (%1): frames=%2 seconds=%3 peak=%4 dBFS sha256=%5")
                                 .arg(source(w))
                                 .arg(pcm.size() / 4)
                                 .arg(snap.duration, 0, 'f', 6)
                                 .arg(desc.peakDbfs, 0, 'f', 2)
                                 .arg(QString::fromStdString(pcmHash(pcm)));
        qInfo().noquote() << "[LOGICAL] playing without an output device:" << t->describe();
        QVERIFY(w.transportStatus()->text().contains("Playing"));
        // End of song: seeking to the end while playing stops there; nothing keeps sounding.
        t->seek(snap.duration);
        QVERIFY(!t->isPlaying());
        QCOMPARE(t->snapshot().position, snap.duration);
        w.stopPlayback();
        QVERIFY(!t->isPlaying());
        QCOMPARE(t->snapshot().position, 0.0);
    }

    void regionAudition() {
        QTemporaryDir d;
        Rig rig;
        MainWindow w(opts(d, &rig));
        w.document()->setComposition(gateSong(), "gate");
        const auto& tm = w.document()->comp().timeMap;
        w.returnToStart();
        auto* t = w.transport();
        QVERIFY(t->isOwner(TransportOwner::Song));
        for (int i = 0; i < 8; ++i) QVERIFY(w.stepBar(1).ok());
        QCOMPARE(t->musicalPosition().bar, 8);  // bar 9 (1-based), after the tempo change
        QCOMPARE(t->snapshot().position, tm.tickToSeconds(tm.barToTick(8)));
        QVERIFY2(w.transportStatus()->text().contains("bar 9"), qPrintable(w.transportStatus()->text()));
        // Loop the bridge (bars 9-12) on the tempo map's bar boundaries.
        const double b9 = tm.tickToSeconds(tm.barToTick(8)), b13 = tm.tickToSeconds(tm.barToTick(12));
        QCOMPARE(b9, 16.0);
        QVERIFY(std::abs(b13 - (16.0 + 16.0 * 60.0 / 90.0)) < 1e-4);  // 90 BPM in whole microseconds
        t->setLoop(b9, b13);
        QVERIFY(t->play().ok());
        QCOMPARE(t->snapshot().loopStart, b9);
        QCOMPARE(t->snapshot().loopEnd, b13);
        t->seek(b9 + 1.0);
        QCOMPARE(t->snapshot().loopEnd, b13);  // a seek inside keeps the loop
        QVERIFY(w.stepBar(1).ok());               // keyboard bar step keeps playing
        QVERIFY(t->isPlaying());
        QVERIFY(w.stepBar(-1).ok());
        QCOMPARE(t->musicalPosition().bar, 8);
        qInfo().noquote() << QString("[LOGICAL] region loop bars 9-12: %1..%2 s; status '%3'").arg(b9).arg(b13, 0, 'f', 6).arg(w.transportStatus()->text());
        w.stopPlayback();
    }

    void abSwitchingAndMeters() {
        QTemporaryDir d;
        Rig rig;
        MainWindow w(opts(d, &rig));
        w.document()->setComposition(gateSong(), "gate");
        auto* t = w.transport();
        const auto* be = w.instrumentPreview()->backend().get();
        Composition cand = w.document()->comp();
        for (auto& n : cand.tracks[1].notes) n.pitch += 12;
        QSignalSpy pre(t, &qt::TransportService::preempted);
        const int renders0 = t->renderCount(), hits0 = t->cacheHits();
        std::string hashA, hashB;
        for (int i = 0; i < 6; ++i) {
            const bool a = i % 2 == 0;
            const Composition& c = a ? w.document()->comp() : cand;
            QVERIFY(t->claimAndLoad(a ? TransportOwner::Song : TransportOwner::CandidateAudition, a ? "song" : "B", a ? "A@1" : "B@1", c, {}, be).ok());
            QVERIFY(t->play().ok());
            const std::string h = pcmHash(t->player()->source()->pcm());
            std::string& keep = a ? hashA : hashB;
            if (keep.empty()) keep = h;
            QCOMPARE(h, keep);
        }
        QCOMPARE(t->renderCount() - renders0, 2);
        QCOMPARE(t->cacheHits() - hits0, 4);
        QCOMPARE(pre.count(), 5);
        QVERIFY(hashA != hashB);
        qInfo().noquote() << QString("[ACTUAL] A/B: 6 switches, 2 renders, 4 cache hits, A=%1 B=%2")
                                 .arg(QString::fromStdString(hashA).left(16), QString::fromStdString(hashB).left(16));
        // The studio's own song path, then meters on that audio.
        w.togglePlayback();
        QVERIFY(t->isOwner(TransportOwner::Song));
        const std::string songHash = pcmHash(t->player()->source()->pcm());
        QVERIFY(w.measureMeters().ok());
        QVERIFY(w.meters()->measured());
        // An edit makes the song audio stale: it is refused, re-rendered, and the meters drop the old audio.
        QVERIFY(w.document()->apply("louder bass", [](Composition& c) {
            for (auto& n : c.tracks[1].notes) n.velocity = 120;
            return okStatus();
        }));
        QVERIFY(t->snapshot().stale);
        QVERIFY(!t->isPlaying());
        auto refused = t->play();
        QVERIFY(!refused.ok());
        QCOMPARE(refused.error().code, std::string("transport.stale"));
        QVERIFY(!w.meters()->measured());
        const int rendersBefore = t->renderCount();
        w.togglePlayback();
        QVERIFY(t->isPlaying());
        QCOMPARE(t->renderCount(), rendersBefore + 1);
        const std::string edited = pcmHash(t->player()->source()->pcm());
        QVERIFY(edited != songHash);
        // The candidate's audio is untouched by the song edit: a cache hit with the same fingerprint.
        const int hitsBefore = t->cacheHits();
        QVERIFY(t->claimAndLoad(TransportOwner::CandidateAudition, "B", "B@1", cand, {}, be).ok());
        QCOMPARE(t->cacheHits(), hitsBefore + 1);
        QCOMPARE(pcmHash(t->player()->source()->pcm()), hashB);
        qInfo().noquote() << "[ACTUAL] after the edit: song re-rendered, sha256" << QString::fromStdString(edited).left(16)
                          << "; candidate reused from the cache";
        w.stopPlayback();
    }

    void streamingEqualsWholeRender() {
        QTemporaryDir d;
        Rig rig;
        MainWindow w(opts(d, &rig));
        if (w.instrumentPreview()->resolution().usingFluidSynth) QSKIP("streaming covers the original oscillator only (MG-519)");
        w.document()->setComposition(gateSong(), "gate");
        auto* t = w.transport();
        t->setStreamingThreshold(10.0);  // the 37 s song streams
        w.togglePlayback();
        QVERIFY(t->isStreaming());
        auto stream = t->player()->source()->stream();
        QVERIFY(stream != nullptr);
        std::vector<float> got, buf(4096 * 2);
        stream->start(0);
        for (int i = 0; i < 100000; ++i) {
            auto r = stream->read(buf.data(), 4096);
            got.insert(got.end(), buf.begin(), buf.begin() + std::ptrdiff_t(r.audioFrames * 2));
            if (r.ended) break;
            if (r.audioFrames == 0) QTest::qWait(1);
        }
        const auto whole = audio::render(exporter::applyPreviewMix(w.document()->comp(), w.trackMixer()->previewMix()), {});
        QVERIFY(whole.ok());
        QVERIFY(got == whole.value().samples);
        qInfo().noquote() << "[ACTUAL] streamed" << got.size() / 2 << "frames, equal to the whole render";
        w.stopPlayback();
    }

    void previewAndKeyAudition() {
        QTemporaryDir d;
        Rig rig;
        MainWindow w(opts(d, &rig));
        w.document()->setComposition(gateSong(), "gate");
        auto* t = w.transport();
        w.togglePlayback();
        QVERIFY(t->isOwner(TransportOwner::Song) && t->isPlaying());
        QSignalSpy pre(t, &qt::TransportService::preempted);
        QVERIFY(w.instrumentPreview()->preview());
        QVERIFY(t->isOwner(TransportOwner::InstrumentPreview));
        QCOMPARE(pre.count(), 1);
        QCOMPARE(pre.at(0).at(0).toInt(), int(TransportOwner::Song));
        t->stop();
        QVERIFY(!t->isPlaying());
        QString err;
        QVERIFY2(w.keyAuditioner()->press(60, &err), qPrintable(err));
        QVERIFY(w.keyAuditioner()->active());
        w.keyAuditioner()->release();
        QVERIFY(!w.keyAuditioner()->active());
        QVERIFY(!t->isPlaying());  // no stuck note
        QVERIFY(w.keyAuditioner()->press(64, &err));
        w.keyAuditioner()->cancel("focus_lost");
        QVERIFY(!t->isPlaying());
        w.togglePlayback();
        QVERIFY(t->isOwner(TransportOwner::Song) && t->isPlaying());
        qInfo().noquote() << "[LOGICAL] preview and key audition share the transport; nothing left playing after release/cancel";
        w.stopPlayback();
    }

    void guidedExport() {
        QTemporaryDir d, out;
        Rig rig;
        MainWindow w(opts(d, &rig));
        w.document()->setComposition(gateSong(), "gate");
        w.togglePlayback();
        const QByteArray pcm = w.transport()->player()->source()->pcm();
        w.stopPlayback();
        auto* dlg = w.exportAssistant();
        dlg->prepare();
        dlg->setFolder(out.path());
        dlg->findChild<QCheckBox*>("exportAudioPreviews")->setChecked(true);
        dlg->setConfirmReplace([](const std::vector<std::string>&) { return false; });  // new folder: never asked
        auto r = dlg->run();
        QVERIFY2(r.ok(), r.ok() ? "" : r.error().message.c_str());
        const auto res = r.value();
        QVERIFY(!res.cancelled && res.audioError.empty() && res.replaced.empty());
        QCOMPARE(res.written.size(), res.plan.files.size());
        const std::string dir = res.plan.directory, name = res.plan.name;
        auto mid = midi::readFileBytes(dir + "/" + name + ".mid");
        QVERIFY(mid.ok());
        auto smf = midi::readSmf(mid.value());
        QVERIFY(smf.ok());
        midi::ImportReport rep;
        auto back = midi::smfToComposition(smf.value(), rep);
        QVERIFY(back.ok());
        std::size_t notesIn = 0, notesBack = 0;
        for (const auto& tr : w.document()->comp().tracks) notesIn += tr.notes.size();
        for (const auto& tr : back.value().tracks) notesBack += tr.notes.size();
        QCOMPARE(notesBack, notesIn);
        // The conductor track ends exactly at the song's end (16 bars): duration on the tempo map is preserved.
        Tick eot = 0;
        for (const auto& ev : smf.value().tracks.front().events) eot = std::max(eot, ev.tick);
        const auto& comp = w.document()->comp();
        QCOMPARE(eot * comp.timeMap.ppq(), comp.endTick() * smf.value().division);
        auto wav = midi::readFileBytes(dir + "/audio/" + name + ".wav");
        QVERIFY(wav.ok());
        QVERIFY(wav.value().size() >= std::size_t(pcm.size()));
        const std::vector<std::uint8_t> data(wav.value().end() - pcm.size(), wav.value().end());
        QVERIFY(std::equal(data.begin(), data.end(), reinterpret_cast<const std::uint8_t*>(pcm.constData())));
        auto meta = midi::readFileBytes(dir + "/stems.json");
        QVERIFY(meta.ok());
        const QString metaText = QString::fromUtf8(reinterpret_cast<const char*>(meta.value().data()), qsizetype(meta.value().size()));
        QVERIFY(!metaText.contains(out.path()) && !metaText.contains(QDir::toNativeSeparators(out.path())));
        qInfo().noquote() << QString("[ACTUAL] guided export: %1 files; song WAV samples equal the transport audio (sha256 %2); MIDI notes %3")
                                 .arg(res.written.size())
                                 .arg(QString::fromStdString(pcmHash(pcm)).left(16))
                                 .arg(notesBack);
    }

    void midiOutputLoss() {
        QTemporaryDir d;
        Rig rig;
        MainWindow w(opts(d, &rig));
        w.document()->setComposition(gateSong(), "gate");
        const std::string before = json(w.document());
        w.midiOutput()->setClock([&rig] { return rig.now; });
        QVERIFY(w.midiOutput()->choose("Synth A").ok());
        QVERIFY(w.playExternal().ok());
        rig.now = 10000;  // 10 s into the song
        w.midiOutput()->pump();
        QVERIFY(w.midiOutput()->playing());
        const std::size_t sentBefore = rig.outLog->sent.size();
        QVERIFY(sentBefore > 0);
        rig.out->unplug();
        rig.now = 20000;
        w.midiOutput()->pump();
        QVERIFY(!w.midiOutput()->playing());
        QCOMPARE(w.midiOutput()->state(), qt::MidiOutputService::State::Lost);
        const int attempts = rig.outLog->attempts;
        const std::size_t sent = rig.outLog->sent.size();
        rig.now = 40000;
        w.midiOutput()->pump();
        w.stopPlayback();
        QCOMPARE(rig.outLog->attempts, attempts);  // nothing more is sent to a lost device
        QCOMPARE(rig.outLog->sent.size(), sent);
        QCOMPARE(rig.outLog->opens, 1);           // no other device is opened
        QCOMPARE(json(w.document()), before);     // the song is unchanged
        QVERIFY(w.midiOutput()->statusText().contains("disconnected"));
        // The in-app transport still plays.
        w.togglePlayback();
        QVERIFY(w.transport()->isPlaying());
        qInfo().noquote() << QString("[MOCK] MIDI output lost after %1 messages: playback stopped, 0 sends afterwards, song unchanged; status '%2'")
                                 .arg(sent)
                                 .arg(w.midiOutput()->statusText());
        w.stopPlayback();
    }

    void midiInputLoss() {
        QTemporaryDir d;
        Rig rig;
        MainWindow w(opts(d, &rig));
        w.document()->setComposition(gateSong(), "gate");
        const std::string before = json(w.document());
        QVERIFY(w.midiInput()->choose("Keys A").ok());
        auto* rec = w.midiRecorder();
        QVERIFY(rec->arm(w.document()->comp().tracks[0].id));
        QVERIFY(rec->start());
        const auto o = rec->originMs();
        rig.in->inject(midi::live::packShort(0x90, 72, 100), o + 0);
        rig.in->inject(midi::live::packShort(0x80, 72, 0), o + 300);
        rig.in->inject(midi::live::packShort(0x90, 74, 100), o + 400);  // held when the input goes away
        QCoreApplication::processEvents();
        rig.in->unplug();
        QTRY_VERIFY(!rec->recording());
        QVERIFY(rec->inputLost());
        QVERIFY(rec->hasPendingTake());
        QCOMPARE(json(w.document()), before);  // the take waits for review; the song is unchanged
        QCOMPARE(w.midiInput()->state(), qt::MidiInputService::State::Lost);
        w.togglePlayback();
        QVERIFY(w.transport()->isPlaying());
        qInfo().noquote() << QString("[MOCK] MIDI input lost during a take: %1 note(s) kept for review, song unchanged; status '%2'")
                                 .arg(rec->pendingTake().size())
                                 .arg(rec->statusText());
        w.stopPlayback();
    }

    void ownerPendingListed() {
        const QStringList pending = {"speaker listening of the gate song and the exported WAV",
                                     "DAW import of the guided export folder",
                                     "hardware MIDI output unplugged during playback",
                                     "hardware MIDI input unplugged during recording",
                                     "audio output device removed during playback"};
        for (const auto& p : pending) qInfo().noquote() << "[OWNER-PENDING]" << p << "(not executed, not claimed)";
        QCOMPARE(pending.size(), 5);
    }
};

MG_QTEST_MAIN(test_audio_integration, TestAudioIntegration)
#include "test_audio_integration.moc"
