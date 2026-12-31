// MG-2422 T013: the offline journey table (mg::shell::offlineJourney) walked in the real studio window, offscreen.
// walk: every step's keys come from the table and the catalogue and are pressed one by one; the control the step names
// is there with its spoken name, and the studio's own words begin with the announcement in the table. No pointer event, no
// host lookup or network object, exactly one look for a local model (127.0.0.1:1234, when Provider studio opens: MG-589, ruling 461;
// a second look, another address or port, or a look at another step is red), and no dialog besides the start screen, the command palette and the Settings window.
// The two file dialogs belong to the system: a stand-in answers them, which counts as the typed name and Enter.
// menuLettersMatch: the menu letters that the catalogue (and so the palette and the help) states are the ones the menus have.
// Automated evidence; no screen reader was used.
#include "mg_test_main.h"
#include <QAction>
#include <QApplication>
#include <QDialog>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QLabel>
#include <QListWidget>
#include <QMainWindow>
#include <QMap>
#include <QMenuBar>
#include <QNetworkAccessManager>
#include <QPlainTextEdit>
#include <QRegularExpression>
#include <QStatusBar>
#include <QTemporaryDir>
#include <QWindow>
#include <QtTest>
#include <functional>
#include <mutex>

#include "accessible_naming.h"
#include "ai_connection_wiring.h"
#include "ai_verb_transport.h"
#include "mainwindow.h"
#include "midigenesis/ai/online_offer.h"
#include "midigenesis/qt/transport_counters.h"
#include "midigenesis/shell/offline_journey.h"
#include "midigenesis/shell/simple.h"
#include "provider_studio.h"
#include "simple_compose_page.h"
#include "start_screen.h"
#include "studio_shell.h"
#include "transport_status.h"

using namespace mg;
using namespace mg::gui;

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

// Counts pointer events and names every dialog that is shown.
class Watcher : public QObject {
public:
    int pointer = 0;
    QStringList dialogs;
    bool eventFilter(QObject* o, QEvent* e) override {
        switch (e->type()) {
            case QEvent::MouseButtonPress:
            case QEvent::MouseButtonDblClick:
            case QEvent::Wheel:
            case QEvent::TouchBegin: ++pointer; break;
            case QEvent::Show:
                if (qobject_cast<QDialog*>(o)) dialogs << o->objectName() + QLatin1Char('/') + QString::fromLatin1(o->metaObject()->className());
                break;
            default: break;
        }
        return QObject::eventFilter(o, e);
    }
};

QWidget* focus() { return QApplication::focusWidget(); }
QString q(const std::string& s) { return QString::fromStdString(s); }
QString where() { return focus() ? focus()->objectName() + QLatin1Char('/') + QString::fromLatin1(focus()->metaObject()->className()) : QStringLiteral("none"); }

