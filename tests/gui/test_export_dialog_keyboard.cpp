// MG-1522 (backlog.cap_0173.ac01_export_dialog_keyboard_only, CAP-0173 AC-1): the studio's guided export dialog can be
// completed with the keyboard alone and every control has a spoken name. A Tab walk must reach the 14 focus stops and
// come back; typing the folder and pressing Alt+E must write <folder>/<name>/<name>.mid; the studio's naming scan
// (namingDefects, MG-529) must find nothing. Planted contrasts on the open dialog: a check box with its text and name
// cleared is reported by the scan, and Browse taken out of the Tab order is reported as unreachable. Offscreen, no audio
// device, no provider.
#include "mg_test_main.h"
#include <QAbstractButton>
#include <QApplication>
#include <QCheckBox>
#include <QDir>
#include <QFile>
#include <QKeySequence>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QTemporaryDir>
#include <QWindow>
#include <QtTest>

#include "accessible_naming.h"
#include "export_assistant_dialog.h"
#include "mainwindow.h"

using namespace mg;
using namespace mg::gui;

namespace {
MainWindow::Options opts(QTemporaryDir& d) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.midiInputPortFactory = [] { return std::unique_ptr<qt::MidiInputPort>(new qt::MockMidiInputPort()); };
    o.midiOutputPortFactory = [] { return std::unique_ptr<qt::MidiOutputPort>(new qt::MockMidiOutputPort()); };
    return o;
}
Composition song() {
    Composition c;
    c.title = "Keyboard";
    c.timeMap.setTempo(0, 120);
    const char* names[] = {"Keys", "Bass"};
    for (int i = 0; i < 2; ++i) {
        Track t;
        t.id = c.allocateId();
        t.name = names[i];
        t.channel = i;
        t.role = TrackRole::Piano;
        for (int n = 0; n < 8; ++n) t.notes.push_back({c.allocateId(), Tick(n) * 480, 300, 48 + 12 * i + n, 90});
        c.tracks.push_back(t);
    }
    Section s;  // sections, so the section-clips box is enabled and is a focus stop
    s.label = "verse";
    s.type = "verse";
    s.startBar = 0;
    s.bars = 1;
    c.sections = {s};
    return c;
}
QString stopName(QWidget* w) {
    if (!w) return "<none>";
    if (!w->objectName().isEmpty()) return w->objectName();
    if (auto* b = qobject_cast<QAbstractButton*>(w)) return b->text().remove('&');
    return w->metaObject()->className();
}
const QStringList& stops() {
    static const QStringList s{"exportSongMidi",   "exportTrackMidi", "exportStemMetadata", "exportAudioPreviews", "exportNoProgramChanges",
                               "exportExcludeMuted", "exportSectionClips", "exportFolder",   "exportBrowse",        "exportName",
                               "exportPlan",       "exportLossPreview", "exportRun",       "Close"};
    return s;
}
// Tabs from `start` until focus comes back to it (at most 40 steps). Returns the stops not reached, as
// "unreachable: <name>", or "no cycle" when focus never came back.
QStringList tabWalk(QWidget* start) {
    start->setFocus(Qt::TabFocusReason);
    QStringList seen{stopName(QApplication::focusWidget())};
    bool cycled = false;
    for (int i = 0; i < 40; ++i) {
        QTest::keyClick(QApplication::focusWidget(), Qt::Key_Tab);
        if (QApplication::focusWidget() == start) {
            cycled = true;
            break;
        }
        seen << stopName(QApplication::focusWidget());
    }
    QStringList problems;
    if (!cycled) problems << "no cycle";
    for (const QString& s : stops())
        if (!seen.contains(s)) problems << "unreachable: " + s;
    return problems;
}
}  // namespace

