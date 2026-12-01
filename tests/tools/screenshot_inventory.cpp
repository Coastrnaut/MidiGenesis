// screenshot_inventory: MG-302 / MG-431 native on-screen screenshot inventory of the live studio windows.
//
//   screenshot_inventory --out DIR [--models-dir DIR] [--timeout-s N] [--neutral-dir DIR]
//
// Unlike ux_inventory (offscreen, WA_DontShowOnScreen), this tool SHOWS real windows on the desktop of the native
// "windows" platform and captures them with QWidget::grab() (and QScreen::grabWindow() for the main window states).
// It runs only when started on purpose by a person who agreed that windows appear on the screen; it is never a CTest.
//
// Isolation: temporary INI settings for every QSettings (QSettings::setDefaultFormat(IniFormat) and setPath into a
// temporary folder, so neither the studio nor Qt's own file dialog writes the registry), temporary journal, library,
// extension folder and song workspace, an in-memory credential store (never Windows Credential Manager), no audio
// device, no autosave, mock MIDI ports (no WinMM device is opened), no network object (checked), Qt widget dialogs (never
// OS pickers). It never moves the mouse or sends keys: commands are QAction::trigger() and QAbstractButton::click().
// Every modal dialog is captured and then rejected (QDialog::done(Rejected)); nothing is accepted.
//
// Writes DIR/*.png and DIR/capture.json (raw capture record; scripts/screenshot_inventory.py builds the manifest).
// A watchdog ends the process after --timeout-s seconds (default 720). Exit 0 ok, 1 error, 2 usage.
#include <QAbstractButton>
#include <QAction>
#include <QApplication>
#include <QCryptographicHash>
#include <QDateTime>
#include <QDialog>
#include <QDir>
#include <QDockWidget>
#include <QElapsedTimer>
#include <QFile>
#include <QFileDialog>
#include <QImage>
#include <QUrl>
#include <QGuiApplication>
#include <QLabel>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMenu>
#include <QMenuBar>
#include <QNetworkAccessManager>
#include <QPixmap>
#include <QPointer>
#include <QSaveFile>
#include <QScreen>
#include <QScrollArea>
#include <QSet>
#include <QSettings>
#include <QStyle>
#include <QStyleHints>
#include <QTabWidget>
#include <QTemporaryDir>
#include <QThread>
#include <QTimer>
#include <QWindow>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <optional>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

#include "consentdialog.h"
#include "mainwindow.h"
#include "midigenesis/qt/midi_devices.h"
#include "midigenesis/shell/presentation.h"
#include "payload_inspector.h"
#include "studio_shell.h"

namespace {

using mg::Result;

class MemoryStore : public mg::qt::CredentialStore {
public:
    std::optional<QString> read(const QString&) const override { return std::nullopt; }
    Result<bool> write(const QString&, const QString&) override { return false; }
    Result<bool> remove(const QString&) override { return false; }
    QString backendName() const override { return QStringLiteral("screenshot-inventory memory store (empty)"); }
};

QString shortClass(const QObject* o) {
    QString c = QString::fromLatin1(o->metaObject()->className());
    const int k = c.lastIndexOf(QStringLiteral("::"));
    return k >= 0 ? c.mid(k + 2) : c;
}

// Same naming rule as ux_inventory's dialogRecord(): Qt standard dialogs by class and title, studio dialogs by class.
QString dialogName(QWidget* d) {
    const QString cls = shortClass(d);
    const QString title = d->windowTitle().simplified();
    if (cls.startsWith(QLatin1Char('Q'))) return title.isEmpty() ? cls : QStringLiteral("%1:%2").arg(cls, title);
    return cls;
}

QString safeName(QString s) {
    for (QChar& c : s)
        if (!c.isLetterOrNumber() && c != QLatin1Char('-')) c = QLatin1Char('_');
    while (s.contains(QStringLiteral("__"))) s.replace(QStringLiteral("__"), QStringLiteral("_"));
    return s.left(90);
}

void settle(int ms = 120) {
    QElapsedTimer t;
    t.start();
    while (t.elapsed() < ms) {
        QApplication::processEvents(QEventLoop::AllEvents, 20);
        QThread::msleep(5);
    }
}

bool writeFileAtomic(const QString& path, const QByteArray& data) {
    QSaveFile f(path);
    if (!f.open(QIODevice::WriteOnly)) return false;
    f.write(data);
    return f.commit();
}

bool isBlank(const QImage& img) {
    if (img.isNull()) return true;
    const QRgb first = img.pixel(0, 0);
    for (int y = 0; y < img.height(); y += 3)
        for (int x = 0; x < img.width(); x += 3)
            if (img.pixel(x, y) != first) return false;
    return true;
}

QString g_neutralDir;  // a folder without personal names; file pickers are pointed here before capture

struct Capture {
    QString outDir;
    QJsonArray shots;
    QJsonArray notes;
    QSet<QString> files;

