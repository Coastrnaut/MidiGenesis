// MG-3813 (CAP-0614, backlog.cap_0614.ac02_show_storage_use_large_history): on a real temporary song folder (SQLite) with
// 1,005 edits, Storage and cleanup lists every kind of stored content in musician words, largest first, with sizes that
// add up to the stored total, the five versions that added the most, the song file and the backups; showing it changes
// nothing. A statement that is visible before any choice, the preview result and the button say that a removal is
// permanent, nothing in the window offers to undo it, and Undo does not bring a removed candidate back. No provider here.
#include "mg_test_main.h"
#include <QAbstractButton>
#include <QElapsedTimer>
#include <QFile>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QTemporaryDir>
#include <QtTest>

#include "document.h"
#include "midigenesis/workspace/backup.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/workbench_bridge.h"
#include "storage_dialog.h"

using namespace mg;
using namespace mg::gui;

namespace {
Composition seed() {
    Composition c;
    c.title = "Long";
    Track t;
    t.id = c.allocateId();
    t.name = "Bass";
    for (int i = 0; i < 4; ++i) {
        Note n;
        n.id = c.allocateId();
        n.start = i * 480;
        n.duration = 240;
        n.pitch = 40 + i;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}
ws::StorageReport measured(StudioDocument& doc) {
    auto rd = doc.workspaceService()->store().read();
    return ws::measureStorage(*rd.value()).value();
}
QStringList lines(const QListWidget* list) {
    QStringList out;
    for (int i = 0; i < list->count(); ++i) out << list->item(i)->text();
    return out;
}
bool saysPermanent(const QString& s) { return s.contains("permanent") || s.contains("cannot be undone"); }
}  // namespace

class TestStorageUse : public QObject {
    Q_OBJECT
private slots:
    void largeHistory();
    void rankingRules();
    void newSongAndUnreadableBackup();
};

void TestStorageUse::largeHistory() {
    QTemporaryDir dir;
    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(dir.filePath("ws")).ok());
    doc.setComposition(seed(), "seed");
    for (int i = 0; i < 1005; ++i)
        QVERIFY(doc.apply(QStringLiteral("edit %1").arg(i), [i](Composition& c) {
            c.tracks[0].notes[static_cast<std::size_t>(i % 4)].velocity = 20 + (i % 100);
            return okStatus();
        }));
    auto& svc = *doc.workspaceService();
    auto head = svc.snapshot("main").value();
    Composition other = head.envelope.score;
    other.tracks[0].notes[1].pitch += 7;
    const auto saved = ws::saveCandidate(svc, head, "candidate/bass", ws::envelopeFromScore(other).value(), "bass", "idea", "", std::nullopt).value();
    QVERIFY(doc.apply("later", [](Composition& c) { c.tracks[0].notes[2].pitch += 1; return okStatus(); }));
    QVERIFY(doc.backupNow(ws::BackupReason::Manual, QString()).ok());

    const auto before = measured(doc);
    QVERIFY(before.versions > 1005);
    QElapsedTimer t;
    t.start();
    StorageDialog dlg(&doc);
    const auto openMs = t.elapsed();
    qInfo("opened on %llu versions in %lld ms", static_cast<unsigned long long>(before.versions), static_cast<long long>(openMs));
    QVERIFY2(openMs < 5000, qPrintable(QString::number(openMs)));  // SC-003

    // US1: every kind, largest first, adding up to the total.
    const auto consumers = ws::storageConsumers(before);
    QCOMPARE(consumers.size(), before.kinds.size());
    std::uint64_t sum = 0;
    for (std::size_t i = 0; i < consumers.size(); ++i) {
        sum += consumers[i].bytes;
        if (i) QVERIFY(consumers[i].bytes <= consumers[i - 1].bytes);
    }
    QCOMPARE(sum, before.totalBytes);  // SC-001
    const QStringList shown = lines(dlg.useList());
    QVERIFY2(shown.size() == static_cast<int>(consumers.size()) + 5 + 2, qPrintable(shown.join("\n")));
    for (std::size_t i = 0; i < consumers.size(); ++i) {
        const QString& line = shown[static_cast<int>(i)];
        QVERIFY2(line.startsWith(QString::fromStdString(consumers[i].text) + ": "), qPrintable(line));
        QVERIFY2(line.contains(QRegularExpression("\\(\\d+\\.\\d%\\)")), qPrintable(line));
        QVERIFY2(line.endsWith(QStringLiteral(", %1 items").arg(consumers[i].count)), qPrintable(line));
    }
    QVERIFY(shown.join("\n").contains("Notes and tracks"));
    const auto top = ws::largestVersions(before, 5);
    QCOMPARE(top.size(), std::size_t{5});
    for (int i = 0; i < 5; ++i)
        QVERIFY(shown[static_cast<int>(consumers.size()) + i].startsWith(QStringLiteral("Version %1 added ").arg(top[static_cast<std::size_t>(i)].sequence)));
    const QString file = shown[shown.size() - 2], backups = shown.back();
    QVERIFY2(file.startsWith("Song file on disk: ") && !file.endsWith(": 0 bytes"), qPrintable(file));
    QVERIFY2(backups.startsWith("Backups on disk: ") && backups.endsWith(" in 1 backup(s)"), qPrintable(backups));
    const auto after = measured(doc);
    QCOMPARE(after.totalBytes, before.totalBytes);  // SC-004
    QCOMPARE(after.totalBlobs, before.totalBlobs);
    QCOMPARE(after.versions, before.versions);