// One key or one typed text of the table, sent to the open menu or to the focused control.
void press(const QString& part) {
    // A menu that opens and closes at once can leave no window of the program in front on the offscreen platform (CI on Linux); a real
    // system goes back to the main window. A main window that is in front and has no focus stays a fault. Only on Linux: on Windows this walk
    // finds the focus again without help, also offscreen, so a focus that is really lost after a menu has closed stays red there.
#ifdef Q_OS_LINUX
    if (!focus() && !QApplication::activePopupWidget()) {
        const QWindow* front = QGuiApplication::focusWindow();
        if (!front || !front->isVisible())
            for (QWidget* top : QApplication::topLevelWidgets())
                if (qobject_cast<QMainWindow*>(top) && top->isVisible()) top->activateWindow();
    }
#endif
    (void)QTest::qWaitFor([] { return focus() != nullptr; }, 5000);  // a window that has just closed gives the focus back a moment later
    QWidget* menu = QApplication::activePopupWidget();
    QWidget* to = menu && menu->focusWidget() ? menu->focusWidget() : menu ? menu : focus();  // the palette is a popup with a field
    QVERIFY2(to, qPrintable(part + ": nothing has the focus; in front is " + (QGuiApplication::focusWindow() ? QGuiApplication::focusWindow()->objectName() + (QGuiApplication::focusWindow()->isVisible() ? "" : " (hidden)") : QStringLiteral("no window"))));
    if (part.size() == 1) {
        QTest::keyClick(to, part.at(0).toLatin1());
    } else if (part == QLatin1String("Enter")) {
        QTest::keyClick(to, Qt::Key_Return);
    } else if (part == QLatin1String("Esc")) {
        QTest::keyClick(to, Qt::Key_Escape);
        for (QWidget* top : QApplication::topLevelWidgets())  // the system goes back to the main window; the offscreen platform doesn't
            if (qobject_cast<QMainWindow*>(top) && top->isVisible()) top->activateWindow();
    } else if (part == QLatin1String("Tab")) {
        QTest::keyClick(to, Qt::Key_Tab);
    } else if (part.startsWith(QLatin1String("Ctrl+")) || part.startsWith(QLatin1String("Alt+"))) {
        const QString key = part.section(QLatin1Char('+'), 1);
        const auto mod = part.startsWith(QLatin1Char('C')) ? Qt::ControlModifier : Qt::AltModifier;
        if (key == QLatin1String("Enter")) QTest::keyClick(to, Qt::Key_Return, mod);
        else QTest::keyClick(to, Qt::Key(key.at(0).toUpper().unicode()), mod);
    } else {
        QTest::keyClicks(to, part == QLatin1String("description") ? QStringLiteral("calm piano in c, about one minute") : part);
    }
    QTest::qWait(30);
    // Alt and the letter of a menu: the menu must be open before the next letter is sent. On Linux offscreen the menu can open later, or only
    // its title is chosen; there Down opens it, as on a desktop menu bar (the rule of test_keyboard_action_map).
    if (auto* bar = qobject_cast<QMenuBar*>(focus()); bar && part.startsWith(QLatin1String("Alt+"))) {
        const auto menuOpen = [] { return QApplication::activePopupWidget() != nullptr; };
        if (!QTest::qWaitFor(menuOpen, 2000)) {
            const QString title = bar->activeAction() ? bar->activeAction()->text() : QString();
            QVERIFY2(title.contains(QString(QLatin1Char('&')) + part.back(), Qt::CaseInsensitive), qPrintable(part + ": no menu opened; the title chosen is '" + title + "'"));
            QTest::keyClick(bar, Qt::Key_Down);
            QVERIFY2(QTest::qWaitFor(menuOpen, 2000), qPrintable(part + ": the menu '" + title + "' doesn't open"));
        }
    }
    if (part == QLatin1String("Ctrl+K"))  // the next words go to the palette's field, as a person sees it
        QVERIFY2(QTest::qWaitFor([] { return focus() && focus()->objectName() == QLatin1String("commandPaletteQuery"); }, 5000), qPrintable(where()));
}

// A label speaks its text and has its caption as the description (the MG-529 label policy); an action speaks its text.
QStringList names(QObject* o) {
    if (auto* a = qobject_cast<QAction*>(o)) return {a->text().remove(QLatin1Char('&'))};
    auto* w = qobject_cast<QWidget*>(o);
    return w ? QStringList{spokenName(w), w->accessibleDescription()} : QStringList();
}

int notes(const Composition& c) {
    int n = 0;
    for (const auto& t : c.tracks) n += static_cast<int>(t.notes.size());
    return n;
}
}  // namespace

class TestOfflineJourneyWindow : public QObject {
    Q_OBJECT
private slots:
    void walk();
    void menuLettersMatch();
};

