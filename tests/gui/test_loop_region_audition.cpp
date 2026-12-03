// MG-501 loop region audition through the A/B controller and its panel (offscreen; [LOGICAL] transport without an
// output device, [ACTUAL] PCM fingerprints of the product renderer). Selected bars with one bar of lead-in and lead-out
// loop on the exact tick/second map (tempo change from bar 9, 3/4 from bar 11); playback starts at the lead-in; the
// loop survives an A/B switch on the same ticks; nothing else changes: no re-render, the same audio fingerprint, the
// songs and mixer untouched, the loop cleared exactly; refusals keep the previous loop; the panel's spin boxes and
// buttons drive it by keyboard.
#include "mg_test_main.h"
#include <QCryptographicHash>
#include <QPushButton>
#include <QSpinBox>
#include <QtTest>

#include "ab_audition_controller.h"
#include "ab_audition_panel.h"
#include "accessible_naming.h"
#include "midigenesis/core/loop_region.h"
#include "midigenesis/core/project.h"
#include "midigenesis/qt/midi_devices.h"
#include "midigenesis/qt/transport.h"
#include <memory>

using namespace mg;
using namespace mg::gui;
using exporter::AbSide;
using transport::TransportOwner;

namespace {

Composition song() {
    Composition c;
    c.title = "Loop";
    c.timeMap.setTempo(8 * 1920, 90.0);
    c.timeMap.setMeter(10, 3, 4);
    Track t;
    t.id = c.allocateId();
    t.name = "Keys";
    const Tick starts[14] = {0, 1920, 3840, 5760, 7680, 9600, 11520, 13440, 15360, 17280, 19200, 20640, 22080, 23520};
    for (Tick s : starts) t.notes.push_back({c.allocateId(), s, 480, 60, 90});
    t.notes.back().duration = 1440;
    c.tracks.push_back(t);
    return c;
}

std::string pcmHash(const QByteArray& pcm) { return QCryptographicHash::hash(pcm, QCryptographicHash::Sha256).toHex().toStdString(); }

}  // namespace

class TestLoopRegionAudition : public QObject {
    Q_OBJECT
private slots:
    void exactLoopNoUnrelatedChanges() {
        qt::TransportService t(false);
        AbAuditionController ab(&t);
        const Composition a = song();
        Composition b = a;
        for (auto& n : b.tracks[0].notes) n.pitch = 64;
        const std::string aBytes = toJson(a).dump(), bBytes = toJson(b).dump();
        QCOMPARE(ab.setLoopRegion(9, 10).error().code, std::string("ab.not_loaded"));
        QVERIFY(ab.load(a, b, {}, "tokA", "candB").ok());
        const std::string hash0 = pcmHash(t.player()->source()->pcm());
        const int renders0 = t.renderCount(), loads0 = t.loadCount();
        QVERIFY(ab.setLoopRegion(9, 10, 1, 1).ok());
        // Hand map: bar 8 starts at 14 s (120 BPM), bar 12 at 16 s + 11 quarters at 90 BPM.
        const auto snap = t.snapshot();
        QVERIFY(std::abs(snap.loopStart - 14.0) < 1e-6);
        QVERIFY(std::abs(snap.loopEnd - (16.0 + 11.0 * 2.0 / 3.0)) < 1e-4);
        QVERIFY(std::abs(snap.position - 14.0) < 1e-6);
        QVERIFY(ab.loopRegion().has_value() && ab.loopRegion()->contextFromBar == 8 && ab.loopRegion()->contextToBar == 11);
        QCOMPARE(t.renderCount(), renders0);
        QCOMPARE(t.loadCount(), loads0);
        QCOMPARE(pcmHash(t.player()->source()->pcm()), hash0);
        QVERIFY(ab.play().ok());
        QVERIFY(t.isPlaying());
        // A/B switch keeps the loop on the same ticks (same tempo map here: same seconds).
        QVERIFY(ab.switchTo(AbSide::B).ok());
        QVERIFY(std::abs(t.snapshot().loopStart - 14.0) < 1e-6 && std::abs(t.snapshot().loopEnd - snap.loopEnd) < 1e-6);
        QVERIFY(t.isPlaying());
        // A refusal keeps the loop as it was.
        QCOMPARE(ab.setLoopRegion(12, 20).error().code, std::string("transport.loop_bars"));
        QVERIFY(std::abs(t.snapshot().loopStart - 14.0) < 1e-6);
        // Clearing removes exactly the loop.
        ab.clearLoop();
        QVERIFY(!(t.snapshot().loopEnd > t.snapshot().loopStart));
        QVERIFY(!ab.loopRegion().has_value());
        // Nothing unrelated changed: the inputs and the rendered material.
        QCOMPARE(toJson(a).dump(), aBytes);
        QCOMPARE(toJson(b).dump(), bBytes);
        QVERIFY(ab.describe().contains("B playing"));
        // A stale audition refuses loops.
        ab.invalidate();
        QCOMPARE(ab.setLoopRegion(9, 10).error().code, std::string("ab.stale"));
        QVERIFY(ab.load(a, b, {}, "tokA", "candB").ok());
        qInfo().noquote() << QString("[LOGICAL] %1; [ACTUAL] A=%2").arg(QString::fromStdString(ab.loopRegion() ? "" : "loop cleared"),
                                                                       QString::fromStdString(hash0).left(16));
        ab.stop();
    }