    QJsonObject* last = nullptr;

    bool savePixmap(const QPixmap& pm, const QString& base, QJsonObject meta) {
        if (pm.isNull()) return false;
        QString file = safeName(base) + QStringLiteral(".png");
        for (int k = 2; files.contains(file); ++k) file = safeName(base) + QStringLiteral("~%1.png").arg(k);
        files.insert(file);
        const QString path = QDir(outDir).filePath(file);
        if (!pm.save(path, "PNG")) return false;
        QFile f(path);
        if (!f.open(QIODevice::ReadOnly)) return false;
        const QByteArray bytes = f.readAll();
        meta["file"] = file;
        meta["label"] = QStringLiteral("actual");
        meta["platform"] = QGuiApplication::platformName();
        meta["width"] = pm.width();
        meta["height"] = pm.height();
        meta["device_pixel_ratio"] = pm.devicePixelRatio();
        meta["bytes"] = static_cast<double>(bytes.size());
        meta["sha256"] = QString::fromLatin1(QCryptographicHash::hash(bytes, QCryptographicHash::Sha256).toHex());
        meta["blank"] = isBlank(pm.toImage());  // one colour only (e.g. a desktop that is not being rendered)
        shots.append(meta);
        return true;
    }

    bool grab(QWidget* w, const QString& base, const QString& shell, const QString& kind, const QString& subject,
              const QString& state, const QString& theme, const QString& inventoryId = {}, const QString& adjustment = {}) {
        if (!w) return false;
        QApplication::processEvents();
        QJsonObject m;
        if (!adjustment.isEmpty()) m["capture_adjustment"] = adjustment;
        m["shell"] = shell;
        m["kind"] = kind;
        m["subject"] = subject;
        m["state"] = state;
        m["theme"] = theme;
        m["method"] = QStringLiteral("QWidget::grab() of the live widget of a window shown on the desktop");
        m["on_screen"] = w->window()->isVisible();
        if (!inventoryId.isEmpty()) m["inventory_id"] = inventoryId;
        const qreal dpr = w->window()->windowHandle() ? w->window()->windowHandle()->devicePixelRatio() : w->devicePixelRatioF();
        m["window_device_pixel_ratio"] = dpr;
        if (w->screen()) m["screen_logical_dpi"] = w->screen()->logicalDotsPerInch();
        return savePixmap(w->grab(), base, m);
    }

    // Composited pixels of the screen area of a top-level window (the window is kept on top while capturing).
    bool screenGrab(QWidget* top, const QString& base, const QString& shell, const QString& subject, const QString& state,
                    const QString& theme) {
        if (!top || !top->screen()) return false;
        top->raise();
        settle(150);
        QJsonObject m;
        m["shell"] = shell;
        m["kind"] = QStringLiteral("window-screen");
        m["subject"] = subject;
        m["state"] = state;
        m["theme"] = theme;
        m["method"] = QStringLiteral("QScreen::grabWindow() of the on-screen window area (window kept on top)");
        m["on_screen"] = top->isVisible();
        m["screen_logical_dpi"] = top->screen()->logicalDotsPerInch();
        const QRect g = top->frameGeometry();
        const QPixmap pm = top->screen()->grabWindow(0, g.x() - top->screen()->geometry().x(), g.y() - top->screen()->geometry().y(),
                                                    g.width(), g.height());
        return savePixmap(pm, base, m);
    }

