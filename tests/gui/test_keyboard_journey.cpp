// MG-568 accessibility usability test (automated part): the MG-315 W7 keyboard-only journey in both studio shells
// (classic window, Studio 2.0 shell), with key events only.
// - Steps KJ-01..KJ-21 (catalogue in docs/round3/evaluation/keyboard-journey.md): first song, editor, track list and
//   active track, piano-roll note cursor and active-track switch, play and stop, save, composer workbench (plan load,
//   generate, select, compare, audition), reject, keyboard reference (open, search, close with focus returned).
// - Every step is a soft check: it is recorded as passed or failed with what was observed and the journey goes on; a
//   step whose prerequisite failed is recorded as failed "blocked by KJ-nn".
// - An application-wide filter counts pointer input (mouse, wheel, tablet, touch); the count must be 0.
// - Keys go to the focus widget only (or the active modal dialog). Commands without a key are run through the command
//   palette (Ctrl+K, type, Enter). The save dialog is replaced by an injected path provider (production command).
// - Verdict: the failed steps of each shell must equal the open rows of the document's failure register for that
//   shell: an unregistered failure fails the test, and so does an open row whose step now passes (stale register).
// - With MG_KEYBOARD_JOURNEY_REPORT set, the step report is written there as JSON (contract in the MG-568 spec).
// Automated evidence about the software on the offscreen platform only: not a Narrator, owner or human observation.
#include "mg_test_main.h"
#include <QAbstractButton>
#include <QApplication>
#include <QDialog>
#include <QDockWidget>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QNetworkAccessManager>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QRegularExpression>
#include <QSignalSpy>
#include <QTabBar>
#include <QTabWidget>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QTimer>
#include <QWindow>
#include <QtTest>

#include <functional>

#include "command_palette.h"
#include "composer_workbench.h"
#include "editors.h"
#include "focus_traversal.h"
#include "mainwindow.h"
#include "midigenesis/shell/switcher.h"
#include "pianoroll_accessible.h"
#include "pianoroll_raster.h"
#include "shortcut_help.h"
#include "simple_compose_page.h"
#include "studio_shell.h"

using namespace mg;
using namespace mg::gui;

namespace {

MainWindow::Options opts(QTemporaryDir& d, const QString& shell) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.manifestDir = QString(MG_FIXTURE_DIR) + "/../../models/manifests";
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.shell = shell;
    return o;
}