    void externalOutputHasNoLoop() {
        std::int64_t now = 0;
        auto port = std::make_unique<qt::MockMidiOutputPort>();
        port->setDevices({"Synth A"});
        port->setClock([&now] { return now; });
        qt::MidiOutputService midi(std::move(port));
        midi.setClock([&now] { return now; });
        QVERIFY(midi.choose("Synth A").ok());
        qt::TransportService t(false);
        AbAuditionController ab(&t, &midi);
        const Composition a = song();
        QVERIFY(ab.load(a, a, {}, "tokA", "candB").ok());
        QVERIFY(ab.setOutput(AbAuditionController::Output::ExternalMidi).ok());
        QCOMPARE(ab.setLoopRegion(3, 4).error().code, std::string("ab.loop_external"));
        QVERIFY(!ab.loopRegion().has_value());
        QVERIFY(!(t.snapshot().loopEnd > t.snapshot().loopStart));
    }

    void panelLoopByKeyboard() {
        qt::TransportService t(false);
        AbAuditionController ab(&t);
        AbAuditionPanel panel(&ab);
        panel.show();
        QVERIFY(QTest::qWaitForWindowExposed(&panel));
        const Composition a = song();
        QVERIFY(ab.load(a, a, {}, "tokA", "candB").ok());
        const auto defects = namingDefects(&panel);
        for (const auto& d : defects) qWarning() << d.rule << d.path << d.name << d.detail;
        QVERIFY(defects.isEmpty());
        auto* from = panel.findChild<QSpinBox*>("abAuditionLoopFrom");
        auto* to = panel.findChild<QSpinBox*>("abAuditionLoopTo");
        QVERIFY(from && to);
        QCOMPARE(to->maximum(), 14);
        from->setFocus();
        from->selectAll();
        QTest::keyClicks(from, "3");
        to->setFocus();
        to->selectAll();
        QTest::keyClicks(to, "4");
        auto* apply = panel.findChild<QPushButton*>("abAuditionLoopApply");
        apply->setFocus();
        QTest::keyClick(apply, Qt::Key_Space);
        QVERIFY(ab.loopRegion().has_value() && ab.loopRegion()->fromBar == 3 && ab.loopRegion()->toBar == 4);
        QVERIFY(panel.stateText().contains("Loop bars 3-4"));
        QVERIFY(std::abs(t.snapshot().loopStart - 2.0) < 1e-6 && std::abs(t.snapshot().loopEnd - 10.0) < 1e-6);
        auto* clear = panel.findChild<QPushButton*>("abAuditionLoopClear");
        clear->setFocus();
        QTest::keyClick(clear, Qt::Key_Space);
        QVERIFY(!ab.loopRegion().has_value());
    }
};

MG_QTEST_MAIN(test_loop_region_audition, TestLoopRegionAudition)
#include "test_loop_region_audition.moc"
