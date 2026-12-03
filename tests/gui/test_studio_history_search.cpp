// MG-387 history search in the studio on real temporary workspaces (SQLite): the dialog filters by author, instrument,
// section and branch, searching writes nothing (same version count and head), results after closing and reopening the
// workspace are identical (same order), invalid filters are reported without results, and the window's Search history
// command (Ctrl+Alt+H) is reachable from the Edit menu with accessible names on every control. No provider exists here.
#include "mg_test_main.h"
#include <QAction>
#include <QComboBox>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QTemporaryDir>
#include <QtTest>

#include "document.h"
#include "history_search_dialog.h"
#include "mainwindow.h"
#include "midigenesis/workspace/document_bridge.h"

using namespace mg;
using namespace mg::gui;

namespace {
Composition seed() {
    Composition c;
    c.title = "Search";
    const char* names[] = {"Lead", "Pad"};
    const int programs[] = {0, 88};
    for (int k = 0; k < 2; ++k) {
        Track t;
        t.id = c.allocateId();
        t.name = names[k];
        t.program = programs[k];
        t.channel = k;
        for (int i = 0; i < 4; ++i) {
            Note n;
            n.id = c.allocateId();
            n.start = i * 1920 * 4;  // bars 0, 4, 8, 12
            n.duration = 240;
            n.pitch = 60 + i + k * 12;
            t.notes.push_back(n);
        }
        c.tracks.push_back(t);
    }
    Section verse;
    verse.label = "Verse";
    verse.type = "verse";
    verse.startBar = 0;
    verse.bars = 8;
    Section chorus = verse;
    chorus.label = "Chorus";
    chorus.type = "chorus";
    chorus.startBar = 8;
    c.sections = {verse, chorus};
    return c;
}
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
QStringList revisions(const QListWidget* list) {
    QStringList out;
    for (int i = 0; i < list->count(); ++i) out << list->item(i)->data(Qt::UserRole).toString();
    return out;
}
}  // namespace

class TestStudioHistorySearch : public QObject {
    Q_OBJECT
private slots:
    void filtersAndReopen();
    void windowCommand();
};

void TestStudioHistorySearch::filtersAndReopen() {
    QTemporaryDir dir;
    const QString wsDir = dir.filePath("ws");
    QStringList padChorus;
    QStringList all;
    {
        StudioDocument doc;
        QVERIFY(doc.attachWorkspace(wsDir).ok());
        doc.setComposition(seed(), "seed");
        const QString seedRev = QString::fromStdString(doc.bridge()->head().revision.id.str());  // touches every track
        // Lead in the verse (bar 0), Pad in the chorus (bar 8), Lead in the chorus (bar 12).
        QVERIFY(doc.apply("lead verse", [](Composition& c) { c.tracks[0].notes[0].pitch += 2; return okStatus(); }));
        QVERIFY(doc.apply("pad chorus", [](Composition& c) { c.tracks[1].notes[2].pitch += 2; return okStatus(); }));
        padChorus << QString::fromStdString(doc.bridge()->head().revision.id.str()) << seedRev;  // newest first
        QVERIFY(doc.apply("lead chorus", [](Composition& c) { c.tracks[0].notes[3].pitch += 2; return okStatus(); }));
        const auto before = doc.workspaceService()->store().read().value()->maxSequence().value();
        const QString head = QString::fromStdString(doc.bridge()->head().token.str());

        HistorySearchDialog dlg(&doc);
        for (auto* w : dlg.findChildren<QWidget*>())
            if ((qobject_cast<QLineEdit*>(w) || qobject_cast<QComboBox*>(w) || qobject_cast<QListWidget*>(w)) &&
                !w->objectName().startsWith("qt_"))  // Qt's own inner editors of spin and date boxes
                QVERIFY2(!w->accessibleName().isEmpty(), qPrintable(w->objectName()));
        QVERIFY(dlg.searchButton()->isDefault());
        QVERIFY(dlg.search());
        all = revisions(dlg.results());
        QVERIFY(all.size() >= 4);
        dlg.instrumentEdit()->setText("pad");
        dlg.sectionEdit()->setText("chorus");
        dlg.authorBox()->setCurrentIndex(1);  // you
        QVERIFY(dlg.search());
        QCOMPARE(revisions(dlg.results()), padChorus);
        QCOMPARE(dlg.selectedRevision(), padChorus.front());
        dlg.instrumentEdit()->setText("program:88");
        QVERIFY(dlg.search());
        QCOMPARE(revisions(dlg.results()), padChorus);
        dlg.instrumentEdit()->setText("program:300");
        QVERIFY(!dlg.search());
        QVERIFY(dlg.statusText().contains("ws.search.query"));
        QCOMPARE(dlg.results()->count(), 0);
        dlg.instrumentEdit()->clear();
        dlg.sectionEdit()->clear();
        dlg.authorBox()->setCurrentIndex(2);  // any agent: none in this history
        QVERIFY(dlg.search());
        QCOMPARE(dlg.results()->count(), 0);
        // Searching wrote nothing.
        QCOMPARE(doc.workspaceService()->store().read().value()->maxSequence().value(), before);
        QCOMPARE(QString::fromStdString(doc.bridge()->head().token.str()), head);
        QVERIFY(doc.shutdown().ok());
    }
    StudioDocument again;
    QVERIFY(again.attachWorkspace(wsDir).ok());
    HistorySearchDialog dlg(&again);
    QVERIFY(dlg.search());
    QCOMPARE(revisions(dlg.results()), all);  // identical order after reopening
    dlg.instrumentEdit()->setText("Pad");
    dlg.sectionEdit()->setText("bar:8");
    QVERIFY(dlg.search());
    QVERIFY(revisions(dlg.results()).contains(padChorus.front()));
}

void TestStudioHistorySearch::windowCommand() {
    QTemporaryDir dir;
    auto o = opts(dir);
    o.workspaceDir = dir.filePath("win.mgworkspace");
    MainWindow w(o);
    auto* search = w.findChild<QAction*>("actionSearchHistory");
    QVERIFY(search);
    QVERIFY(search->text().contains('&'));
    QCOMPARE(search->shortcut(), QKeySequence(Qt::CTRL | Qt::ALT | Qt::Key_H));
}

MG_QTEST_MAIN(test_studio_history_search, TestStudioHistorySearch)
#include "test_studio_history_search.moc"
