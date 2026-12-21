// MG-3814 (CAP-0614, backlog.cap_0614.ac03_show_archive_import_progress_cancel): a real archive of a song with many
// versions is imported through the progress window: six steps in order, a percentage that never goes back and ends at
// 100, and the same versions as the source. Cancelling in each of the six steps says cancelled, leaves only the archive
// in the folder (its bytes unchanged), and the same import then works. Escape and the close button cancel too; a damaged
// archive keeps its refusal. No provider here.
#include "mg_test_main.h"
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QLabel>
#include <QProgressDialog>
#include <QPushButton>
#include <QTemporaryDir>
#include <QtTest>
#include <vector>

#include "archive_import_progress.h"
#include "document.h"
#include "midigenesis/workspace/import_progress.h"

using namespace mg;
using namespace mg::gui;

namespace {
Composition seed() {
    Composition c;
    c.title = "Received";
    Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    for (int i = 0; i < 4; ++i) {
        Note n;
        n.id = c.allocateId();
        n.start = i * 480;
        n.duration = 240;
        n.pitch = 60 + i;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}
QByteArray fileHash(const QString& path) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return {};
    return QCryptographicHash::hash(f.readAll(), QCryptographicHash::Sha256);
}
QStringList names(const QString& folder) {
    return QDir(folder).entryList(QDir::AllEntries | QDir::NoDotAndDotDot | QDir::Hidden | QDir::System, QDir::Name);
}
QStringList versions(StudioDocument& doc) {
    QStringList out;
    for (const auto& e : doc.historyEntries()) out << e.revision;
    return out;
}
// An exported song with `edits` edits; returns the ids of its versions, newest first.
QStringList makeArchive(const QString& songFolder, const QString& archive, int edits) {
    StudioDocument doc;
    if (!doc.attachWorkspace(songFolder).ok()) return {};
    doc.setComposition(seed(), "seed");
    for (int i = 0; i < edits; ++i)
        (void)doc.apply(QStringLiteral("edit %1").arg(i), [i](Composition& c) {
            c.tracks[0].notes[static_cast<std::size_t>(i % 4)].velocity = 20 + (i % 100);
            return okStatus();
        });
    const bool ok = doc.exportArchive(archive).ok();
    const QStringList out = versions(doc);
    return ok && doc.shutdown().ok() ? out : QStringList();
}
}  // namespace

class TestArchiveImportProgress : public QObject {
    Q_OBJECT
private slots:
    void progressThenCancelInEveryStep();
    void escapeAndCloseCancel();
    void refusalsKeepTheirMessage();
    void fractionsNeverDecrease();
};

void TestArchiveImportProgress::progressThenCancelInEveryStep() {
    QTemporaryDir source, place;
    const QString archive = place.filePath("song.mgarchive"), target = place.filePath("received");
    const QStringList expected = makeArchive(source.filePath("song"), archive, 120);
    QVERIFY(expected.size() > 120);
    const QByteArray archiveHash = fileHash(archive);
    const std::vector<ws::ImportStep> steps{ws::ImportStep::Check,        ws::ImportStep::Unpack, ws::ImportStep::Verify,
                                            ws::ImportStep::ReadVersions, ws::ImportStep::Create, ws::ImportStep::Finish};

    // US2: cancel once in every step.
    for (ws::ImportStep at : steps) {
        bool cancelled = false;
        QString said;
        const QString msg = importArchiveWithProgress(nullptr, archive, target, [&](QProgressDialog& w, const ws::ImportProgress& p) {
            if (p.step != at || cancelled) return;
            cancelled = true;
            auto* button = w.findChild<QPushButton*>();
            QVERIFY(button && button->isEnabled() && w.isVisible());
            button->click();
            said = w.labelText();
        });
        const QByteArray step = QByteArray(ws::importStepName(at).data());
        QVERIFY2(cancelled, step.constData());
        QCOMPARE(said, QStringLiteral("Cancelling..."));
        QVERIFY2(msg == "The import was cancelled. Nothing was created and the open song is unchanged.", qPrintable(msg));
        QVERIFY2(names(place.path()) == QStringList{"song.mgarchive"}, qPrintable(step + ": " + names(place.path()).join(", ")));
        QCOMPARE(fileHash(archive), archiveHash);
    }

    // US1: the same import, not cancelled.
    std::vector<ws::ImportStep> seen;
    int last = -1, readUpdates = 0;
    QStringList texts;
    const QString msg = importArchiveWithProgress(nullptr, archive, target, [&](QProgressDialog& w, const ws::ImportProgress& p) {
        QCOMPARE(w.objectName(), QStringLiteral("archiveImportProgress"));
        QVERIFY(!w.accessibleName().isEmpty() && w.isVisible());
        QVERIFY2(w.value() >= last, qPrintable(QStringLiteral("%1 after %2").arg(w.value()).arg(last)));
        last = w.value();
        QVERIFY2(w.labelText().contains(QString::fromStdString(ws::importStepText(p.step))) && w.labelText().endsWith(QStringLiteral(" %1%").arg(last)),
                 qPrintable(w.labelText()));
        if (p.step == ws::ImportStep::ReadVersions) ++readUpdates;
        if (seen.empty() || seen.back() != p.step) seen.push_back(p.step);
    });
    QVERIFY2(msg.startsWith("Imported "), qPrintable(msg));
    auto all = steps;
    all.push_back(ws::ImportStep::Done);
    QVERIFY(seen == all);  // SC-001: every step once, in order
    QCOMPARE(last, 100);
    QVERIFY2(readUpdates > 10, qPrintable(QString::number(readUpdates)));  // advances within the step
    QCOMPARE(names(place.path()), (QStringList{"received", "song.mgarchive"}));
    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(target).ok());
    QCOMPARE(versions(doc), expected);  // SC-003
    QVERIFY(doc.shutdown().ok());
}