class TestExportDialogKeyboard : public QObject {
    Q_OBJECT
private slots:
    void keyboardOnlyExport() {  // US1, FR-001, FR-002, SC-001, SC-002
        QTemporaryDir d, out;
        MainWindow w(opts(d));
        w.document()->setComposition(song(), "test");
        auto* dlg = w.exportAssistant();
        dlg->prepare();
        dlg->show();
        dlg->activateWindow();
        QVERIFY(QTest::qWaitForWindowActive(dlg));
        // Type the folder (keys only); Export is enabled once a folder is given, so the walk follows.
        auto* folder = dlg->findChild<QLineEdit*>("exportFolder");
        folder->setFocus(Qt::TabFocusReason);
        QTest::keyClick(folder, Qt::Key_A, Qt::ControlModifier);
        QTest::keyClicks(folder, QDir::toNativeSeparators(out.path()));
        QCOMPARE(QDir::fromNativeSeparators(folder->text()), QDir::fromNativeSeparators(out.path()));
        const QStringList problems = tabWalk(dlg->findChild<QCheckBox*>("exportSongMidi"));
        QVERIFY2(problems.isEmpty(), qPrintable(problems.join("; ")));
        // Press Alt+E (the Export button's mnemonic); macOS has no mnemonics, so there Export is reached with Tab and Space.
        const QString name = dlg->findChild<QLineEdit*>("exportName")->text();
        QCOMPARE(name, QString("Keyboard"));
        QVERIFY2(QApplication::activeWindow() == dlg, qPrintable(stopName(QApplication::activeWindow())));
        auto* run = dlg->findChild<QPushButton*>("exportRun");
        QVERIFY(run);
#ifdef Q_OS_MACOS
        // Qt turns mnemonics off on macOS (Alt+E presses nothing there, the Mac's batch P run): Tab to Export, then Space.
        for (int i = 0; i < 20 && QApplication::focusWidget() != run; ++i) QTest::keyClick(QApplication::focusWidget(), Qt::Key_Tab);
        QCOMPARE(QApplication::focusWidget(), static_cast<QWidget*>(run));
        QTest::keyClick(run, Qt::Key_Space);
#else
        QVERIFY2(!QKeySequence::mnemonic(run->text()).isEmpty(), "the Export button has no mnemonic on this platform");
        // Sent to the dialog's window, as the keyboard does, so the shortcut map handles the mnemonic.
        QTest::keyClick(dlg->windowHandle(), Qt::Key_E, Qt::AltModifier);
#endif
        (void)QTest::qWaitFor([&] { return QFile::exists(out.filePath(name + "/" + name + ".mid")); }, 5000);
        QVERIFY2(QFile::exists(out.filePath(name + "/" + name + ".mid")), qPrintable(dlg->planText()));
        QVERIFY2(dlg->findChild<QLabel*>("exportStatus")->text().startsWith("Exported "), qPrintable(dlg->planText()));
    }

    void everyControlNamedAndPlantedContrasts() {  // US2, FR-003, FR-004, SC-003
        QTemporaryDir d, out;
        MainWindow w(opts(d));
        w.document()->setComposition(song(), "test");
        auto* dlg = w.exportAssistant();
        dlg->setFolder(out.path());
        dlg->prepare();
        dlg->show();
        dlg->activateWindow();
        QVERIFY(QTest::qWaitForWindowActive(dlg));
        QStringList defects;
        for (const auto& n : namingDefects(dlg)) defects << n.rule + " " + n.path + " '" + n.name + "' " + n.detail;
        QVERIFY2(defects.isEmpty(), qPrintable(defects.join("\n")));
        // Planted contrast 1: a check box without text or name is reported, naming it.
        auto* muted = dlg->findChild<QCheckBox*>("exportExcludeMuted");
        const QString text = muted->text();
        muted->setText(QString());
        muted->setAccessibleName(QString());
        bool named = false;
        for (const auto& n : namingDefects(dlg)) named = named || n.path.contains("exportExcludeMuted");
        QVERIFY2(named, "the scan missed a check box without a name");
        muted->setText(text);
        // Planted contrast 2: Browse out of the Tab order is reported as unreachable.
        dlg->findChild<QPushButton*>("exportBrowse")->setFocusPolicy(Qt::NoFocus);
        const QStringList problems = tabWalk(dlg->findChild<QCheckBox*>("exportSongMidi"));
        QVERIFY2(problems.contains("unreachable: exportBrowse"), qPrintable(problems.join("; ")));
    }
};

MG_QTEST_MAIN(test_export_dialog_keyboard, TestExportDialogKeyboard)
#include "test_export_dialog_keyboard.moc"
