// MG-392 shared presentation model in the studio window: the window's model publishes the document's revision token
// and song (non-owning) after every edit, undo and redo, in legacy mode and attached to a real song workspace; five
// workspace views read the same revision and the document's own song object; Undo/Redo run through the command
// dispatcher from the menu action and from a button-style dispatch with identical results; refusals call nothing.
#include "mg_test_main.h"
#include <QAction>
#include <QTemporaryDir>
#include <QtTest>

#include "mainwindow.h"
#include "midigenesis/core/project.h"

using namespace mg;
using namespace mg::gui;
using mg::shell::CommandSource;
using mg::shell::kWorkspaces;

namespace {
MainWindow::Options opts(QTemporaryDir& d, const QString& workspace = {}) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.manifestDir = QString(MG_FIXTURE_DIR) + "/../../models/manifests";
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.workspaceDir = workspace;
    return o;
}
Composition seed() {
    Composition c;
    c.title = "Shared";
    Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    t.role = TrackRole::Lead;
    for (int i = 0; i < 4; ++i) {
        Note n;
        n.id = c.allocateId();
        n.start = i * 480;
        n.duration = 480;
        n.pitch = 60 + i;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}
Status bump(Composition& c, int by) {
    c.tracks.front().notes.front().pitch += by;
    return okStatus();
}
std::string canon(const Composition& c) { return toJson(c).dump(); }

// Five workspace views read; every one must equal the document's token and song object.
bool allRead(MainWindow& w, const std::vector<shell::PresentationModel::ViewId>& views, QString* why) {
    auto& m = w.presentation()->model();
    for (auto id : views) {
        const auto& v = m.read(id);
        if (QString::fromStdString(v.revision) != w.document()->displayToken() || v.song != &w.document()->comp()) {
            *why = QStringLiteral("view %1 read %2, document %3").arg(id).arg(QString::fromStdString(v.revision), w.document()->displayToken());
            return false;
        }
    }
    if (!m.allViewsCurrent()) {
        *why = QStringLiteral("views behind");
        return false;
    }
    return true;
}
}  // namespace

class TestShellPresentation : public QObject {
    Q_OBJECT
private slots:
    void legacyPublishesEveryChange();
    void attachedWorkspacePublishesTokens();
    void undoRedoThroughDispatcher();
};

void TestShellPresentation::legacyPublishesEveryChange() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    auto& m = w.presentation()->model();
    std::vector<shell::PresentationModel::ViewId> views;
    for (auto ws : kWorkspaces) views.push_back(m.attachView(ws, std::string(shell::workspaceId(ws))));
    QString why;
    QVERIFY2(allRead(w, views, &why), qPrintable(why));
    w.document()->setComposition(seed(), "seed");
    QVERIFY(!m.allViewsCurrent());  // published, not yet read
    QVERIFY2(allRead(w, views, &why), qPrintable(why));
    for (int i = 1; i <= 5; ++i) {
        QVERIFY(w.document()->apply("edit", [i](Composition& c) { return bump(c, i); }));
        QCOMPARE(w.presentation()->revision(), w.document()->displayToken());
        QVERIFY2(allRead(w, views, &why), qPrintable(why));
    }
    w.document()->undo();
    QCOMPARE(w.presentation()->revision(), w.document()->displayToken());
    QVERIFY2(allRead(w, views, &why), qPrintable(why));
    w.document()->redo();
    QVERIFY2(allRead(w, views, &why), qPrintable(why));
    QVERIFY(w.presentation()->revision().startsWith("legacy-"));
    // view state changes never change the revision
    const QString rev = w.presentation()->revision();
    QVERIFY(m.setWorkspace(shell::Workspace::History));
    QVERIFY(m.setLevel(shell::Level::Professional));
    QCOMPARE(w.presentation()->revision(), rev);
    QVERIFY(m.allViewsCurrent());
}

void TestShellPresentation::attachedWorkspacePublishesTokens() {
    QTemporaryDir d, ws;
    MainWindow w(opts(d, ws.path()));
    QVERIFY(w.document()->attached());
    auto& m = w.presentation()->model();
    std::vector<shell::PresentationModel::ViewId> views;
    for (auto wsId : kWorkspaces) views.push_back(m.attachView(wsId, std::string(shell::workspaceId(wsId))));
    w.document()->setComposition(seed(), "seed");
    QString why;
    QVERIFY2(allRead(w, views, &why), qPrintable(why));
    QVERIFY(w.presentation()->revision().startsWith("w1-"));
    for (int i = 1; i <= 3; ++i) {
        QVERIFY(w.document()->apply("edit", [i](Composition& c) { return bump(c, i); }));
        QVERIFY2(allRead(w, views, &why), qPrintable(why));
    }
    QVERIFY(w.presentation()->dispatch("actionUndo", CommandSource::Button));
    QVERIFY2(allRead(w, views, &why), qPrintable(why));
    QVERIFY(!m.current().readOnly);
}

void TestShellPresentation::undoRedoThroughDispatcher() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    auto& disp = w.presentation()->dispatcher();
    QVERIFY(disp.has("actionUndo") && disp.has("actionRedo"));
    // empty history: disabled, nothing happens, no message
    const std::size_t logBefore = disp.log().size();
    QVERIFY(!w.presentation()->dispatch("actionUndo", CommandSource::Button));
    QVERIFY(w.presentation()->lastRefusal().isEmpty());
    QCOMPARE(QString::fromStdString(disp.log().back().code), QString("shell.command.disabled"));
    QCOMPARE(disp.log().size(), logBefore + 1);

    w.document()->setComposition(seed(), "seed");
    QVERIFY(w.document()->apply("edit", [](Composition& c) { return bump(c, 7); }));
    const std::string edited = canon(w.document()->comp());
    // menu action path
    w.findChild<QAction*>("actionUndo")->trigger();
    const std::string viaAction = canon(w.document()->comp());
    QVERIFY(viaAction != edited);
    QCOMPARE(QString::fromStdString(disp.log().back().id), QString("actionUndo"));
    QVERIFY(disp.log().back().code.empty());
    w.findChild<QAction*>("actionRedo")->trigger();
    QCOMPARE(canon(w.document()->comp()), edited);
    // button path gives the identical song
    QVERIFY(w.presentation()->dispatch("actionUndo", CommandSource::Button));
    QCOMPARE(canon(w.document()->comp()), viaAction);
    QVERIFY(disp.log().back().source == CommandSource::Button);
    // stale: a caller that saw an older revision is refused and nothing changes
    const QString old = w.presentation()->revision();
    QVERIFY(w.presentation()->dispatch("actionRedo", CommandSource::Search));
    const std::string now = canon(w.document()->comp());
    QVERIFY(!w.presentation()->dispatch("actionUndo", CommandSource::Search, old));
    QCOMPARE(QString::fromStdString(disp.log().back().code), QString("shell.command.stale"));
    QCOMPARE(canon(w.document()->comp()), now);
    // the shortcut keys and the menu texts are unchanged
    QCOMPARE(w.findChild<QAction*>("actionUndo")->shortcut(), QKeySequence(QKeySequence::Undo));
    QCOMPARE(w.findChild<QAction*>("actionRedo")->shortcut(), QKeySequence(QKeySequence::Redo));
}

MG_QTEST_MAIN(test_shell_presentation, TestShellPresentation)
#include "test_shell_presentation.moc"
