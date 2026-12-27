// MG-389 storage and cleanup in the studio on real temporary workspaces (SQLite): the dialog reports what the history
// stores and the budget level; applying a budget changes the level shown and removes nothing (thresholds are exercised
// exactly in the core check); the budget survives
// reopening; an eligible candidate is previewed and removed (exactly the previewed bytes, SQLite foreign keys and the
// integrity report clean, the graph check clean, every other version still loads after reopening); an ineligible
// candidate cannot be checked; the window's Storage and cleanup command exists with an access key. No provider here.
#include "mg_test_main.h"
#include <QAction>
#include <QApplication>
#include <QLabel>
#include <QList>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QSpinBox>
#include <QStringList>
#include <QTemporaryDir>
#include <QTimer>
#include <QtTest>

#include "document.h"
#include "mainwindow.h"
#include "storage_dialog.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/selective_merge.h"
#include "midigenesis/workspace/workbench_bridge.h"

using namespace mg;
using namespace mg::gui;

namespace {
Composition seed() {
    Composition c;
    c.title = "Storage";
    Track t;
    t.id = c.allocateId();
    t.name = "Bass";
    for (int i = 0; i < 8; ++i) {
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
MainWindow::Options opts(QTemporaryDir& d) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    return o;
}
ws::SavedCandidate saveOne(StudioDocument& doc, int note) {
    auto& svc = *doc.workspaceService();
    auto head = svc.snapshot("main").value();
    Composition c = head.envelope.score;
    c.tracks[0].notes[static_cast<std::size_t>(note)].pitch += 7;
    return ws::saveCandidate(svc, head, "candidate/bass", ws::envelopeFromScore(c).value(), "bass", "idea", "", std::nullopt).value();
}
QListWidgetItem* row(QListWidget* list, const QString& revision) {
    for (int i = 0; i < list->count(); ++i)
        if (list->item(i)->data(Qt::UserRole).toString() == revision) return list->item(i);
    return nullptr;
}
}  // namespace

class TestStudioStorage : public QObject {
    Q_OBJECT
private slots:
    void reportBudgetAndCleanup();
    void leftOverChangesAskAgain();
    void windowCommand();
};

void TestStudioStorage::reportBudgetAndCleanup() {
    QTemporaryDir dir;
    const QString wsDir = dir.filePath("ws");
    QString removable, named;
    std::vector<QString> keptVersions;
    {
        StudioDocument doc;
        QVERIFY(doc.attachWorkspace(wsDir).ok());
        doc.setComposition(seed(), "seed");
        removable = QString::fromStdString(saveOne(doc, 1).revision.str());
        named = QString::fromStdString(saveOne(doc, 2).revision.str());
        QVERIFY(doc.workspaceService()->nameVersion(named.toStdString(), "Keep me", ws::Actor::user()).ok());
        QVERIFY(doc.apply("later", [](Composition& c) { c.tracks[0].notes[5].pitch += 1; return okStatus(); }));  // newest is main's
        StorageDialog dlg(&doc);
        for (auto* w : dlg.findChildren<QWidget*>())
            if ((qobject_cast<QSpinBox*>(w) || qobject_cast<QListWidget*>(w)) && !w->objectName().startsWith("qt_"))
                QVERIFY2(!w->accessibleName().isEmpty(), qPrintable(w->objectName()));
        QVERIFY(dlg.reportLabel()->text().contains("versions"));
        QVERIFY(dlg.levelLabel()->text().contains("within budget"));
        const auto statsBefore = doc.workspaceService()->store().read().value()->blobs().stats();
        dlg.budgetMiB()->setValue(1);
        dlg.warnPercent()->setValue(1);
        QVERIFY(dlg.applyBudget());
        QVERIFY2(dlg.levelLabel()->text().contains("1.0 MiB"), qPrintable(dlg.levelLabel()->text()));  // level shown against the new budget
        QCOMPARE(doc.workspaceService()->store().read().value()->blobs().stats().blobs, statsBefore.blobs);  // warning only
        auto* namedRow = row(dlg.candidateList(), named);
        QVERIFY(namedRow && !(namedRow->flags() & Qt::ItemIsUserCheckable));
        QVERIFY(namedRow->text().contains("version name"));
        dlg.setChecked(removable, true);
        QVERIFY2(dlg.preview(), qPrintable(dlg.statusText()));
        const auto freed = dlg.plan()->freedBytes;
        QVERIFY(freed > 0);
        QVERIFY2(dlg.removeNow(false), qPrintable(dlg.statusText()));
        const auto statsAfter = doc.workspaceService()->store().read().value()->blobs().stats();
        QCOMPARE(static_cast<std::uint64_t>(statsBefore.bytes - statsAfter.bytes), freed);
        QVERIFY(row(dlg.candidateList(), removable) == nullptr);
        auto problems = doc.workspaceService()->store().integrityProblems();
        QVERIFY(problems.ok() && problems->empty());
        QVERIFY(doc.workspaceService()->verifyGraph(true).take().ok());
        auto graph = doc.workspaceService()->graph();
        for (const auto& r : graph.value().records()) keptVersions.push_back(QString::fromStdString(r.id.str()));
        QVERIFY(doc.shutdown().ok());
    }
    StudioDocument again;
    QVERIFY(again.attachWorkspace(wsDir).ok());
    for (const auto& id : keptVersions) QVERIFY(again.workspaceService()->snapshotAt(id.toStdString()).ok());
    QVERIFY(!again.workspaceService()->snapshotAt(removable.toStdString()).ok());
    QVERIFY(again.workspaceService()->verifyGraph(true).take().ok());
    StorageDialog dlg(&again);
    QCOMPARE(dlg.budgetMiB()->value(), 1);  // the budget survives reopening
}

// MG-4263 (FR-013): a draft of which only one track was merged: its row names what is left over; Preview names it too; Remove
// asks the usual question and then its own, and No to that one keeps the draft. [planted: one yes for everything: the draft
// and its only copy of that change are gone]
void TestStudioStorage::leftOverChangesAskAgain() {
    QTemporaryDir dir;
    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(dir.filePath("ws")).ok());
    doc.setComposition(seed(), "seed");
    auto& svc = *doc.workspaceService();
    const auto head = svc.snapshot("main").value();
    Composition c = head.envelope.score;
    c.tracks[0].notes[1].pitch += 7;  // bar 1: merged below
    c.tracks[0].notes[6].pitch += 7;  // bar 2: left over
    const auto saved = ws::saveCandidate(svc, head, "candidate/bass", ws::envelopeFromScore(c).value(), "bass", "idea", "", std::nullopt).value();
    const QString draft = QString::fromStdString(saved.revision.str());
    ws::MergeScope first;
    first.begin = 0;
    first.end = 1920;
    const auto staged = ws::stageMerge(svc, "main", saved.revision.str(), first);
    QVERIFY(staged.ok() && staged->partial());
    auto person = ws::DocumentBridge::attach(svc, "main");
    QVERIFY(person.ok() && ws::commitMerge(person.value(), staged.value(), "bar 1").ok());
    StorageDialog dlg(&doc);
    auto* kept = row(dlg.candidateList(), draft);
    QVERIFY(kept);
    QVERIFY2(kept->text().contains("only a part of it was merged") && kept->text().contains("not in main: track") && kept->text().contains("(Bass) bar 2, 1 change"),
             qPrintable(kept->text()));
    dlg.setChecked(draft, true);
    QVERIFY2(dlg.preview(), qPrintable(dlg.statusText()));
    QVERIFY2(dlg.statusText().contains("(Bass) bar 2, 1 change"), qPrintable(dlg.statusText()));
    // The answers to the two questions: Yes, then No (kept), then Yes and Yes (removed).
    QStringList asked;
    QList<QMessageBox::StandardButton> answers;
    QTimer clicker;
    clicker.setInterval(20);
    QObject::connect(&clicker, &QTimer::timeout, &dlg, [&asked, &answers] {
        auto* box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
        if (!box) return;
        asked << box->text();
        if (answers.isEmpty()) box->reject();  // a question too many: the count below fails
        else box->button(answers.takeFirst())->click();
    });
    clicker.start();
    const auto removeWith = [&dlg, &answers](QMessageBox::StandardButton second) {
        answers = {QMessageBox::Yes, second};
        return dlg.removeNow();
    };
    QVERIFY(!removeWith(QMessageBox::No));
    QCOMPARE(asked.size(), 2);
    QVERIFY2(asked[1].contains("(Bass) bar 2, 1 change") && !asked[0].contains("(Bass)"), qPrintable(asked[1]));
    QVERIFY(svc.snapshotAt(saved.revision.str()).ok());
    QVERIFY2(!dlg.removeNow(false), qPrintable(dlg.statusText()));  // without a question there is no yes
    QVERIFY(svc.snapshotAt(saved.revision.str()).ok());
    QVERIFY(removeWith(QMessageBox::Yes));
    QCOMPARE(asked.size(), 4);
    QVERIFY(!svc.snapshotAt(saved.revision.str()).ok());
}

void TestStudioStorage::windowCommand() {
    QTemporaryDir dir;
    auto o = opts(dir);
    o.workspaceDir = dir.filePath("win.mgworkspace");
    MainWindow w(o);
    auto* a = w.findChild<QAction*>("actionStorageCleanup");
    QVERIFY(a);
    QVERIFY(a->text().contains('&'));
}

MG_QTEST_MAIN(test_studio_storage, TestStudioStorage)
#include "test_studio_storage.moc"