int noteCount(const Composition& c) {
    int n = 0;
    for (const auto& t : c.tracks) n += static_cast<int>(t.notes.size());
    return n;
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

class PointerCounter : public QObject {
public:
    int count = 0;
    bool eventFilter(QObject* o, QEvent* e) override {
        switch (e->type()) {
            case QEvent::MouseButtonPress:
            case QEvent::MouseButtonRelease:
            case QEvent::MouseButtonDblClick:
            case QEvent::Wheel:
            case QEvent::TabletPress:
            case QEvent::TabletRelease:
            case QEvent::TouchBegin:
            case QEvent::TouchEnd:
            case QEvent::NonClientAreaMouseButtonPress:
                ++count;
                break;
            default:
                break;
        }
        return QObject::eventFilter(o, e);
    }
};

QWidget* focus() { return QApplication::focusWidget(); }
QWidget* keyTarget() {
    if (QWidget* f = focus()) return f;
    if (QWidget* m = QApplication::activeModalWidget()) return m;
    return QApplication::activeWindow();
}
void key(Qt::Key k, Qt::KeyboardModifiers m = Qt::NoModifier) {
    if (QWidget* t = keyTarget()) QTest::keyClick(t, k, m);
}
void type(const QString& text) {
    if (QWidget* t = keyTarget()) QTest::keyClicks(t, text);
}
QString focusName() {
    QWidget* f = focus();
    QWidget* aw = QApplication::activeWindow();
    const QString win = aw ? (aw->objectName().isEmpty() ? QString::fromLatin1(aw->metaObject()->className()) : aw->objectName())
                           : QStringLiteral("no active window");
    if (!f) return QStringLiteral("(none) [%1]").arg(win);
    return QStringLiteral("%1 [%2]").arg(f->objectName().isEmpty() ? QString::fromLatin1(f->metaObject()->className()) : f->objectName(), win);
}
bool within(QWidget* container, QWidget* w) { return container && w && (w == container || container->isAncestorOf(w)); }

// Presses `k` until `done()` holds (at most `max` presses); true when reached.
bool pressUntil(Qt::Key k, const std::function<bool()>& done, int max = 60, Qt::KeyboardModifiers m = Qt::NoModifier) {
    for (int i = 0; i < max && !done(); ++i) key(k, m);
    return done();
}
bool tabTo(QWidget* target, int max = 80) { return pressUntil(Qt::Key_Tab, [&] { return focus() == target; }, max); }

// Harness adjustment (not user input): the offscreen platform does not hand window activation to a new modal dialog
// or back to the studio window when a dialog or popup closes; a desktop window manager does (same as MG-314).
void activate(QWidget* window) {
    if (!window || QApplication::activeWindow() == window) return;
    (void)QTest::qWaitForWindowExposed(window, 2000);
    window->activateWindow();
    if (QWindow* h = window->windowHandle()) h->requestActivate();
    (void)QTest::qWaitForWindowActive(window, 2000);
}

QString plainButtonText(const QAbstractButton* b) { return b->text().remove('&'); }

// Runs a window command through the command palette with keys only: Ctrl+K, type the label, Enter.
bool paletteRun(const QString& label, QString* detail) {
    key(Qt::Key_K, Qt::ControlModifier);
    CommandPalette* pal = nullptr;  // a popup frame; its query field has focus after Ctrl+K
    for (QWidget* w = focus(); w && !pal; w = w->parentWidget()) pal = qobject_cast<CommandPalette*>(w);
    if (!pal) {
        *detail = QStringLiteral("Ctrl+K did not focus the command palette (focus %1)").arg(focusName());
        return false;
    }
    type(label);
    const QString chosen = pal->results()->currentItem() ? pal->results()->currentItem()->text() : QStringLiteral("(no result)");
    key(Qt::Key_Return);
    QTest::qWait(20);
    *detail = QStringLiteral("palette query '%1', selected '%2', status '%3'").arg(label, chosen.simplified(), pal->status()->text().simplified());
    return true;
}

struct Step {
    QString id, ref, keys, detail;
    bool ok = false;
};

struct Journey {
    QString shell;
    QVector<Step> steps;
    QSet<QString> failed;
    void check(const QString& id, const QString& ref, const QString& keys, bool ok, const QString& detail) {
        steps.push_back({id, ref, keys, detail, ok});
        if (!ok) failed.insert(id);
        qInfo("%s %s %s [%s] %s", qPrintable(shell), qPrintable(id), ok ? "pass" : "FAIL", qPrintable(keys), qPrintable(detail));
    }
    bool blocked(const QString& id, const QString& ref, const QStringList& needs) {
        for (const auto& n : needs)
            if (failed.contains(n)) {
                check(id, ref, QStringLiteral("none"), false, QStringLiteral("blocked by %1").arg(n));
                return true;
            }
        return false;
    }
};

struct RegisterRow {
    QString id, shell, step, owner, status;
};

QVector<RegisterRow> readRegister(QString* error) {
    QFile f(QStringLiteral(MG_DOCS_DIR "/round3/evaluation/keyboard-journey.md"));
    QVector<RegisterRow> rows;
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) {
        *error = QStringLiteral("cannot read %1").arg(f.fileName());
        return rows;
    }
    const QStringList lines = QString::fromUtf8(f.readAll()).split('\n');
    bool in = false;
    for (const QString& raw : lines) {
        const QString line = raw.trimmed();
        if (line.startsWith(QStringLiteral("## "))) in = (line == QStringLiteral("## Failure register"));
        if (!in || !line.startsWith('|')) continue;
        QStringList cells = line.split('|');
        if (cells.size() < 8) continue;
        cells = cells.mid(1, cells.size() - 2);
        for (auto& c : cells) c = c.trimmed().remove('`');
        if (!cells[0].startsWith(QStringLiteral("KJ-F"))) continue;  // header and separator rows
        rows.push_back({cells[0], cells[1], cells[2], cells[4], cells[5]});
    }
    if (rows.isEmpty()) *error = QStringLiteral("no failure register rows found");
    return rows;
}