    // US2: permanent, said before any choice, in the preview and on the button; no undo is offered.
    auto* statement = dlg.findChild<QLabel*>("storagePermanent");
    QVERIFY(statement && statement->isVisibleTo(&dlg));
    QVERIFY(saysPermanent(statement->text()) && statement->text().contains("Undo") && statement->text().contains("Restore version"));
    QCOMPARE(statement->focusPolicy(), Qt::TabFocus);  // FR-007
    QVERIFY(!dlg.useList()->accessibleName().isEmpty() && (dlg.useList()->focusPolicy() & Qt::TabFocus));
    auto* remove = dlg.findChild<QPushButton*>("storageRemove");
    QVERIFY(remove && saysPermanent(remove->text()) && !remove->isEnabled());
    const QString id = QString::fromStdString(saved.revision.str());
    dlg.setChecked(id, true);
    QVERIFY2(dlg.preview(), qPrintable(dlg.statusText()));
    QVERIFY2(saysPermanent(dlg.statusText()), qPrintable(dlg.statusText()));
    QVERIFY2(dlg.removeNow(false), qPrintable(dlg.statusText()));
    QVERIFY2(saysPermanent(dlg.statusText()), qPrintable(dlg.statusText()));
    for (const auto* b : dlg.findChildren<QAbstractButton*>())
        QVERIFY2(!b->text().remove('&').contains("undo", Qt::CaseInsensitive), qPrintable(b->text()));
    QVERIFY(doc.canUndo());
    doc.undo();
    QVERIFY(!svc.snapshotAt(id.toStdString()).ok());  // Undo changed the song, not the removal
    QVERIFY(dlg.refresh());
    for (const auto& l : lines(dlg.candidateList())) QVERIFY(!l.contains(id.left(16)));
    QVERIFY(doc.shutdown().ok());
}

void TestStorageUse::rankingRules() {
    ws::StorageReport r;
    r.kinds["plan"] = {2, 10};
    r.kinds["score"] = {1, 30};
    r.kinds["locks"] = {3, 10};
    r.kinds["unknown"] = {1, 5};
    const auto c = ws::storageConsumers(r);
    QCOMPARE(c.size(), std::size_t{4});
    QCOMPARE(c[0].text, std::string("Notes and tracks"));
    QCOMPARE(c[1].kind, std::string("locks"));  // equal sizes: by kind name
    QCOMPARE(c[2].kind, std::string("plan"));
    QCOMPARE(c[3].text, std::string("Other content"));
    r.growth = {{1, {}, 5}, {2, {}, 0}, {3, {}, 9}, {4, {}, 5}};
    const auto v = ws::largestVersions(r, 5);
    QCOMPARE(v.size(), std::size_t{3});  // a version that added nothing is not named
    QCOMPARE(v[0].sequence, std::uint64_t{3});
    QCOMPARE(v[1].sequence, std::uint64_t{4});  // equal sizes: the newer first
    QCOMPARE(ws::largestVersions(r, 1).size(), std::size_t{1});
}

void TestStorageUse::newSongAndUnreadableBackup() {
    QTemporaryDir dir;
    const QString folder = dir.filePath("ws");
    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(folder).ok());
    {
        StorageDialog dlg(&doc);
        QVERIFY(dlg.useList()->count() >= 3);
        QCOMPARE(lines(dlg.useList()).back(), QStringLiteral("Backups: none"));
    }
    auto made = doc.backupNow(ws::BackupReason::Manual, QString());
    QVERIFY(made.ok());
    QFile manifest(QString::fromStdString(made.value().directory) + "/" + ws::kBackupManifestFile);
    QVERIFY(manifest.open(QIODevice::WriteOnly | QIODevice::Truncate));
    manifest.write("damaged");
    manifest.close();
    StorageDialog dlg(&doc);
    QVERIFY2(lines(dlg.useList()).back().endsWith("in 1 backup(s); 1 cannot be read"), qPrintable(lines(dlg.useList()).back()));
    QVERIFY(doc.shutdown().ok());
}

MG_QTEST_MAIN(test_storage_use, TestStorageUse)
#include "test_storage_use.moc"