    void note(const QString& shell, const QString& what, const QString& outcome) {
        QJsonObject n;
        n["shell"] = shell;
        n["what"] = what;
        n["outcome"] = outcome;
        notes.append(n);
    }
};

// Modal dialog watcher: captures each new modal dialog once it is visible, then rejects it.
class ModalWatcher : public QObject {
public:
    ModalWatcher(Capture& cap, QString shell) : cap_(cap), shell_(std::move(shell)) {
        timer_.setInterval(40);
        connect(&timer_, &QTimer::timeout, this, &ModalWatcher::poll);
    }
    void start(const QString& entry) {
        entry_ = entry;
        seen_.clear();
        handled_.clear();  // stack dialogs of different commands can reuse an address
        captured_.clear();
        timer_.start();
    }
    QStringList stop() {
        timer_.stop();
        return captured_;
    }

private:
    void poll() {
        QWidget* m = QApplication::activeModalWidget();
        if (!m) return;
        if (!seen_.contains(m)) {
            seen_.insert(m, 0);
            return;
        }
        if (++seen_[m] < 4) return;  // let it lay out and paint (about 160 ms)
        if (!handled_.contains(m)) {
            handled_.insert(m);
            const QString name = dialogName(m);
            QString adjust;
            if (auto* fd = qobject_cast<QFileDialog*>(m); fd && !g_neutralDir.isEmpty()) {
                // Privacy: the picker would show the person's profile folders; point it at an empty neutral folder.
                fd->setSidebarUrls({QUrl(QStringLiteral("file:"))});
                fd->setDirectory(g_neutralDir);
                settle(250);
                adjust = QStringLiteral("file picker pointed at an empty neutral folder and its sidebar limited to My Computer before capture (no personal folder names)");
            }
            cap_.grab(m, QStringLiteral("%1-dialog-%2").arg(shell_, name), shell_, QStringLiteral("dialog"), name,
                      QStringLiteral("opened by %1").arg(entry_), QStringLiteral("light"), QStringLiteral("dialog:%1").arg(name), adjust);
            captured_ << name;
        }
        if (auto* dlg = qobject_cast<QDialog*>(m)) dlg->done(QDialog::Rejected);
        else m->close();
    }
    Capture& cap_;
    QString shell_, entry_;
    QTimer timer_;
    QHash<QWidget*, int> seen_;
    QSet<QWidget*> handled_;
    QStringList captured_;
};

QString wsName(mg::shell::Workspace w) { return QString::fromLatin1(mg::shell::workspaceId(w).data(), int(mg::shell::workspaceId(w).size())); }
QString levelName(mg::shell::Level l) { return QString::fromLatin1(mg::shell::levelId(l).data(), int(mg::shell::levelId(l).size())); }

// Actions that open a dialog (inventory entries) plus the interactive versions/branch commands.
const char* const kDialogActions[] = {
    "actionCompose", "actionOpen", "actionSave", "actionExportBundle", "actionExportProductionMidi", "actionExportAssistant",
    "actionBackupNamed", "actionRestoreBackup", "actionExportArchive", "actionImportArchive", "actionBackupStatus",
    "actionSaveRecoveryCopy", "actionSwitchBranch", "actionRestoreVersion", "actionMergeFromBranch", "actionPromoteCandidate",
    "actionSearchHistory", "actionExtensions", "actionTranscriptControls", "actionGenerateExtension", "actionStorageCleanup",
    "actionKeyboardShortcuts", "actionKeyboardReference", "actionMidiDevices", "actionAbout",
};

// Panel buttons that open a file picker (captured, then rejected): (dock, button objectName or text).
struct PanelButton { const char* dock; const char* name; const char* text; };
const PanelButton kPanelButtons[] = {
    {"dockEvaluation", nullptr, "Export JSON..."},
    {"dockGenerators", "generatorExport", nullptr},
    {"instrumentPreviewDock", "fluidLibraryBrowse", nullptr},
    {"instrumentPreviewDock", "soundFontBrowse", nullptr},
    {"dockModels", nullptr, "Load key file..."},
};

struct RunResult { bool ok = true; QString error; };

RunResult runShell(Capture& cap, const QString& shellName, const QString& modelsDir, QTemporaryDir& tmp) {
    RunResult rr;
    const QString base = tmp.filePath(shellName);
    QDir().mkpath(base + QStringLiteral("/extensions"));
    mg::gui::MainWindow::Options o;
    o.settingsFile = base + QStringLiteral("/settings.ini");
    o.journalPath = base + QStringLiteral("/recovery.mgj");
    o.libraryPath = base + QStringLiteral("/library.sqlite");
    o.extensionDir = base + QStringLiteral("/extensions");
    if (!modelsDir.isEmpty()) o.manifestDir = modelsDir;
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.credentialStore = std::make_shared<MemoryStore>();
    o.credentialTarget = QStringLiteral("MidiGenesis/screenshot-inventory");
    o.midiInputPortFactory = [] { return std::unique_ptr<mg::qt::MidiInputPort>(new mg::qt::MockMidiInputPort()); };
    o.midiOutputPortFactory = [] { return std::unique_ptr<mg::qt::MidiOutputPort>(new mg::qt::MockMidiOutputPort()); };
    if (shellName == QStringLiteral("studio2")) {
        o.shell = QStringLiteral("studio2");
        o.workspaceDir = base + QStringLiteral("/song");  // a new, empty song workspace in the temporary folder
    }

    auto mw = std::make_unique<mg::gui::MainWindow>(o);
    mw->setRecoveryDecider([] { return false; });
    mw->setCloseDecider([] { return 1; });
    mw->setConsentPrompter([](const mg::qt::ConsentRequest&) { return mg::qt::ConsentScope::None; });
    mw->setWindowFlag(Qt::WindowStaysOnTopHint, true);  // screen grabs show this window, never another app
    mw->setAttribute(Qt::WA_ShowWithoutActivating);
    if (QScreen* s = QGuiApplication::primaryScreen()) {
        const QRect a = s->availableGeometry();
        const QSize size(qMin(1400, a.width() - 40), qMin(900, a.height() - 40));
        mw->setGeometry(a.x() + 20, a.y() + 30, size.width(), size.height());
    }
    mw->show();
    settle(600);
    if (!mw->findChildren<QNetworkAccessManager*>().isEmpty()) return {false, QStringLiteral("network object present")};

    const QStringList themes{QStringLiteral("light"), QStringLiteral("dark"), QStringLiteral("high-contrast")};
    auto* shell = mw->studioShell();
    if (shellName == QStringLiteral("studio2") && !shell) return {false, QStringLiteral("studio2 shell missing")};

    // 1. Window states in each theme.
    for (const QString& theme : themes) {
        mw->applyTheme(theme);
        settle(200);
        if (shell) {
            for (auto level : {mg::shell::Level::Simple, mg::shell::Level::Professional}) {
                shell->setLevel(level);
                for (auto ws : mg::shell::kWorkspaces) {
                    shell->switchTo(ws);
                    settle(150);
                    const QString state = QStringLiteral("workspace %1, level %2").arg(wsName(ws), levelName(level));
                    if (!cap.grab(mw.get(), QStringLiteral("studio2-window-%1-%2-%3").arg(wsName(ws), levelName(level), theme), shellName,
                                  QStringLiteral("window"), QStringLiteral("page:%1").arg(wsName(ws)), state, theme))
                        return {false, QStringLiteral("cannot grab %1").arg(state)};
                }
            }
            shell->switchTo(mg::shell::Workspace::Edit);
            settle(150);
            cap.screenGrab(mw.get(), QStringLiteral("studio2-screen-edit-professional-%1").arg(theme), shellName,
                           QStringLiteral("page:edit"), QStringLiteral("workspace edit, level professional"), theme);
        } else {
            if (!cap.grab(mw.get(), QStringLiteral("classic-window-%1").arg(theme), shellName, QStringLiteral("window"),
                          QStringLiteral("window"), QStringLiteral("classic studio as started"), theme))
                return {false, QStringLiteral("cannot grab classic window")};
            cap.screenGrab(mw.get(), QStringLiteral("classic-screen-%1").arg(theme), shellName, QStringLiteral("window"),
                           QStringLiteral("classic studio as started"), theme);
        }
    }
    mw->applyTheme(QStringLiteral("light"));
    settle(200);

    // 2. Every dock (light theme); tabbed docks also once per tab.
    if (shell) shell->setLevel(mg::shell::Level::Professional);
    const auto docks = mw->findChildren<QDockWidget*>(QString(), Qt::FindDirectChildrenOnly);
    for (auto* d : docks) {
        const QString name = d->objectName();
        QWidget* content = d->widget();
        if (auto* sa = qobject_cast<QScrollArea*>(content); sa && sa->widget()) content = sa->widget();
        const bool placeholder = shell && qobject_cast<QLabel*>(content) && !qobject_cast<QTabWidget*>(content);
        if (placeholder) {  // MG-399 consolidated dock: its panel moved into a merged dock tab (captured there)
            cap.note(shellName, QStringLiteral("dock:%1").arg(name), QStringLiteral("consolidated into a merged dock tab; captured as that tab"));
            continue;
        }
        d->show();
        d->raise();
        settle(150);
        cap.grab(d, QStringLiteral("%1-dock-%2").arg(shellName, name), shellName, QStringLiteral("dock"), QStringLiteral("dock:%1").arg(name),
                 d->windowTitle(), QStringLiteral("light"), QStringLiteral("dock:%1").arg(name));
        if (auto* tabs = qobject_cast<QTabWidget*>(content)) {
            for (int i = 0; i < tabs->count(); ++i) {
                tabs->setCurrentIndex(i);
                settle(200);
                const QString tab = tabs->widget(i)->property("mgTab").toString();
                const QString id = tab.isEmpty() ? QString::number(i) : tab;
                cap.grab(d, QStringLiteral("%1-dock-%2-tab-%3").arg(shellName, name, id), shellName, QStringLiteral("dock-tab"),
                         QStringLiteral("dock:%1/tab:%2").arg(name, id), QStringLiteral("%1 > %2").arg(d->windowTitle(), tabs->tabText(i)),
                         QStringLiteral("light"));
            }
            tabs->setCurrentIndex(0);
        }
    }

    // 3. Dialogs opened by menu actions (modal ones captured then rejected; non-modal ones captured then closed).
    ModalWatcher watcher(cap, shellName);
    QSet<QWidget*> before;
    for (auto* w : QApplication::topLevelWidgets()) before.insert(w);
    auto sweepNonModal = [&](const QString& entry) {
        QStringList names;
        for (auto* w : QApplication::topLevelWidgets()) {
            if (before.contains(w) || !w->isVisible() || !qobject_cast<QDialog*>(w)) continue;
            before.insert(w);
            settle(150);
            const QString name = dialogName(w);
            cap.grab(w, QStringLiteral("%1-dialog-%2").arg(shellName, name), shellName, QStringLiteral("dialog"), name,
                     QStringLiteral("opened by %1").arg(entry), QStringLiteral("light"), QStringLiteral("dialog:%1").arg(name));
            names << name;
            w->close();
            settle(60);
        }
        return names;
    };
    for (const char* an : kDialogActions) {
        auto* act = mw->findChild<QAction*>(QString::fromLatin1(an));
        const QString entry = QStringLiteral("action:%1").arg(QString::fromLatin1(an));
        if (!act) { cap.note(shellName, entry, QStringLiteral("action not present in this shell")); continue; }
        if (!act->isEnabled()) { cap.note(shellName, entry, QStringLiteral("action disabled in this state")); continue; }
        watcher.start(entry);
        act->trigger();
        settle(300);
        QStringList got = watcher.stop();
        got += sweepNonModal(entry);
        cap.note(shellName, entry, got.isEmpty() ? QStringLiteral("no dialog opened in this state") : QStringLiteral("captured: ") + got.join(QStringLiteral(", ")));
    }

    // 4. Panel buttons that open a file picker (classic docks; the picker is captured and rejected).
    if (!shell) {
        for (const auto& pb : kPanelButtons) {
            auto* d = mw->findChild<QDockWidget*>(QString::fromLatin1(pb.dock));
            const QString entry = QStringLiteral("dock:%1/%2").arg(QString::fromLatin1(pb.dock), QString::fromLatin1(pb.name ? pb.name : pb.text));
            if (!d) { cap.note(shellName, entry, QStringLiteral("dock not present")); continue; }
            QAbstractButton* b = nullptr;
            for (auto* c : d->findChildren<QAbstractButton*>()) {
                if ((pb.name && c->objectName() == QLatin1String(pb.name)) || (!pb.name && pb.text && c->text().remove(QLatin1Char('&')) == QLatin1String(pb.text))) { b = c; break; }
            }
            if (!b) { cap.note(shellName, entry, QStringLiteral("button not found")); continue; }
            if (!b->isEnabled()) { cap.note(shellName, entry, QStringLiteral("button disabled in this state (no song loaded)")); continue; }
            d->show();
            d->raise();
            watcher.start(entry);
            b->click();
            settle(300);
            QStringList got = watcher.stop();
            got += sweepNonModal(entry);
            cap.note(shellName, entry, got.isEmpty() ? QStringLiteral("no dialog opened in this state") : QStringLiteral("captured: ") + got.join(QStringLiteral(", ")));
        }

        // 5. Panel dialogs constructed directly (the same classes the panels open; nothing is sent or stored).
        {
            mg::qt::ConsentRequest r;
            r.providerName = QStringLiteral("example provider (screenshot only, never contacted)");
            r.destination = QStringLiteral("https://provider.example:443");
            r.dataCategories = mg::qt::defaultDataCategories();
            r.model = QStringLiteral("example-model");
            r.maxOutputTokensPerRequest = 1024;
            r.maxRequestsPerSession = 10;
            r.costNote = QStringLiteral("Billed by the provider per token to your account; estimate unknown");
            mg::gui::ConsentDialog dlg(r, mw.get());
            dlg.show();
            settle(250);
            cap.grab(&dlg, QStringLiteral("classic-dialog-ConsentDialog"), shellName, QStringLiteral("dialog"), QStringLiteral("ConsentDialog"),
                     QStringLiteral("constructed with an example request (as the provider panels open it)"), QStringLiteral("light"),
                     QStringLiteral("dialog:ConsentDialog"));
            dlg.done(QDialog::Rejected);
        }
        {
            mg::gui::PayloadInspectorDialog dlg(mw.get());
            dlg.show();
            settle(250);
            cap.grab(&dlg, QStringLiteral("classic-dialog-PayloadInspectorDialog"), shellName, QStringLiteral("dialog"),
                     QStringLiteral("PayloadInspectorDialog"), QStringLiteral("constructed without a renderer (as Provider studio opens it before a song)"),
                     QStringLiteral("light"), QStringLiteral("dialog:PayloadInspectorDialog"));
            dlg.done(QDialog::Rejected);
        }
    }

    if (!mw->findChildren<QNetworkAccessManager*>().isEmpty()) return {false, QStringLiteral("network object created")};
    // Close everything this run opened.
    for (auto* w : QApplication::topLevelWidgets())
        if (w != mw.get() && w->isVisible() && !before.contains(w)) w->close();
    mw->close();
    settle(200);
    mw.reset();
    settle(100);
    return rr;
}

}  // namespace

