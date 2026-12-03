// MG-548 memory budgets in the studio: the legacy undo history keeps within its byte cap on a 100,000-note song and the
// document says plainly how many steps are kept; the window reads the caps from settings (memory/undoHistoryMb,
// memory/renderCacheMb), applies them to the history and the transport's render cache, falls back to the defaults with
// a message for invalid values, and reports a render that is too large to keep.
#include "mg_test_main.h"
#include <QSettings>
#include <QStatusBar>
#include <QTemporaryDir>
#include <QtTest>

#include "document.h"
#include "mainwindow.h"
#include "midigenesis/core/memory_budget.h"
#include "midigenesis/pianoroll/stress.h"
#include "midigenesis/qt/transport.h"

using namespace mg;
using namespace mg::gui;

namespace {
MainWindow::Options opts(QTemporaryDir& d) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.manifestDir = QString(MG_FIXTURE_DIR) + "/../../models/manifests";
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    return o;
}
void writeSettings(const QString& file, const QVariant& undoMb, const QVariant& renderMb) {
    QSettings s(file, QSettings::IniFormat);
    s.setValue("memory/undoHistoryMb", undoMb);
    s.setValue("memory/renderCacheMb", renderMb);
    s.sync();
}
}  // namespace

class TestMemoryBudget : public QObject {
    Q_OBJECT
private slots:
    void legacyHistoryStaysWithinCap() {
        auto big = roll::makeStressCase("notes100k");
        QVERIFY(big.ok());
        const std::uint64_t one = estimateBytes(big.value());
        StudioDocument doc;  // legacy mode
        MemoryBudget b;
        b.undoHistoryBytes = std::max<std::uint64_t>(kMinBudgetBytes, one * 3 + one / 2);
        QVERIFY(doc.setMemoryBudget(b).ok());
        doc.setComposition(big.value(), "seed");
        QVERIFY(doc.memoryNotice().isEmpty() || b.undoHistoryBytes < one * 2);
        for (int i = 0; i < 8; ++i)
            QVERIFY(doc.apply("nudge", [](Composition& c) { c.tracks.front().notes.front().pitch ^= 1; return okStatus(); }));
        QVERIFY(doc.historyBytes() <= b.undoHistoryBytes);
        const QString notice = doc.memoryNotice();
        QVERIFY2(notice.contains(QStringLiteral("Undo keeps the last")), qPrintable(notice));
        QVERIFY(notice.contains(QStringLiteral("MB")));
        QVERIFY(doc.canUndo());
        std::printf("MG-548 legacy history: one notes100k copy ~%llu bytes (estimate), cap %llu bytes, kept bytes %llu; notice: %s\n",
                    static_cast<unsigned long long>(one), static_cast<unsigned long long>(b.undoHistoryBytes),
                    static_cast<unsigned long long>(doc.historyBytes()), qPrintable(notice));
        // Refused budget: unchanged.
        MemoryBudget bad;
        bad.undoHistoryBytes = 1;
        QCOMPARE(QString::fromStdString(doc.setMemoryBudget(bad).error().code), QStringLiteral("memory.options"));
        QCOMPARE(doc.memoryBudget().undoHistoryBytes, b.undoHistoryBytes);
    }

    void windowAppliesSettings() {
        QTemporaryDir d;
        auto o = opts(d);
        writeSettings(o.settingsFile, 1024, 64);
        MainWindow w(o);
        QCOMPARE(w.document()->memoryBudget().undoHistoryBytes, 1024 * kMiB);
        QCOMPARE(w.document()->memoryBudget().renderCacheBytes, 64 * kMiB);
        QCOMPARE(std::uint64_t(w.transport()->renderCache()->stats().maxBytes), 64 * kMiB);
    }

    void invalidSettingsFallBack() {
        QTemporaryDir d;
        auto o = opts(d);
        writeSettings(o.settingsFile, 1, QStringLiteral("lots"));
        MainWindow w(o);
        QCOMPARE(w.document()->memoryBudget().undoHistoryBytes, kDefaultUndoHistoryBytes);
        QCOMPARE(w.document()->memoryBudget().renderCacheBytes, kDefaultRenderCacheBytes);
        QVERIFY(w.memoryNotices().join('\n').contains(QStringLiteral("memory limits in the settings are not valid")));
    }

    void renderTooLargeIsReported() {
        QTemporaryDir d;
        auto o = opts(d);
        writeSettings(o.settingsFile, 512, 16);  // the smallest audio cap
        MainWindow w(o);
        auto song = roll::makeStressCase("song160");  // minutes of audio: larger than 16 MB as rendered samples
        QVERIFY(song.ok());
        w.transport()->setStreamingThreshold(0.0);    // render in memory (the cache path), not streamed
        const auto refusedBefore = w.transport()->renderCache()->stats().refused;
        QVERIFY(w.transport()->claimAndLoad(transport::TransportOwner::Song, QStringLiteral("song"), QStringLiteral("k1"), song.value()).ok());
        QCoreApplication::processEvents();
        QVERIFY(w.transport()->renderCache()->stats().refused > refusedBefore);
        QVERIFY(w.memoryNotices().join('\n').contains(QStringLiteral("not kept")));
    }
};

MG_QTEST_MAIN(test_memory_budget, TestMemoryBudget)
#include "test_memory_budget.moc"