const char* kPlan[] = {
    "MGL 1",
    "COMPOSITION \"Keyboard journey\"",
    "PPQ 96",
    "TEMPO 96",
    "KEY C_MAJOR",
    "METER 4/4",
    "SECTION A 2 BARS { ENERGY 0.4 }",
    "SECTION B 2 BARS { ENERGY 0.7 }",
    "HARMONY { C | Am | F | G; LOCK BAR 2 }",
    "THEME T { MOTIF C5 E5 G5 R; RHYTHM 1/4 1/4 1/4 1/4 }",
    "TRACK MEL { ROLE lead; THEME T; CHANNEL 1; PROGRAM 0 }",
    "TRACK BASS { ENGINE bass_octave; ROLE bass; REGISTER C2..C3 }",
    "TRACK PAD { ENGINE pad_voice_led; ROLE pad }",
};

QJsonArray& reportShells() {
    static QJsonArray a;
    return a;
}

}  // namespace

class TestKeyboardJourney : public QObject {
    Q_OBJECT
private slots:
    void classicShell() { runShell(QStringLiteral("classic")); }
    void studio2Shell() { runShell(QStringLiteral("studio2")); }
    void cleanupTestCase();

private:
    void runShell(const QString& shell);
    void journey(MainWindow& w, Journey& j, QTemporaryDir& d);
};