int main(int argc, char** argv) {
    QApplication::setAttribute(Qt::AA_DontUseNativeDialogs);  // Qt widget dialogs (capturable), never OS pickers
    QApplication app(argc, argv);
    QApplication::setApplicationName(QStringLiteral("MidiGenesis screenshot inventory"));
    QApplication::setOrganizationName(QStringLiteral("MidiGenesis screenshot inventory"));
    QString outDir, modelsDir;
    int timeoutS = 720;
    const QStringList args = app.arguments();
    for (int i = 1; i < args.size(); ++i) {
        const bool hasValue = i + 1 < args.size();
        if (args[i] == QStringLiteral("--out") && hasValue) outDir = args[++i];
        else if (args[i] == QStringLiteral("--models-dir") && hasValue) modelsDir = args[++i];
        else if (args[i] == QStringLiteral("--timeout-s") && hasValue) timeoutS = args[++i].toInt();
        else if (args[i] == QStringLiteral("--neutral-dir") && hasValue) g_neutralDir = args[++i];
        else { std::fprintf(stderr, "usage: screenshot_inventory --out DIR [--models-dir DIR] [--timeout-s N] [--neutral-dir DIR]\n"); return 2; }
    }
    if (outDir.isEmpty() || timeoutS <= 0) { std::fprintf(stderr, "usage: screenshot_inventory --out DIR [--models-dir DIR] [--timeout-s N] [--neutral-dir DIR]\n"); return 2; }
    if (QGuiApplication::platformName() == QStringLiteral("offscreen")) {
        std::fprintf(stderr, "ERROR the native screenshot inventory needs the windows platform (QT_QPA_PLATFORM is offscreen)\n");
        return 1;
    }
    qunsetenv(mg::qt::kDevKeyEnvironmentVariable);

    QTemporaryDir tmp;
    if (!tmp.isValid()) return 1;
    // Every QSettings (the studio's default-constructed ones and Qt's own file dialog state) goes to temporary INI files.
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, tmp.filePath(QStringLiteral("user-ini")));
    QSettings::setPath(QSettings::IniFormat, QSettings::SystemScope, tmp.filePath(QStringLiteral("system-ini")));

    QTimer watchdog;
    watchdog.setSingleShot(true);
    QObject::connect(&watchdog, &QTimer::timeout, [] {
        std::fprintf(stderr, "ERROR watchdog: the capture did not finish in time\n");
        std::fflush(stderr);
        std::_Exit(1);
    });
    watchdog.start(timeoutS * 1000);

    QDir().mkpath(outDir);
    Capture cap;
    cap.outDir = outDir;
    const QDateTime started = QDateTime::currentDateTimeUtc();
    QJsonArray errors;
    for (const QString shell : {QStringLiteral("studio2"), QStringLiteral("classic")}) {
        const RunResult r = runShell(cap, shell, modelsDir, tmp);
        if (!r.ok) errors.append(QStringLiteral("%1: %2").arg(shell, r.error));
    }

    QJsonObject root;
    root["schema_version"] = 1;
    root["generator"] = QStringLiteral("tests/tools/screenshot_inventory.cpp");
    root["captured_at_utc"] = started.toString(Qt::ISODate);
    root["platform"] = QGuiApplication::platformName();
    root["qt_version"] = QString::fromLatin1(qVersion());
    root["style"] = QApplication::style() ? QApplication::style()->name() : QString();
    const auto scheme = QGuiApplication::styleHints()->colorScheme();
    root["system_color_scheme"] = scheme == Qt::ColorScheme::Dark ? "dark" : scheme == Qt::ColorScheme::Light ? "light" : "unknown";
