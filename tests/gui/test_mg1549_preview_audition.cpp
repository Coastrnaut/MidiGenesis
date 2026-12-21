// MG-1549 (CAP-0185) generator audition, offscreen with logical playback (no device; nothing is claimed audible):
//  - auditionPlaysFastSongUnchanged (backlog.cap_0185.ac01_preview_audio_fast_song_unchanged): Audition with the real
//    preview engine plays the preview through the transport as the instrument preview within 1 s of the click; the
//    song (notes, revision token, undo) is unchanged. Planted negative: without a transport nothing plays and the
//    status says audio is unavailable.
//  - previewNonBlockingAndCancellable (backlog.cap_0185.ac02_preview_nonblocking_and_cancellable): a preparation held
//    for over 1 s keeps every turnaround of a 10 ms timer under 100 ms; a repeat click with the same request cancels
//    (no preview is shown or played, also when the late result arrives). Planted negative: a click with a changed seed
//    starts the new preview instead of cancelling.
#include "mg_test_main.h"
#include <QAbstractButton>
#include <QElapsedTimer>
#include <QScopeGuard>
#include <QSemaphore>
#include <QSpinBox>
#include <QTemporaryDir>
#include <QTimer>
#include <QtTest>

#include <algorithm>
#include <atomic>

#include "generator_browser.h"
#include "midigenesis/generators/strategy_browser.h"
#include "midigenesis/qt/transport.h"

using namespace mg;
using namespace mg::gui;

namespace {
Composition fixture() {
    Composition c;
    const gen::Context fx = gen::catalogFixtureContext();
    c.title = "Audition study";
    c.timeMap = fx.timeMap;
    c.key = fx.key;
    c.chords = fx.chords;
    c.sections = {{"a", "verse", 0, 8, 0.5, 0.5, false}};
    Track lead;
    lead.id = c.allocateId();
    lead.role = TrackRole::Lead;
    lead.name = "Lead";
    for (int bar = 0; bar < 8; ++bar) {
        Note n;
        n.id = c.allocateId();
        n.start = bar * 1920;
        n.duration = 960;
        n.pitch = 72;
        n.velocity = 90;
        lead.notes.push_back(n);
    }
    c.tracks = {lead};
    return c;
}
std::string dump(const Composition& c) { return toJson(c).dump(); }

// Holds every preview with seed 1 until released.
struct SlowEngine {
    QSemaphore begun, mayFinish;
    std::atomic<int> calls{0};
    GeneratorBrowserPanel::PreviewFunction function() {
        return [this](const gen::PreviewRequest& r, const gen::Context& c) {
            ++calls;
            if (r.seed == 1) {
                begun.release();
                mayFinish.acquire();
            }
            return gen::previewStrategy(r, c);
        };
    }
};
}  // namespace

class TestMg1549PreviewAudition : public QObject {
    Q_OBJECT
private slots:
    void auditionPlaysFastSongUnchanged();
    void previewNonBlockingAndCancellable();
};

void TestMg1549PreviewAudition::auditionPlaysFastSongUnchanged() {
    QTemporaryDir d;
    StudioDocument doc;
    doc.setComposition(fixture(), "fixture");
    const std::string notes = dump(doc.comp());
    const QString revision = doc.revisionToken();
    const bool couldUndo = doc.canUndo();
    qt::TransportService transport(false);
    GeneratorBrowserPanel p(&doc, d.filePath("settings.ini"));
    p.setTransport(&transport);
    auto* audition = p.findChild<QAbstractButton*>("generatorAudition");
    QVERIFY(audition && !audition->accessibleName().isEmpty() && (audition->focusPolicy() & Qt::TabFocus));
    QVERIFY(p.selectStrategy("contour_arch"));
    QCOMPARE(p.lastAuditionMs(), -1.0);
    QElapsedTimer clock;
    clock.start();
    audition->click();
    QTRY_VERIFY_WITH_TIMEOUT(p.auditionPlaying(), 5000);
    const double ms = static_cast<double>(clock.nsecsElapsed()) / 1e6;
    qInfo("click to play: panel %.1f ms, measured %.1f ms", p.lastAuditionMs(), ms);
    QVERIFY2(p.lastAuditionMs() >= 0.0 && p.lastAuditionMs() <= 1000.0, qPrintable(QString::number(p.lastAuditionMs())));
    QVERIFY2(ms <= 1000.0, qPrintable(QString::number(ms)));
    QVERIFY(transport.isOwner(transport::TransportOwner::InstrumentPreview));
    QVERIFY2(p.statusText().contains("Auditioning contour_arch"), qPrintable(p.statusText()));
    QVERIFY(p.currentPreview().has_value());
    QCOMPARE(dump(doc.comp()), notes);
    QCOMPARE(doc.revisionToken(), revision);
    QCOMPARE(doc.canUndo(), couldUndo);

    // Planted negative: no transport, nothing plays and the panel says so; the song is still unchanged.
    GeneratorBrowserPanel q(&doc, d.filePath("settings2.ini"));
    QVERIFY(q.selectStrategy("contour_arch"));
    transport.stop();
    QVERIFY(q.startAudition());
    QTRY_VERIFY_WITH_TIMEOUT(q.currentPreview().has_value(), 5000);
    QVERIFY(!q.auditionPlaying());
    QVERIFY2(q.statusText().contains("Audio is unavailable"), qPrintable(q.statusText()));
    QCOMPARE(q.lastAuditionMs(), -1.0);
    QCOMPARE(dump(doc.comp()), notes);
}