void TestKeyboardJourney::journey(MainWindow& w, Journey& j, QTemporaryDir& d) {
    const bool studio2 = w.studioShell() != nullptr;
    const QString target = d.filePath("journey.mgproj");
    w.setSavePathProvider([target] { return target; });

    // KJ-01 / KJ-02 first song (W1 steps 1-3).
    if (studio2) {
        SimpleComposePage* p = w.studioShell()->composePage();
        const bool inPrompt = waitFor([&] { return focus() == p->promptEdit(); }, 3000);
        if (inPrompt) type(QStringLiteral("calm piano in c, about one minute"));
        j.check("KJ-01", "W1", "type in the song description", inPrompt && !p->promptEdit()->toPlainText().isEmpty(),
                QStringLiteral("focus %1 on first run").arg(focusName()));
        if (!j.blocked("KJ-02", "W1", {"KJ-01"})) {
            key(Qt::Key_Return, Qt::ControlModifier);
            const bool created = waitFor([&] { return p->flow().state() == shell::FlowState::Created; });
            QTest::qWait(200);  // let queued panel refreshes run (a person does not press the next key within microseconds)
            j.check("KJ-02", "W1", "Ctrl+Enter", created && noteCount(w.document()->comp()) > 0,
                    QStringLiteral("%1 notes").arg(noteCount(w.document()->comp())));
        }
    } else {
        bool dialogSeen = false, inPrompt = false, accepted = false;
        QString dialogDetail;
        QTimer::singleShot(0, this, [&] {
            QWidget* dlg = nullptr;
            waitFor([&] { return (dlg = QApplication::activeModalWidget()) != nullptr; }, 5000);
            if (!dlg) return;
            dialogSeen = true;
            auto* wiz = qobject_cast<CompositionWizard*>(dlg);
            activate(dlg);  // harness: the offscreen platform does not activate a new modal dialog (a desktop does)
            inPrompt = wiz && (focus() == wiz->promptEdit() || tabTo(wiz->promptEdit(), 40));
            if (inPrompt) type(QStringLiteral("calm piano in c, about one minute"));
            const bool onAccept = pressUntil(Qt::Key_Tab, [&] {
                auto* b = qobject_cast<QPushButton*>(focus());
                return b && b->window() == dlg && QRegularExpression(QStringLiteral("^(OK|Compose|Create)"), QRegularExpression::CaseInsensitiveOption)
                                                       .match(plainButtonText(b)).hasMatch();
            }, 60);
            dialogDetail = QStringLiteral("accept button reached by Tab: %1 (focus %2)").arg(onAccept ? "yes" : "no", focusName());
            if (onAccept) key(Qt::Key_Space);
            QTest::qWait(20);
            accepted = QApplication::activeModalWidget() != dlg;
            if (!accepted) QTest::keyClick(dlg, Qt::Key_Escape);  // recover with a key; the step fails
        });
        QTimer guard;  // safety net so a stuck dialog cannot hang the test
        guard.setSingleShot(true);
        connect(&guard, &QTimer::timeout, this, [] {
            if (QWidget* m = QApplication::activeModalWidget()) QTest::keyClick(m, Qt::Key_Escape);
        });
        guard.start(30000);
        key(Qt::Key_G, Qt::ControlModifier);  // Generate > Compose... (returns when the dialog closes)
        guard.stop();
        activate(&w);
        j.check("KJ-01", "W1", "Ctrl+G, type in the description", dialogSeen && inPrompt,
                QStringLiteral("compose dialog %1, description %2").arg(dialogSeen ? "opened" : "not opened", inPrompt ? "focused" : "not focused"));
        if (!j.blocked("KJ-02", "W1", {"KJ-01"})) {
            const bool created = accepted && waitFor([&] { return noteCount(w.document()->comp()) > 0; });
            QTest::qWait(200);  // let queued panel refreshes run
            j.check("KJ-02", "W1", "Tab to the accept button, Space", created,
                    QStringLiteral("%1; %2 notes").arg(dialogDetail).arg(noteCount(w.document()->comp())));
        }
    }

    // KJ-03 open the editor (W1 step 3).
    if (studio2) {
        key(Qt::Key_2, Qt::ControlModifier);
        j.check("KJ-03", "W1", "Ctrl+2", w.studioShell()->workspace() == shell::Workspace::Edit,
                QStringLiteral("workspace %1").arg(int(w.studioShell()->workspace())));
    } else {
        j.check("KJ-03", "W1", "none (always shown)", w.pianoRoll()->isVisible(), QStringLiteral("piano roll shown in the window"));
    }

    // KJ-04 / KJ-05 tracks panel and active track (NR2 steps 1-2).
    TrackPanel* tracks = w.trackPanel();
    const bool inTracks = pressUntil(Qt::Key_F6, [&] { return within(tracks, focus()); }, 12);
    j.check("KJ-04", "NR2", "F6", inTracks, QStringLiteral("focus %1").arg(focusName()));
    if (!j.blocked("KJ-05", "NR2", {"KJ-04"})) {
        QSignalSpy activated(tracks, &TrackPanel::trackActivated);
        key(Qt::Key_Down);
        const int row = tracks->currentRow();
        key(Qt::Key_Return);
        j.check("KJ-05", "NR2", "Down, Enter", activated.count() > 0,
                QStringLiteral("%1 activation(s); current row after Down %2; focus %3").arg(activated.count()).arg(row).arg(focusName()));
    }

    // KJ-06..KJ-08 piano roll: focus, note cursor, active-track switch (NR2 steps 3-5).
    QWidget* roll = studio2 ? static_cast<QWidget*>(w.studioShell()->layeredRoll()) : static_cast<QWidget*>(w.pianoRoll());
    // F6 to the roll's region (the Studio 2.0 Edit page is one region), then Tab inside it.
    FocusNavigator* nav = w.focusNavigator();
    const QString rollRegion = nav->regionOf(roll);
    const bool inRegion = pressUntil(Qt::Key_F6, [&] { return focus() == roll || nav->regionOf(focus()) == rollRegion; }, 12);
    const bool inRoll = inRegion && (focus() == roll || tabTo(roll, 40));
    j.check("KJ-06", "NR2", "F6 to the region, then Tab", inRoll,
            QStringLiteral("region %1 %2; focus %3").arg(rollRegion, inRegion ? "reached" : "not reached", focusName()));
    if (!j.blocked("KJ-07", "NR2", {"KJ-06"})) {
        key(Qt::Key_Right, Qt::ControlModifier);
        bool cursor = false;
        if (auto* lr = qobject_cast<LayeredRollWidget*>(roll)) cursor = lr->accessState().cursor != 0;
        else if (auto* pr = qobject_cast<PianoRollWidget*>(roll)) cursor = pr->selected() != 0;
        j.check("KJ-07", "NR2", "Ctrl+Right", cursor, cursor ? QStringLiteral("a note is under the note cursor")
                                                             : QStringLiteral("no note selected by the key"));
    }
    if (!j.blocked("KJ-08", "NR2", {"KJ-06"})) {
        bool switched = false;
        if (auto* lr = qobject_cast<LayeredRollWidget*>(roll)) {
            QSignalSpy spy(lr, &LayeredRollWidget::activeTrackChanged);
            key(Qt::Key_Down, Qt::AltModifier);
            switched = spy.count() > 0;
        } else if (auto* pr = qobject_cast<PianoRollWidget*>(roll)) {
            const StableId before = pr->track();
            key(Qt::Key_Down, Qt::AltModifier);
            switched = pr->track() != before;
        }
        j.check("KJ-08", "NR2", "Alt+Down", switched, switched ? QStringLiteral("active track changed")
                                                               : QStringLiteral("active track unchanged"));
    }

    // KJ-09 / KJ-10 play and stop (W1 step 4; no audio device: the transport's playing state).
    if (!j.blocked("KJ-09", "W1", {"KJ-02"})) {
        if (qobject_cast<QAbstractButton*>(focus())) key(Qt::Key_F6);  // Space on a button presses the button (MG-541)
        key(Qt::Key_Space);
        const bool playing = waitFor([&] { return w.transport()->isPlaying(); }, 2000);
        j.check("KJ-09", "W1", "Space", playing, QStringLiteral("transport %1 (focus %2)").arg(playing ? "playing" : "not playing", focusName()));
        key(Qt::Key_Period);
        const bool stopped = waitFor([&] { return !w.transport()->isPlaying(); }, 2000);
        j.check("KJ-10", "W1", "period", stopped && playing, stopped ? QStringLiteral("transport stopped") : QStringLiteral("still playing"));
    } else {
        j.blocked("KJ-10", "W1", {"KJ-02"});
    }

    // KJ-11 save (W1 step 5).
    if (!j.blocked("KJ-11", "W1", {"KJ-02"})) {
        key(Qt::Key_S, Qt::ControlModifier);
        const bool saved = QFile::exists(target) && !w.document()->dirty();
        j.check("KJ-11", "W1", "Ctrl+S", saved, saved ? QStringLiteral("written, not dirty") : QStringLiteral("not written"));
    }

    // KJ-12..KJ-17 composer workbench proposal review (W3 steps 1-3 on the workbench).
    ComposerWorkbench* wb = w.composerWorkbench();
    QString detail;
    const bool ran = paletteRun(QStringLiteral("Composer workbench"), &detail);
    const bool inWb = ran && (waitFor([&] { return within(wb, focus()); }, 2000) ||
                              pressUntil(Qt::Key_F6, [&] { return within(wb, focus()); }, 12));
    QStringList regionIds;
    for (const auto& reg : w.focusNavigator()->regions()) regionIds << reg.id;
    j.check("KJ-12", "W3", "Ctrl+K, Composer workbench, Enter (F6 if needed)", inWb,
            QStringLiteral("%1; workbench %2; F6 regions %3; focus %4")
                .arg(detail, wb && wb->isVisible() ? "shown" : "not shown", regionIds.join(','), focusName()));
    auto* tabs = wb ? wb->findChild<QTabWidget*>(QStringLiteral("wbTabs")) : nullptr;
    auto* planInput = wb ? wb->findChild<QPlainTextEdit*>(QStringLiteral("wbPlanInput")) : nullptr;
    auto* loadBtn = wb ? wb->findChild<QPushButton*>(QStringLiteral("wbLoadPlan")) : nullptr;
    auto showTab = [&](QWidget* inside) {  // Tab to the section tab bar, then Right until the page holds `inside`
        if (!tabs || !inside) return false;
        if (!tabTo(tabs->tabBar())) return false;
        return pressUntil(Qt::Key_Right, [&] { return tabs->currentWidget()->isAncestorOf(inside); }, tabs->count());
    };
    if (!j.blocked("KJ-13", "W3", {"KJ-12"})) {
        bool ok = showTab(planInput) && tabTo(planInput);
        if (ok) {
            for (const char* line : kPlan) {
                type(QString::fromUtf8(line));
                key(Qt::Key_Return);
            }
            ok = tabTo(loadBtn);
            if (ok) key(Qt::Key_Space);
        }
        const bool loaded = ok && !wb->planView()->toPlainText().trimmed().isEmpty() && wb->diagnosticsText().trimmed().isEmpty();
        j.check("KJ-13", "W3", "Tab to the plan text, type, Tab to Load plan, Space", loaded,
                QStringLiteral("focus %1; diagnostics '%2'").arg(focusName(), wb->diagnosticsText().left(120)));
    }
    if (!j.blocked("KJ-14", "W3", {"KJ-13"})) {
        bool ok = showTab(wb->generateButton()) && tabTo(wb->generateButton());
        if (ok) key(Qt::Key_Space);
        const bool generated = ok && waitFor([&] { return !wb->proposals().empty(); }, 30000);
        j.check("KJ-14", "W3", "Tab to Generate proposals, Space", generated,
                QStringLiteral("%1 proposals").arg(wb->proposals().size()));
    }
    if (!j.blocked("KJ-15", "W3", {"KJ-14"})) {
        const bool ok = tabTo(wb->proposalList());
        if (ok) key(Qt::Key_Down);
        const bool selected = ok && wb->proposalList()->currentRow() >= 0;
        j.check("KJ-15", "W3", "Tab to Proposals, Down", selected, QStringLiteral("row %1").arg(wb->proposalList()->currentRow()));
    }
    if (!j.blocked("KJ-16", "W3", {"KJ-15"})) {
        auto* compare = wb->findChild<QPushButton*>(QStringLiteral("wbCompare"));
        const bool ok = tabTo(compare);
        if (ok) key(Qt::Key_Space);
        const bool compared = ok && wb->currentPreview().has_value();
        j.check("KJ-16", "W3", "Tab to Compare, Space", compared, compared ? QStringLiteral("preview shown") : QStringLiteral("no preview"));
    }
    if (!j.blocked("KJ-17", "W3", {"KJ-16"})) {
        auto* audition = wb->findChild<QPushButton*>(QStringLiteral("wbAuditionCandidate"));
        const bool ok = tabTo(audition);
        if (ok) key(Qt::Key_Space);
        const bool playing = ok && waitFor([&] { return w.transport()->isPlaying(); }, 2000);
        j.check("KJ-17", "W3", "Tab to Audition candidate, Space", playing,
                QStringLiteral("transport %1").arg(playing ? "playing the candidate" : "not playing"));
        key(Qt::Key_Period);
    }

    // KJ-18 reject the reviewed proposal (W3 step 3): a reachable control named Reject for it.
    if (!j.blocked("KJ-18", "W3", {"KJ-16"})) {
        const bool found = pressUntil(Qt::Key_Tab, [&] {
            auto* b = qobject_cast<QAbstractButton*>(focus());
            return b && (plainButtonText(b).contains(QStringLiteral("Reject"), Qt::CaseInsensitive) ||
                         b->accessibleName().contains(QStringLiteral("Reject"), Qt::CaseInsensitive));
        }, 120);
        j.check("KJ-18", "W3", "Tab through the window", found,
                found ? QStringLiteral("reject control %1").arg(focusName())
                      : QStringLiteral("no Reject control reachable by Tab (the approval inbox is not in the window)"));
    }

    // KJ-19..KJ-21 keyboard reference (NR5). Start from a fixed control (the proposal list) so that the focus-return
    // check cannot pass by coincidence when focus happens to land on the window's first control.
    if (inWb) (void)tabTo(wb->proposalList());
    QWidget* before = focus();
    key(Qt::Key_F1);
    KeyboardReferenceDialog* ref = w.keyboardReference();
    if (ref && ref->isVisible()) activate(ref);  // harness: offscreen does not activate the new dialog window
    const bool open = ref && ref->isVisible() && focus() == ref->search();
    j.check("KJ-19", "NR5", "F1", open,
            QStringLiteral("dialog %1; focus %2").arg(!ref ? "not created" : ref->isVisible() ? "shown" : "hidden", focusName()));
    if (!j.blocked("KJ-20", "NR5", {"KJ-19"})) {
        type(QStringLiteral("save"));
        const int shown = ref->visibleRows();
        key(Qt::Key_Down);
        const bool ok = shown > 0 && shown < ref->totalRows() && within(ref->table(), focus());
        j.check("KJ-20", "NR5", "type save, Down", ok,
                QStringLiteral("%1 of %2 rows; focus %3").arg(shown).arg(ref->totalRows()).arg(focusName()));
    }
    if (!j.blocked("KJ-21", "NR5", {"KJ-19"})) {
        key(Qt::Key_Escape);
        activate(&w);  // harness: offscreen does not hand activation back when the dialog closes
        const bool back = !ref->isVisible() && focus() == before;
        j.check("KJ-21", "NR5", "Escape", back, QStringLiteral("dialog %1; focus %2").arg(ref->isVisible() ? "open" : "closed", focusName()));
    }
}