void TestOfflineJourneyWindow::walk() {
#ifdef Q_OS_MACOS
    QSKIP("macOS has no Alt access keys (Qt turns them off), so Alt+O, Alt+N and Alt+X do not exist there.");
#endif
    QTemporaryDir d, out;
    const QString file = out.filePath(QStringLiteral("journey.mgproj"));
    Watcher watch;
    qApp->installEventFilter(&watch);
    const auto before = qt::transportCounters();
    MainWindow w(opts(d));
    std::mutex looksMutex;  // the look runs on a worker thread
    QStringList looks;      // every address that was asked, with what opened it
    auto* wiring = w.findChild<AiConnectionWiring*>(QStringLiteral("aiConnectionWiring"));
    QVERIFY(wiring);
    wiring->setDetectRunner([&](const qt::LocalDetectOptions& o, const std::atomic<bool>& cancel) {
        const auto r = qt::detectLocalModels(o, cancel);  // the real look; the switch MG_NO_LIVE_CALLS refuses it before a socket opens
        const std::lock_guard lock(looksMutex);
        for (const QString& url : r.probed) looks << qt::probeTriggerName(o.trigger) + QLatin1Char(' ') + url;
        return r;
    });
    const QStringList oneLook{QStringLiteral("ai_settings_opened http://127.0.0.1:1234/api/v1/models")};
    const auto looksNow = [&] {
        const std::lock_guard lock(looksMutex);
        return looks;
    };
    bool studioOpened = false;
    StudioShell* shellWindow = w.studioShell();
    SimpleComposePage* page = shellWindow->composePage();
    QVERIFY(!verbBackendChosen());  // Create makes the song on this computer and looks for no program
    int saveAsked = 0, folderAsked = 0;
    w.setSavePathProvider([&] { ++saveAsked; return file; });
    w.setExportFolderProvider([&] { ++folderAsked; return out.path(); });
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    StartScreenDialog* start = shellWindow->showStartScreenOnLaunch(false);
    QVERIFY(start && QTest::qWaitForWindowExposed(start));
    start->activateWindow();
    QVERIFY(QTest::qWaitForWindowActive(start));
    QTRY_VERIFY(focus() != nullptr);

    // What the studio says at the end of each step.
    const QMap<QString, std::function<QString()>> says{
        {"start_compose_offline", [&] { return w.statusBar()->currentMessage(); }},
        {"open_provider_studio", [&] {
             for (QWidget* f = focus(); f; f = f->parentWidget())
                 if (f == w.providerStudio()) return spokenName(f);
             const auto* found = w.findChild<QListWidget*>(QStringLiteral("commandPaletteResults"));
             const auto* palette = w.findChild<QLabel*>(QStringLiteral("commandPaletteStatus"));
             return QStringLiteral("the focus is on %1; the palette: %2, %3").arg(where(), found && found->currentItem() ? found->currentItem()->text() : QString(),
                                                                                  palette ? palette->text() : QString());
         }},
        {"provider_offline_status", [&] { return spokenName(w.providerStudio()->findChild<QLabel*>(QStringLiteral("studioStatus"))); }},
        {"new_song", [&] { return focus() == page->promptEdit() ? spokenName(page->stateLabel()) : QStringLiteral("the focus is on ") + where(); }},
        {"generate_offline", [&] { return spokenName(page->stateLabel()); }},
        {"play", [&] { return spokenName(w.transportStatus()); }},
        {"save", [&] { return w.statusBar()->currentMessage(); }},
        {"export_midi", [&] { return page->exportStateLabel()->text(); }},
    };
    const auto& catalogue = shell::embeddedIaCatalogue();
    QVERIFY(catalogue.ok());
    int actions = 0;
    for (const auto& step : shell::offlineJourney()) {
        const QString id = q(step.id);
        QStringList keys;
        if (step.path.rfind("start:", 0) == 0) {
            keys << QStringLiteral("Alt+") + QLatin1Char(step.accessKey);
        } else if (!step.path.empty()) {
            const auto* item = catalogue.value().find(step.path);
            QVERIFY2(item, step.path.c_str());
            keys = q(item->keys).split(QStringLiteral(", "));
        }
        for (const auto& e : step.extra) keys << q(e);
        QObject* control = w.findChild<QObject*>(q(step.control));
        QVERIFY2(control, qPrintable(id + ": no control named " + q(step.control)));
        QVERIFY2(names(control).contains(q(step.spokenName)), qPrintable(id + ": spoken as " + names(control).join(QStringLiteral(" / "))));
        if (!step.focusOnly) {
            actions += static_cast<int>(keys.size());
            const bool dialog = step.id == "save" || step.id == "export_midi";
            if (dialog) keys.resize(keys.size() - 2);  // the system's dialog: its name field and Enter
            for (const QString& k : keys) {
                press(k);
                if (QTest::currentTestFailed()) return;
            }
        }
        const QString expected = q(step.announcement);
        const bool said = QTest::qWaitFor([&] { return says[id]().startsWith(expected); }, step.id == "generate_offline" ? 120000 : 5000);
        QVERIFY2(said, qPrintable(id + ": expected '" + expected + "', the studio says '" + says[id]() + "'; focus " + where() + (QApplication::activePopupWidget() ? "; a menu is open" : "")));
        if (step.id == "open_provider_studio") {
            studioOpened = true;
            QTRY_COMPARE_WITH_TIMEOUT(looksNow(), oneLook, 10000);
        }
        // The counter sees every request of the program, the list only this look: both must be the same one.
        QCOMPARE(looksNow(), studioOpened ? oneLook : QStringList());
        QVERIFY2(qt::transportCounters().attempts - before.attempts == (studioOpened ? 1u : 0u), qPrintable(id + ": another request was made"));
        if (step.id == "generate_offline") QVERIFY(notes(w.document()->comp()) > 0);
        if (step.id == "play") QVERIFY(w.transport()->isPlaying());
    }
    if (auto* stop = w.findChild<QAction*>(QStringLiteral("actionStop"))) stop->trigger();
    qApp->removeEventFilter(&watch);

    QCOMPARE(actions, shell::checkJourney(shell::offlineJourney(), catalogue.value(), shell::startItems()).actions);
    QVERIFY(actions <= 16);
    QCOMPARE(shellWindow->onlineOffer().mode(), ai::OfferMode::Offline);
    QCOMPARE(saveAsked, 1);
    QCOMPARE(folderAsked, 1);
    QVERIFY(QFile::exists(file));
    QDirIterator midi(out.path(), {QStringLiteral("*.mid")}, QDir::Files, QDirIterator::Subdirectories);
    QVERIFY(midi.hasNext());
    QCOMPARE(watch.pointer, 0);
    watch.dialogs.removeDuplicates();
    for (const QString& shown : watch.dialogs)
        QVERIFY2(shown.startsWith(QLatin1String("startScreen/")) || shown.startsWith(QLatin1String("commandPalette/")) || shown.startsWith(QLatin1String("settingsWindow/")), qPrintable("a dialog was shown: " + shown));
    const auto after = qt::transportCounters();
    QCOMPARE(after.attempts - before.attempts, std::uint64_t(1));
    QCOMPARE(looksNow(), oneLook);
    QCOMPARE(after.hostLookups, before.hostLookups);
    QCOMPARE(after.networkObjects, before.networkObjects);
    QVERIFY(w.findChildren<QNetworkAccessManager*>().isEmpty());
}

