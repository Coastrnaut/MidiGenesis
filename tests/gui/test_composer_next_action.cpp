// MG-1684 (CAP-0243 AC-2, AC-4 merged): the composer view (the Simple Compose page) shows the typed brief and one next
// action that the song state allows, with no clipped text at the 1280 x 720 minimum window. Offscreen Studio 2.0 window,
// offline creation job (the built-in generator; no provider, no network).
// Planted failure: a song emptied after it was created still offering Listen / Open in Edit / Export MIDI.
#include "mg_test_main.h"
#include <QElapsedTimer>
#include <QNetworkAccessManager>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTemporaryDir>
#include <QtTest>
#include <functional>

#include "clip_scan.h"
#include "document.h"
#include "mainwindow.h"
#include "midigenesis/core/project.h"
#include "simple_compose_page.h"
#include "studio_shell.h"

using namespace mg;
using namespace mg::gui;
using mg::shell::FlowState;

namespace {
MainWindow::Options opts(QTemporaryDir& d) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.shell = QStringLiteral("studio2");
    return o;
}
bool waitFor(const std::function<bool()>& f, int ms = 60000) {
    QElapsedTimer t;
    t.start();
    while (!f()) {
        if (t.elapsed() > ms) return false;
        QTest::qWait(10);
    }
    return true;
}
int notes(const Composition& c) {
    int n = 0;
    for (const auto& t : c.tracks) n += static_cast<int>(t.notes.size());
    return n;
}
}  // namespace

class TestComposerNextAction : public QObject {
    Q_OBJECT
private slots:
    void nextActionMatchesState();
};

void TestComposerNextAction::nextActionMatchesState() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    w.resize(1280, 720);  // the studio's minimum window (it never shrinks below its own minimum)
    QVERIFY(w.studioShell()->switchTo(shell::Workspace::Compose));
    SimpleComposePage* p = w.studioShell()->composePage();
    QVERIFY(p);
    auto* alt = p->findChild<QPushButton*>(QStringLiteral("simpleAltNext"));
    QVERIFY(alt);
    int states = 0;
    // The offered action for the state: the shown primary button equals the journey's next action, and the actions that
    // need notes are offered only when the song has notes; no clipped text on the page.
    auto checkState = [&](const char* name) {
        QTest::qWait(50);
        const auto n = p->flow().next();
        const bool songHasNotes = notes(w.document()->comp()) > 0;
        const bool nextShown = !p->nextButton()->isHidden();
        const bool needsNotes = n.id == "listen" || n.id == "edit";
        if (nextShown) QCOMPARE(p->nextButton()->text(), QString::fromStdString(n.label));
        if (n.id == "create") QVERIFY2(p->createButton()->isEnabled() && p->createButton()->isDefault(), name);
        if (n.id == "describe") QVERIFY2(!p->createButton()->isEnabled() && !nextShown, name);
        if (!songHasNotes) {
            QVERIFY2(!(nextShown && needsNotes), name);
            QVERIFY2(alt->isHidden() && p->exportButton()->isHidden(), name);
        }
        const auto clips = clipFindings(p);
        for (const auto& c : clips) qWarning("clip %s: %s", qPrintable(c.path), qPrintable(c.reason));
        QVERIFY2(clips.isEmpty(), name);
        qInfo("state %s: offers %s (song notes %d), clip findings %d of %d controls", name, n.id.c_str(), notes(w.document()->comp()),
              int(clips.size()), clipScannedCount(p));
        ++states;
    };
    QCOMPARE(p->flow().state(), FlowState::Empty);
    checkState("empty");
    const QString brief = QStringLiteral("A calm piano piece in C major for an evening walk, slow and warm, with a quiet "
                                         "middle section and a gentle return of the opening tune at the end. ")
                              .repeated(4);
    p->promptEdit()->setPlainText(brief);
    QCOMPARE(p->flow().state(), FlowState::Ready);
    checkState("ready");
    QVERIFY(p->create());
    QVERIFY(waitFor([&] { return p->flow().state() != FlowState::Creating; }));
    QCOMPARE(p->flow().state(), FlowState::Created);
    QVERIFY(notes(w.document()->comp()) > 0);
    checkState("created");
    QCOMPARE(p->nextButton()->text(), QStringLiteral("Listen"));
    QVERIFY(!alt->isHidden() && !p->exportButton()->isHidden());
    QCOMPARE(p->promptEdit()->toPlainText(), brief);  // the typed brief stays shown
    // The song is emptied (a new empty song in the same window): the actions that need notes are taken back.
    w.document()->setComposition(Composition{}, QStringLiteral("empty the song"));
    QCOMPARE(notes(w.document()->comp()), 0);
    QCOMPARE(p->flow().state(), FlowState::Ready);
    checkState("emptied after creation");
    QVERIFY(p->nextButton()->isHidden());
    QVERIFY2(p->stateLabel()->text().contains(QStringLiteral("Ready to create")), qPrintable(p->stateLabel()->text()));
    QCOMPARE(p->promptEdit()->toPlainText(), brief);
    // Undo brings notes back; the page does not invent a created state it did not see.
    w.document()->undo();
    QVERIFY(notes(w.document()->comp()) > 0);
    QCOMPARE(p->flow().state(), FlowState::Ready);
    checkState("notes back after undo");
    // Created again, listened, then emptied with the brief cleared: back to the empty state.
    QVERIFY(p->create());
    QVERIFY(waitFor([&] { return p->flow().state() != FlowState::Creating; }));
    QCOMPARE(p->flow().state(), FlowState::Created);
    QTest::mouseClick(p->nextButton(), Qt::LeftButton);  // Listen (without an audio device the song still plays, unheard)
    QCOMPARE(p->flow().state(), FlowState::Listened);
    QCOMPARE(QString::fromStdString(p->flow().next().id), QStringLiteral("edit"));
    checkState("after listen");
    p->promptEdit()->clear();
    w.document()->setComposition(Composition{}, QStringLiteral("empty the song"));
    QCOMPARE(p->flow().state(), FlowState::Empty);
    checkState("emptied, no brief");
    QVERIFY(w.findChildren<QNetworkAccessManager*>().isEmpty());
    qInfo("composer next action: %d states checked at %dx%d, each action allowed by the song, 0 clip findings (offline)", states,
          w.width(), w.height());
}

MG_QTEST_MAIN(test_composer_next_action, TestComposerNextAction)
#include "test_composer_next_action.moc"