void TestKeyboardJourney::runShell(const QString& shellName) {
    QString regError;
    const QVector<RegisterRow> reg = readRegister(&regError);
    QTemporaryDir d;
    PointerCounter pointer;
    qApp->installEventFilter(&pointer);
    Journey j;
    j.shell = shellName;
    int network = 0;
    {
        MainWindow w(opts(d, shellName == QStringLiteral("classic") ? QString() : shellName));
        w.resize(1400, 900);
        w.show();
        QVERIFY(QTest::qWaitForWindowExposed(&w));
        w.activateWindow();
        QVERIFY(QTest::qWaitForWindowActive(&w));
        QCOMPARE(w.shellName(), shellName);
        journey(w, j, d);
        network = int(w.findChildren<QNetworkAccessManager*>().size());
        w.stopPlayback();
    }
    qApp->removeEventFilter(&pointer);

    QSet<QString> open;
    for (const auto& r : reg)
        if (r.shell == shellName && r.status == QStringLiteral("open")) open.insert(r.step);
    QStringList unregistered, stale, failed;
    for (const auto& id : j.failed) {
        failed << id;
        if (!open.contains(id)) unregistered << id;
    }
    for (const auto& id : open)
        if (!j.failed.contains(id)) stale << id;
    failed.sort();
    unregistered.sort();
    stale.sort();

    QJsonArray steps;
    for (const auto& s : j.steps)
        steps.append(QJsonObject{{"id", s.id}, {"ref", s.ref}, {"keys", s.keys}, {"ok", s.ok}, {"detail", s.detail}});
    QStringList openList(open.begin(), open.end());
    openList.sort();
    reportShells().append(QJsonObject{{"shell", shellName},
                                      {"pointer_events", pointer.count},
                                      {"network_objects", network},
                                      {"steps", steps},
                                      {"failed", QJsonArray::fromStringList(failed)},
                                      {"registered_open", QJsonArray::fromStringList(openList)},
                                      {"unregistered", QJsonArray::fromStringList(unregistered)},
                                      {"stale", QJsonArray::fromStringList(stale)}});
    qInfo("%s: %d steps, %d passed, %d failed [%s], pointer events %d, unregistered [%s], stale [%s]", qPrintable(shellName),
          int(j.steps.size()), int(j.steps.size()) - int(failed.size()), int(failed.size()), qPrintable(failed.join(',')),
          pointer.count, qPrintable(unregistered.join(',')), qPrintable(stale.join(',')));

    QVERIFY2(regError.isEmpty(), qPrintable(regError));
    QStringList ids;
    for (const auto& s : j.steps) ids << s.id;
    QStringList expected;
    for (int i = 1; i <= 21; ++i) expected << QStringLiteral("KJ-%1").arg(i, 2, 10, QLatin1Char('0'));
    QCOMPARE(ids, expected);
    QCOMPARE(pointer.count, 0);
    QCOMPARE(network, 0);
    QVERIFY2(unregistered.isEmpty(), qPrintable("failed steps without an open register row: " + unregistered.join(',')));
    QVERIFY2(stale.isEmpty(), qPrintable("open register rows whose step now passes (close them): " + stale.join(',')));
}

void TestKeyboardJourney::cleanupTestCase() {
    const QString path = qEnvironmentVariable("MG_KEYBOARD_JOURNEY_REPORT");
    if (path.isEmpty()) return;
    QFile f(path);
    QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Truncate));
    const QJsonObject root{{"schema", "midigenesis.keyboard-journey"},
                           {"version", 1},
                           {"evidence_class", "automated"},
                           {"platform", QGuiApplication::platformName()},
                           {"shells", reportShells()}};
    f.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
}

MG_QTEST_MAIN(test_keyboard_journey, TestKeyboardJourney)
#include "test_keyboard_journey.moc"