void TestMg1549PreviewAudition::previewNonBlockingAndCancellable() {
    QTemporaryDir d;
    StudioDocument doc;
    doc.setComposition(fixture(), "fixture");
    const std::string notes = dump(doc.comp());
    qt::TransportService transport(false);
    SlowEngine engine;
    GeneratorBrowserPanel p(&doc, d.filePath("settings.ini"));
    p.setTransport(&transport);
    p.setPreviewFunction(engine.function());
    const auto letGo = qScopeGuard([&engine] { engine.mayFinish.release(4); });
    auto* preview = p.findChild<QAbstractButton*>("generatorPreview");
    auto* audition = p.findChild<QAbstractButton*>("generatorAudition");
    auto* seed = p.findChild<QSpinBox*>("generatorSeed");
    QVERIFY(preview && audition && seed);
    QVERIFY(p.selectStrategy("contour_arch"));
    seed->setValue(1);

    for (QAbstractButton* button : {audition, preview}) {
        button->click();
        QVERIFY(engine.begun.tryAcquire(1, 10000));
        QVERIFY(p.previewRunning());
        // Event-loop turnaround while the preparation is held for 1.2 s.
        QElapsedTimer held, gap;
        held.start();
        gap.start();
        double worst = 0.0;
        int ticks = 0;
        QTimer timer;
        timer.setInterval(10);
        QObject::connect(&timer, &QTimer::timeout, [&] {
            worst = std::max(worst, static_cast<double>(gap.nsecsElapsed()) / 1e6);
            gap.restart();
            ++ticks;
        });
        timer.start();
        while (held.elapsed() < 1200) QTest::qWait(20);
        timer.stop();
        // The gap still open at the end counts too, so a window that stopped answering cannot pass. The number of ticks is
        // not limited: it depends on the machine (macos-ci: 20 ticks, worst 89.3 ms), the 100 ms limit is the requirement.
        worst = std::max(worst, static_cast<double>(gap.nsecsElapsed()) / 1e6);
        qInfo("%s: %d turnarounds while preparing, worst %.1f ms", qPrintable(button->objectName()), ticks, worst);
        QVERIFY2(ticks > 0 && worst < 100.0, qPrintable(QString("ticks %1 worst %2").arg(ticks).arg(worst)));
        QVERIFY(p.previewRunning());
        // The repeat click with the same request cancels.
        button->click();
        QVERIFY(!p.previewRunning());
        QVERIFY2(p.statusText().contains("Preview cancelled"), qPrintable(p.statusText()));
        const QString said = p.statusText();
        engine.mayFinish.release();
        QTest::qWait(300);  // the late result arrives and is dropped
        QVERIFY(!p.currentPreview().has_value());
        QVERIFY(!p.auditionPlaying());
        QCOMPARE(p.statusText(), said);
    }
    QVERIFY(!transport.isOwner(transport::TransportOwner::InstrumentPreview));

    // Planted negative: a click with a changed seed starts the new preview instead of cancelling.
    audition->click();
    QVERIFY(engine.begun.tryAcquire(1, 10000));
    seed->setValue(2);
    audition->click();
    QVERIFY(p.previewRunning());
    QVERIFY2(!p.statusText().contains("cancelled"), qPrintable(p.statusText()));
    engine.mayFinish.release();
    QTRY_VERIFY_WITH_TIMEOUT(p.auditionPlaying(), 5000);
    QCOMPARE(p.currentPreview()->request.seed, std::uint64_t(2));
    QCOMPARE(dump(doc.comp()), notes);
}

MG_QTEST_MAIN(test_mg1549_preview_audition, TestMg1549PreviewAudition)
#include "test_mg1549_preview_audition.moc"