void TestOfflineJourneyWindow::menuLettersMatch() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    const auto& catalogue = shell::embeddedIaCatalogue();
    QVERIFY(catalogue.ok());
    // The letter after a single '&' (QKeySequence::mnemonic is empty on macOS).
    auto letter = [](const QString& text) {
        for (qsizetype i = 0; i + 1 < text.size(); ++i)
            if (text[i] == QLatin1Char('&')) {
                if (text[i + 1] != QLatin1Char('&')) return QString(text[i + 1].toUpper());
                ++i;
            }
        return QString();
    };
    static const QRegularExpression menuPath(QStringLiteral("^Alt\\+[A-Z](, [A-Z])+$"));
    int compared = 0;
    QStringList wrong;
    for (const auto& item : catalogue.value().items) {
        const QString id = q(item.id), keys = q(item.keys);
        if (!id.startsWith(QLatin1String("action:")) || !menuPath.match(keys).hasMatch()) continue;
        const auto* a = w.findChild<QAction*>(id.section(QLatin1Char(':'), 1));
        if (!a) continue;
        ++compared;
        if (letter(a->text()) != keys.right(1)) wrong << id + QStringLiteral(" states ") + keys + QStringLiteral(", the menu has ") + a->text();
    }
    QVERIFY2(wrong.isEmpty(), qPrintable(wrong.join(QLatin1Char('\n'))));
    QVERIFY2(compared >= 40, qPrintable(QString::number(compared)));
}

MG_QTEST_MAIN(test_offline_journey_window, TestOfflineJourneyWindow)
#include "test_offline_journey_window.moc"
