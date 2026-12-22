// MG-2973 (additions to MG-131): the audiovisual export refuses audio whose first non-silent frame is more than one
// sample away from the declared first onset (av.alignment), and every refused export leaves the parent folder exactly
// as it was (no target, no staging .partial folder). The misalignment is planted with the test-only
// AvOptions::delayFramesForTest; the audio is the built-in synthetic renderer only.
#include "mg_test_main.h"
#include <QDir>
#include <QTemporaryDir>
#include <QtTest>

#include <string>
#include <vector>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/project.h"
#include "midigenesis/export/visual.h"
#include "midigenesis/midi/smf.h"

using namespace mg;
using namespace mg::exporter;

namespace {
Composition smallSong() {
    Composition c;
    c.title = "MG-2973 alignment";
    c.timeMap.setTempo(0, 120);
    c.timeMap.setMeter(0, 4, 4);
    c.sections = {{"a", "verse", 0, 2, 0.5, 0.5}};
    Track lead;
    lead.id = c.allocateId();
    lead.name = "Lead";
    lead.role = TrackRole::Lead;
    lead.channel = 0;
    lead.program = 80;
    lead.notes = {{c.allocateId(), 480, 480, 72, 100}, {c.allocateId(), 1920, 960, 76, 110}};
    c.tracks = {lead};
    return c;
}

QStringList listing(const QString& dir) {
    QStringList all = QDir(dir).entryList(QDir::AllEntries | QDir::Hidden | QDir::NoDotAndDotDot, QDir::Name);
    return all;
}

std::vector<std::uint8_t> bytesOf(const QString& path) {
    auto b = midi::readFileBytes(path.toStdString(), 512u << 20);
    return b.ok() ? b.value() : std::vector<std::uint8_t>{};
}
}  // namespace

class TestMg2973AvAlignment : public QObject {
    Q_OBJECT
private slots:
    void delayBoundary() {
        const Composition c = smallSong();
        QTemporaryDir dir;
        const std::string parent = dir.path().toStdString();
        auto plain = exportAudiovisual(c, parent, "plain");
        QVERIFY2(plain.ok(), plain.ok() ? "" : plain.error().message.c_str());
        const double e0 = plain.value().firstOnsetErrorSamples;
        QCOMPARE(e0, 0.0);  // the synthetic renderer starts on the declared sample, so the delays below are literal

        // Delay 0 is byte-identical to an export without the option (all four files).
        AvOptions zero;
        zero.delayFramesForTest = 0;
        QVERIFY(exportAudiovisual(c, parent, "zero", zero).ok());
        for (const char* f : {"composition.mid", "preview.wav", "visual_events.json", "av_manifest.json"})
            QVERIFY2(bytesOf(dir.filePath(QString("plain/") + f)) == bytesOf(dir.filePath(QString("zero/") + f)), f);
        // A negative delay is treated as 0.
        AvOptions negative;
        negative.delayFramesForTest = -5;
        QVERIFY(exportAudiovisual(c, parent, "negative", negative).ok());
        QVERIFY(bytesOf(dir.filePath("plain/preview.wav")) == bytesOf(dir.filePath("negative/preview.wav")));

        // The tolerance boundary: a delay of 1 frame is written with an error of exactly 1 sample.
        AvOptions edge;
        edge.delayFramesForTest = 1;
        auto atEdge = exportAudiovisual(c, parent, "edge", edge);
        QVERIFY2(atEdge.ok(), atEdge.ok() ? "" : atEdge.error().message.c_str());
        QCOMPARE(atEdge.value().firstOnsetErrorSamples, 1.0);

        // One more frame is refused with av.alignment naming the error (2 samples), and leaves nothing.
        const QStringList before = listing(dir.path());
        AvOptions over;
        over.delayFramesForTest = 2;
        auto refused = exportAudiovisual(c, parent, "over", over);
        QVERIFY(!refused.ok());
        QCOMPARE(QString::fromStdString(refused.error().code), QString("av.alignment"));
        QVERIFY2(refused.error().message.find("misaligned by 2") != std::string::npos, refused.error().message.c_str());
        QCOMPARE(listing(dir.path()), before);
        QVERIFY(!QDir(dir.filePath("over")).exists());
        QVERIFY(!QDir(dir.filePath("over.partial")).exists());

        // A far larger delay is refused the same way.
        AvOptions far;
        far.delayFramesForTest = 4410;
        auto farOff = exportAudiovisual(c, parent, "far", far);
        QVERIFY(!farOff.ok());
        QCOMPARE(QString::fromStdString(farOff.error().code), QString("av.alignment"));
        QCOMPARE(listing(dir.path()), before);
    }
    void refusedExportLeavesNothing() {
        const Composition c = smallSong();
        QTemporaryDir dir;
        const std::string parent = dir.path().toStdString();
        const QStringList before = listing(dir.path());
        for (const char* f : {"composition.mid", "preview.wav", "visual_events.json"}) {
            AvOptions failing;
            failing.failAfterFile = f;
            auto r = exportAudiovisual(c, parent, "planted", failing);
            QVERIFY2(!r.ok(), f);
            QCOMPARE(QString::fromStdString(r.error().code), QString("av.simulated_failure"));
            QCOMPARE(listing(dir.path()), before);
            QVERIFY(!QDir(dir.filePath("planted")).exists());
            QVERIFY(!QDir(dir.filePath("planted.partial")).exists());
        }
        // After the refusals the same name exports normally.
        QVERIFY(exportAudiovisual(c, parent, "planted").ok());
        QCOMPARE(listing(dir.path()), QStringList{"planted"});
    }
};

MG_QTEST_GUILESS_MAIN(test_mg2973_av_alignment, TestMg2973AvAlignment)
#include "test_mg2973_av_alignment.moc"