#ifdef _WIN32
    root["remote_session"] = GetSystemMetrics(SM_REMOTESESSION) != 0;
#else
    root["remote_session"] = false;
#endif
    if (QScreen* s = QGuiApplication::primaryScreen()) {
        QJsonObject sc;
        sc["logical_dpi"] = s->logicalDotsPerInch();
        sc["physical_dpi"] = s->physicalDotsPerInch();
        sc["device_pixel_ratio"] = s->devicePixelRatio();
        sc["width"] = s->geometry().width();
        sc["height"] = s->geometry().height();
        sc["depth"] = s->depth();
        root["screen"] = sc;
    }
    root["screens"] = static_cast<int>(QGuiApplication::screens().size());
    root["renderer"] = QStringLiteral("Qt Widgets raster paint engine (QWidget::grab renders the widget tree in software); screen grabs read the composited desktop");
    root["shots"] = cap.shots;
    root["notes"] = cap.notes;
    root["errors"] = errors;
    if (!writeFileAtomic(QDir(outDir).filePath(QStringLiteral("capture.json")), QJsonDocument(root).toJson(QJsonDocument::Indented))) return 1;
    std::printf("screenshot_inventory: platform=%s shots=%lld errors=%lld\n", qPrintable(QGuiApplication::platformName()),
                static_cast<long long>(cap.shots.size()), static_cast<long long>(errors.size()));
    return errors.isEmpty() ? 0 : 1;
}