void TestArchiveImportProgress::escapeAndCloseCancel() {
    QTemporaryDir source, place;
    const QString archive = place.filePath("song.mgarchive");
    QVERIFY(!makeArchive(source.filePath("song"), archive, 3).isEmpty());
    for (const bool escape : {true, false}) {
        bool asked = false;
        const QString msg = importArchiveWithProgress(nullptr, archive, place.filePath("received"), [&](QProgressDialog& w, const ws::ImportProgress& p) {
            if (p.step != ws::ImportStep::Verify || asked) return;
            asked = true;
            if (escape) QTest::keyClick(&w, Qt::Key_Escape);
            else w.close();
        });
        QVERIFY(asked);
        QVERIFY2(msg.startsWith("The import was cancelled."), qPrintable(msg));
        QCOMPARE(names(place.path()), QStringList{"song.mgarchive"});
    }
}

void TestArchiveImportProgress::refusalsKeepTheirMessage() {
    QTemporaryDir source, place;
    const QString archive = place.filePath("song.mgarchive");
    QVERIFY(!makeArchive(source.filePath("song"), archive, 3).isEmpty());
    QFile f(archive);
    QVERIFY(f.open(QIODevice::ReadWrite) && f.seek(f.size() / 2));
    const char byte = f.peek(1).at(0);
    QVERIFY(f.putChar(static_cast<char>(byte ^ 0x5a)));
    f.close();
    const QString msg = importArchiveWithProgress(nullptr, archive, place.filePath("received"));
    QVERIFY2(msg.startsWith("The archive was not imported (ws.archive."), qPrintable(msg));
    QCOMPARE(names(place.path()), QStringList{"song.mgarchive"});
    QVERIFY(QDir(place.path()).mkdir("received"));
    QVERIFY(importArchiveWithProgress(nullptr, archive, place.filePath("received")).contains("ws.import.exists"));
}

void TestArchiveImportProgress::fractionsNeverDecrease() {
    double before = 0.0;
    for (int s = 0; s < ws::kImportStepCount; ++s)
        for (int k = 0; k <= 4; ++k) {
            const double f = ws::importFraction({static_cast<ws::ImportStep>(s), k / 4.0});
            QVERIFY(f >= before && f <= 1.0);
            before = f;
        }
    QCOMPARE(before, 1.0);
    QVERIFY(ws::reportImport({}, ws::ImportStep::Unpack).ok());  // no observer: never stops
    const ws::ImportObserver no = [](const ws::ImportProgress&) { return false; };
    QCOMPARE(ws::reportImport(no, ws::ImportStep::Unpack).error().code, std::string(ws::kImportCancelled));
    QVERIFY(ws::reportImport(no, ws::ImportStep::Done).ok());  // too late
}

MG_QTEST_MAIN(test_archive_import_progress, TestArchiveImportProgress)
#include "test_archive_import_progress.moc"
