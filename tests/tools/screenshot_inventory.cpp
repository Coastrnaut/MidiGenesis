// screenshot_inventory: MG-302 / MG-431 / MG-609 native on-screen screenshot inventory of the live studio windows.
//
//   screenshot_inventory --out DIR [--timeout-s N] [--neutral-dir DIR] [--dry-run] [--round4-only]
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
// Writes DIR/*.png and DIR/capture.json (raw capture record; `mg_repo_check screenshot-inventory build` writes the manifest).
// A watchdog ends the process after --timeout-s seconds (default 720). Exit 0 ok, 1 error, 2 usage.
//
// MG-609 Round 4 pass (shell label "round4", Studio 2.0 windows): start screen, guided tour steps, Connect Claude dialog,
// announced offline fallback, connection status, local model offer, the four Studio pages in both levels, Review
// sections, every Panels tab anchor, command palette, Settings window sections, AI activity, contextual AI actions,
// AI song flow, composer session (MG-611 tools checkbox) and Roles role settings (cost note). Providers are MOCKS only:
// an in-memory credential store, a scripted Claude model-list port that fails ("connection refused (mock)") and a
// scripted local detection result (a mock loaded model, or no server). No socket is opened and no network object may
// exist at the end of a scenario.
//
// --dry-run forces the offscreen platform BEFORE the application starts (no window can appear on a desktop), walks the
// same states, writes no image and writes DIR/plan.json (the planned captures) instead of capture.json; the script's
// plan-check verifies it (CTest test_screenshot_inventory_plan). --round4-only runs only the Round 4 pass (tests).
#include "mg_test_main.h"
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
#include <QRegularExpression>
#include <QScreen>
#include <QScrollArea>
#include <QSet>
#include <QSettings>
#include <QStyle>
#include <QStyleHints>
#include <QTabWidget>
#include <QTemporaryDir>
#include <QThread>
#include <QThreadPool>
#include <QTimer>
#include <QWindow>
#include <cstdio>
#include <cstdlib>
#include <cstring>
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

#include <QCheckBox>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QToolBar>
#include <QToolButton>
#include <atomic>
#include <map>

#include "ai_activity_view.h"
#include "ai_connection.h"
#include "ai_song_flow.h"
#include "command_palette.h"
#include "composer_session.h"
#include "connect_claude_dialog.h"
#include "connection_status_indicator.h"
#include "consentdialog.h"
#include "context_ai_actions.h"
#include "guided_tour.h"
#include "mainwindow.h"
#include "midigenesis/ai/claude_connect.h"
#include "midigenesis/core/project.h"
#include "midigenesis/qt/local_detect.h"
#include "midigenesis/qt/midi_devices.h"
#include "midigenesis/shell/guided_tour.h"
#include "midigenesis/shell/ia_catalogue.h"
#include "midigenesis/shell/pages.h"
#include "midigenesis/shell/presentation.h"
#include "panels_tab.h"
#include "payload_inspector.h"
#include "role_config_panel.h"
#include "settings_window.h"
#include "start_screen.h"
#include "studio_pages.h"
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

// MG-3443: what Windows says about its own contrast theme. Read only: nothing here changes the setting.
struct ContrastReading {
    QString why;  // empty when it was read
    bool on = false;
    QString scheme;  // as Windows gives it; may be empty, a name or the path of a theme file
    bool operator==(const ContrastReading&) const = default;
};
ContrastReading readContrast(bool dryRun) {
    if (dryRun) return {QStringLiteral("offscreen dry run"), false, {}};
#ifdef _WIN32
    HIGHCONTRASTW hc{};
    hc.cbSize = sizeof(hc);
    if (!SystemParametersInfoW(SPI_GETHIGHCONTRAST, sizeof(hc), &hc, 0)) return {QStringLiteral("the system query failed"), false, {}};
    return {{}, (hc.dwFlags & HCF_HIGHCONTRASTON) != 0, hc.lpszDefaultScheme ? QString::fromWCharArray(hc.lpszDefaultScheme) : QString()};
#else
    return {QStringLiteral("not a Windows host"), false, {}};
#endif
}
// A name of Windows' own as it is, any other name as "custom" (it may be a person's own); never a path.
QString contrastSchemeName(const QString& given) {
    QString name = given.section(QRegularExpression(QStringLiteral("[\\\\/]")), -1).trimmed();
    if (name.endsWith(QStringLiteral(".theme"), Qt::CaseInsensitive)) name.chop(6);
    static const QStringList own = {"High Contrast Black", "High Contrast White", "High Contrast #1", "High Contrast #2", "Aquatic", "Desert",
                                    "Dusk", "Night sky", "hcblack", "hcwhite", "hc1", "hc2"};
    return own.contains(name, Qt::CaseInsensitive) ? name : QStringLiteral("custom");
}
// The record of a run from the reading before its first shot and the one after its last.
QJsonObject contrastRecord(const ContrastReading& before, const ContrastReading& after) {
    const QString why = !before.why.isEmpty()  ? before.why
                        : !after.why.isEmpty() ? after.why
                        : before == after      ? QString()
                                               : QStringLiteral("the Windows contrast state changed during the run");
    QJsonObject o;
    o["observed"] = why.isEmpty();
    o["on"] = why.isEmpty() ? QJsonValue(before.on) : QJsonValue();
    o["scheme"] = why.isEmpty() && before.on && !before.scheme.isEmpty() ? QJsonValue(contrastSchemeName(before.scheme)) : QJsonValue();
    o["source"] = why.isEmpty() ? QStringLiteral("SPI_GETHIGHCONTRAST") : QStringLiteral("unavailable");
    if (!why.isEmpty()) o["reason"] = why;
    return o;
}
// The dry run asks the rules above with fixed readings; a wrong answer is a tool error, which the plan check refuses.
QStringList contrastRuleProblems() {
    const ContrastReading off{{}, false, "High Contrast Black"}, black{{}, true, "High Contrast Black"}, own{{}, true, "Pat's theme"},
        file{{}, true, "C:\\Windows\\resources\\Ease of Access Themes\\hcwhite.theme"}, unnamed{{}, true, {}}, failed{"the system query failed", false, {}};
    struct Case {
        const char* what;
        ContrastReading before, after;
        bool observed;
        QJsonValue on, scheme;
        QString reason;
    };
    const QJsonValue none;
    const Case cases[] = {
        {"off", off, off, true, false, none, {}},
        {"on", black, black, true, true, "High Contrast Black", {}},
        {"a person's own name", own, own, true, true, "custom", {}},
        {"a theme file", file, file, true, true, "hcwhite", {}},
        {"no name", unnamed, unnamed, true, true, none, {}},
        {"changed", off, black, false, none, none, "the Windows contrast state changed during the run"},
        {"another scheme", black, own, false, none, none, "the Windows contrast state changed during the run"},
        {"failed after", black, failed, false, none, none, "the system query failed"},
    };
    QStringList out;
    for (const Case& c : cases) {
        const QJsonObject r = contrastRecord(c.before, c.after);
        if (r["observed"].toBool() != c.observed || r["on"] != c.on || r["scheme"] != c.scheme || r["reason"].toString() != c.reason)
            out << QStringLiteral("contrast rule: ") + QString::fromLatin1(c.what);
    }
    return out;
}

bool g_dryRun = false;       // MG-609: offscreen walk, planned captures only (no image written)
double g_settleScale = 1.0;  // settle delays are shortened in the dry-run

void settle(int ms = 120) {
    QElapsedTimer t;
    t.start();
    const qint64 limit = static_cast<qint64>(ms * g_settleScale);
    while (t.elapsed() < limit) {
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
        if (g_dryRun) {  // planned capture: the state was reached and rendered, nothing is written
            meta["file"] = file;
            meta["planned"] = true;
            meta["platform"] = QGuiApplication::platformName();
            meta["width"] = pm.width();
            meta["height"] = pm.height();
            shots.append(meta);
            return true;
        }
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
        if (g_dryRun) {  // the offscreen screen has no composited pixels: plan the capture only
            QJsonObject m;
            m["shell"] = shell;
            m["kind"] = QStringLiteral("window-screen");
            m["subject"] = subject;
            m["state"] = state;
            m["theme"] = theme;
            m["method"] = QStringLiteral("QScreen::grabWindow() of the on-screen window area (planned)");
            return savePixmap(QPixmap(top->frameGeometry().size()), base, m);
        }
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

    // MG-609: a live widget with Round 4 tags (r4_surface, catalogue_id) already in `meta`.
    bool grabWith(QWidget* w, const QString& base, QJsonObject meta) {
        if (!w) return false;
        QApplication::processEvents();
        meta["method"] = QStringLiteral("QWidget::grab() of the live widget of a window shown on the desktop");
        meta["on_screen"] = w->window()->isVisible();
        const qreal dpr = w->window()->windowHandle() ? w->window()->windowHandle()->devicePixelRatio() : w->devicePixelRatioF();
        meta["window_device_pixel_ratio"] = dpr;
        if (w->screen()) meta["screen_logical_dpi"] = w->screen()->logicalDotsPerInch();
        return savePixmap(w->grab(), base, meta);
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

RunResult runShell(Capture& cap, const QString& shellName, QTemporaryDir& tmp) {
    RunResult rr;
    const QString base = tmp.filePath(shellName);
    QDir().mkpath(base + QStringLiteral("/extensions"));
    mg::gui::MainWindow::Options o;
    o.settingsFile = base + QStringLiteral("/settings.ini");
    o.journalPath = base + QStringLiteral("/recovery.mgj");
    o.libraryPath = base + QStringLiteral("/library.sqlite");
    o.extensionDir = base + QStringLiteral("/extensions");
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

// ---- MG-609 Round 4 pass --------------------------------------------------------------------------------------------

// In-memory credential store for the Round 4 scenarios (the Connect Claude result needs a key to be held for the run);
// forgotten when the process ends, never Windows Credential Manager.
class R4MemoryStore : public mg::qt::CredentialStore {
public:
    std::optional<QString> read(const QString& t) const override {
        auto it = items_.find(t);
        return it == items_.end() ? std::nullopt : std::optional<QString>(it->second);
    }
    Result<bool> write(const QString& t, const QString& s) override {
        items_[t] = s;
        return true;
    }
    Result<bool> remove(const QString& t) override { return items_.erase(t) > 0; }
    QString backendName() const override { return QStringLiteral("screenshot-inventory memory store (mock, in memory only)"); }

private:
    std::map<QString, QString> items_;
};

// Scripted MOCK Claude model list: every page request fails with "connection refused"; nothing is contacted.
class R4FailingModels : public mg::ai::ClaudeModelsPort {
public:
    mg::ai::ModelsPageResponse fetchPage(const std::string&, const std::string&, const std::atomic<bool>&) override {
        return {mg::ai::makeFailure(mg::ai::FailureKind::Network, "provider.network", "connection refused (mock)"), {}};
    }
    bool isMock() const override { return true; }
};

// Scripted MOCK local detection: a loaded mock model, or no server. Never probes a port.
mg::qt::LocalDetectResult mockDetect(const mg::qt::LocalDetectOptions& o, bool found) {
    mg::qt::LocalDetectResult r;
    r.trigger = o.trigger;
    r.detail = QStringLiteral("scripted mock detection (no connection)");
    if (!found) {
        r.state = mg::qt::DetectState::NoServer;
        return r;
    }
    mg::qt::LocalModelFacts f;
    f.id = QStringLiteral("example/mock-local-model");
    f.displayName = QStringLiteral("Mock local model (screenshot)");
    f.type = QStringLiteral("llm");
    f.chat = true;
    f.loaded = true;
    f.loadedKnown = true;
    f.loadedContextTokens = 32768;
    f.maxContextTokens = 131072;
    f.toolUse = true;
    f.baseUrl = mg::qt::detectBaseUrl(mg::qt::kLmStudioDefaultPort);
    f.source = mg::qt::ListSource::NativeV1;
    r.models = {f};
    r.offer = mg::qt::LocalModelOffer{mg::qt::offerLabel(f), f, mg::qt::deriveLocalParameters(f)};
    r.state = mg::qt::DetectState::Found;
    return r;
}

template <class T>
T* waitVisible(int ms = 6000) {
    QElapsedTimer t;
    t.start();
    while (t.elapsed() < ms) {
        for (QWidget* top : QApplication::topLevelWidgets()) {
            if (auto* hit = qobject_cast<T*>(top); hit && hit->isVisible()) return hit;
            for (auto* c : top->findChildren<T*>())
                if (c->isVisible()) return c;
        }
        QApplication::processEvents(QEventLoop::AllEvents, 20);
        QThread::msleep(5);
    }
    return nullptr;
}

bool waitFor(const std::function<bool()>& cond, int ms) {
    QElapsedTimer t;
    t.start();
    while (t.elapsed() < ms) {
        if (cond()) return true;
        QApplication::processEvents(QEventLoop::AllEvents, 20);
        QThread::msleep(5);
    }
    return cond();
}

QJsonObject r4meta(const QString& kind, const QString& subject, const QString& state, const QString& surface,
                   const QString& catalogueId = {}) {
    QJsonObject m;
    m["shell"] = QStringLiteral("round4");
    m["kind"] = kind;
    m["subject"] = subject;
    m["state"] = state;
    if (!surface.isEmpty()) m["r4_surface"] = surface;
    if (!catalogueId.isEmpty()) m["catalogue_id"] = catalogueId;
    return m;
}

struct Round4 {
    Capture& cap;
    QTemporaryDir& tmp;
    QStringList errors;
    int windows = 0;
    const QStringList themes{QStringLiteral("light"), QStringLiteral("dark"), QStringLiteral("high-contrast")};

    void fail(const QString& what) {
        errors << what;
        cap.note(QStringLiteral("round4"), what, QStringLiteral("not reached"));
    }

    std::unique_ptr<mg::gui::MainWindow> window(bool localFound, bool withSong) {
        const QString base = tmp.filePath(QStringLiteral("round4-%1").arg(++windows));
        QDir().mkpath(base + QStringLiteral("/extensions"));
        mg::gui::MainWindow::Options o;
        o.settingsFile = base + QStringLiteral("/settings.ini");
        o.journalPath = base + QStringLiteral("/recovery.mgj");
        o.libraryPath = base + QStringLiteral("/library.sqlite");
        o.extensionDir = base + QStringLiteral("/extensions");
        o.autosaveMs = 0;
        o.audioDevice = false;
        o.credentialStore = std::make_shared<R4MemoryStore>();
        o.credentialTarget = QStringLiteral("MidiGenesis/screenshot-inventory");
        o.midiInputPortFactory = [] { return std::unique_ptr<mg::qt::MidiInputPort>(new mg::qt::MockMidiInputPort()); };
        o.midiOutputPortFactory = [] { return std::unique_ptr<mg::qt::MidiOutputPort>(new mg::qt::MockMidiOutputPort()); };
        o.shell = QStringLiteral("studio2");
        o.workspaceDir = base + QStringLiteral("/song");
        auto mw = std::make_unique<mg::gui::MainWindow>(o);
        mw->setRecoveryDecider([] { return false; });
        mw->setCloseDecider([] { return 1; });
        mw->setConsentPrompter([](const mg::qt::ConsentRequest&) { return mg::qt::ConsentScope::None; });
        auto runner = [localFound](const mg::qt::LocalDetectOptions& opt, const std::atomic<bool>&) { return mockDetect(opt, localFound); };
        if (auto* conn = mg::gui::findStudioAiConnection(mw.get())) {
            auto models = std::make_shared<R4FailingModels>();
            conn->setModelsPortFactory([models] { return models; });
            conn->setDetectRunner(runner);
            conn->setLocalLookAsk([] { return true; });  // MG-2576: the person allows the look for a local model
        } else {
            fail(QStringLiteral("studio AI connection missing (mock seams not installed)"));
        }
        if (auto* wiring = mw->findChild<mg::gui::AiConnectionWiring*>(QStringLiteral("aiConnectionWiring"))) wiring->setDetectRunner(runner);
        if (QScreen* s = QGuiApplication::primaryScreen()) {
            const QRect a = s->availableGeometry();
            const QSize size(qMin(1400, a.width() - 40), qMin(900, a.height() - 40));
            mw->setGeometry(a.x() + 20, a.y() + 30, size.width(), size.height());
        }
        mw->show();
        settle(600);
        if (withSong) {  // a two-note fixture so pages show a song (written for this run, not copied music)
            mg::Composition c;
            c.title = "Screenshot song";
            c.tracks.resize(2);
            for (int t = 0; t < 2; ++t) {
                c.tracks[t].name = "Track " + std::to_string(t + 1);
                mg::Note n;
                n.start = 480 * t;
                n.duration = 480;
                n.pitch = 60 + t * 4;
                c.tracks[t].notes.push_back(n);
            }
            mw->document()->setComposition(c, QStringLiteral("Screenshot song"));
            settle(300);
        }
        if (!mw->studioShell()) fail(QStringLiteral("studio2 shell missing"));
        return mw;
    }

    // One capture per theme (all three or light only); the theme is applied application-wide by the window.
    void themed(mg::gui::MainWindow* mw, QWidget* w, const QString& base, QJsonObject meta, bool allThemes) {
        if (!w) return;
        const QStringList list = allThemes ? themes : QStringList{QStringLiteral("light")};
        for (const QString& theme : list) {
            if (allThemes) {
                mw->applyTheme(theme);
                settle(200);
            }
            meta["theme"] = theme;
            if (!cap.grabWith(w, allThemes ? QStringLiteral("%1-%2").arg(base, theme) : base, meta))
                fail(QStringLiteral("cannot grab %1 (%2)").arg(base, theme));
        }
        if (allThemes) {
            mw->applyTheme(QStringLiteral("light"));
            settle(150);
        }
    }

    void closeNewTopLevels(const QSet<QWidget*>& before, mg::gui::MainWindow* mw, const QString& entry) {
        QStringList closed;
        for (QWidget* w : QApplication::topLevelWidgets()) {
            if (w == mw || before.contains(w) || !w->isVisible()) continue;
            closed << dialogName(w);
            if (auto* d = qobject_cast<QDialog*>(w)) d->done(QDialog::Rejected);
            else w->close();
        }
        settle(100);
        if (!closed.isEmpty()) cap.note(QStringLiteral("round4"), entry, QStringLiteral("also opened and closed (rejected): ") + closed.join(QStringLiteral(", ")));
    }

    bool noNetwork(mg::gui::MainWindow* mw, const QString& scenario) {
        if (mw->findChildren<QNetworkAccessManager*>().isEmpty()) return true;
        fail(QStringLiteral("%1: network object present").arg(scenario));
        return false;
    }

    void finish(std::unique_ptr<mg::gui::MainWindow>& mw, const QSet<QWidget*>& before) {
        // Background work started by the scenario (scripted detection, key check) reports to the window: let it end
        // and deliver its results before the window goes away.
        QThreadPool::globalInstance()->waitForDone(10000);
        settle(200);
        closeNewTopLevels(before, mw.get(), QStringLiteral("end of scenario"));
        mw->close();
        settle(200);
        mw.reset();
        settle(100);
    }

    // Scenario A: start screen, guided tour, Connect Claude (local detection: mock no server), announced fallback,
    // connection status.
    void connectionScenario() {
        QSet<QWidget*> before;
        for (auto* w : QApplication::topLevelWidgets()) before.insert(w);
        auto mw = window(false, false);
        auto* sh = mw->studioShell();
        if (!sh) return;
        std::fprintf(stderr, "round4: start screen\n");
        QPointer<mg::gui::StartScreenDialog> start = sh->openStartScreen();
        settle(400);
        if (!start) {
            fail(QStringLiteral("start screen did not open"));
            finish(mw, before);
            return;
        }
        themed(mw.get(), start, QStringLiteral("round4-dialog-start-screen"),
               r4meta(QStringLiteral("r4-dialog"), QStringLiteral("start screen"), QStringLiteral("offer pending: no song open, nothing contacted"),
                      QStringLiteral("start_screen"), QStringLiteral("page:start")),
               true);
        std::fprintf(stderr, "round4: guided tour\n");
        if (QPointer<mg::gui::GuidedTourDialog> tour = sh->openGuidedTour()) {
            settle(300);
            themed(mw.get(), tour, QStringLiteral("round4-dialog-guided-tour-step-1"),
                   r4meta(QStringLiteral("r4-dialog"), QStringLiteral("guided tour step 1"), QStringLiteral("Help > Guided tour, step 1"),
                          QStringLiteral("guided_tour"), QStringLiteral("dialog:GuidedTourDialog")),
                   true);
            for (std::size_t step = 2; step <= mg::shell::kTourStepCount && tour; ++step) {
                tour->goNext();
                settle(200);
                themed(mw.get(), tour, QStringLiteral("round4-step-guided-tour-step-%1").arg(step),
                       r4meta(QStringLiteral("r4-step"), QStringLiteral("guided tour step %1").arg(step),
                              QStringLiteral("Help > Guided tour, step %1 of %2").arg(step).arg(mg::shell::kTourStepCount), QStringLiteral("guided_tour"),
                              QStringLiteral("dialog:GuidedTourDialog")),
                       false);
            }
            if (tour) tour->reject();
            settle(150);
        } else {
            fail(QStringLiteral("guided tour did not open"));
        }
        std::fprintf(stderr, "round4: connect claude\n");
        if (!start) {
            fail(QStringLiteral("start screen closed before Compose with AI"));
            finish(mw, before);
            return;
        }
        start->composeAiButton()->click();
        QPointer<mg::gui::ConnectClaudeDialog> dlg = waitVisible<mg::gui::ConnectClaudeDialog>();
        if (!dlg) {
            fail(QStringLiteral("Connect Claude dialog did not open after Compose with AI (mock detection: no server)"));
            finish(mw, before);
            return;
        }
        settle(300);
        themed(mw.get(), dlg, QStringLiteral("round4-dialog-connect-claude"),
               r4meta(QStringLiteral("r4-dialog"), QStringLiteral("Connect Claude"),
                      QStringLiteral("after Compose with AI; mock local detection found no server; key empty, nothing sent"),
                      QStringLiteral("connect_claude")),
               true);
        if (auto* key = dlg->findChild<QLineEdit*>(QStringLiteral("connectClaudeKey"))) {
            key->setText(QStringLiteral("sk-ant-api03-fake-screenshot-key-0000000000000000"));  // fake; the port is a mock
            std::fprintf(stderr, "round4: mock connect\n");
            dlg->startConnect();
            if (!waitFor([start] { return start && start->announcementLabel()->isVisible(); }, 10000))
                fail(QStringLiteral("offline fallback announcement not shown after the mock connection failure"));
            settle(300);
            if (dlg && dlg->isVisible()) {
                cap.grabWith(dlg, QStringLiteral("round4-dialog-connect-claude-result"),
                             [] {
                                 auto m = r4meta(QStringLiteral("r4-dialog"), QStringLiteral("Connect Claude result"),
                                                 QStringLiteral("after Connect with a fake key: mock model list refused the connection"),
                                                 QStringLiteral("connect_claude"));
                                 m["theme"] = QStringLiteral("light");
                                 return m;
                             }());
                dlg->reject();
                settle(150);
            }
        } else {
            fail(QStringLiteral("Connect Claude key field not found"));
        }
        if (!start) {
            fail(QStringLiteral("start screen closed after the mock connection failure"));
            finish(mw, before);
            return;
        }
        themed(mw.get(), start, QStringLiteral("round4-dialog-start-screen-fallback"),
               r4meta(QStringLiteral("r4-dialog"), QStringLiteral("start screen with the announced fallback"),
                      QStringLiteral("after the mock connection failure: offline fallback announced"), QStringLiteral("connection_status"),
                      QStringLiteral("page:start")),
               true);
        std::fprintf(stderr, "round4: compose offline\n");
        start->composeOfflineButton()->click();
        settle(400);
        if (auto* indicator = mw->findChild<mg::gui::ConnectionStatusIndicator*>()) {
            themed(mw.get(), indicator, QStringLiteral("round4-indicator-connection-status"),
                   r4meta(QStringLiteral("r4-indicator"), QStringLiteral("connection status"),
                          QStringLiteral("status bar after the mock failure and Compose offline: ") + indicator->text(), QStringLiteral("connection_status")),
                   false);
            themed(mw.get(), mw.get(), QStringLiteral("round4-window-after-fallback"),
                   r4meta(QStringLiteral("r4-window"), QStringLiteral("window after the fallback"),
                          QStringLiteral("Create page after Compose offline; status bar shows the connection state"), QStringLiteral("connection_status")),
                   false);
        } else {
            fail(QStringLiteral("connection status indicator not found"));
        }
        noNetwork(mw.get(), QStringLiteral("connection scenario"));
        finish(mw, before);
    }

    // Scenario B: local model offer (mock detection: a loaded mock model).
    void localOfferScenario() {
        QSet<QWidget*> before;
        for (auto* w : QApplication::topLevelWidgets()) before.insert(w);
        auto mw = window(true, false);
        auto* sh = mw->studioShell();
        if (!sh) return;
        QPointer<mg::gui::StartScreenDialog> start = sh->openStartScreen();
        settle(300);
        if (!start) {
            fail(QStringLiteral("start screen did not open (local offer scenario)"));
            finish(mw, before);
            return;
        }
        start->composeAiButton()->click();
        if (QPointer<mg::gui::LocalModelOfferDialog> offer = waitVisible<mg::gui::LocalModelOfferDialog>()) {
            settle(300);
            themed(mw.get(), offer, QStringLiteral("round4-dialog-local-model-offer"),
                   r4meta(QStringLiteral("r4-dialog"), QStringLiteral("local model offer"),
                          QStringLiteral("after Compose with AI; mock detection reported a loaded mock model; nothing sent"),
                          QStringLiteral("local_offer")),
                   true);
            if (offer) offer->reject();
            settle(150);
        } else {
            fail(QStringLiteral("local model offer did not open (mock detection: found)"));
        }
        if (start) start->reject();
        settle(150);
        noNetwork(mw.get(), QStringLiteral("local offer scenario"));
        finish(mw, before);
    }

    // Scenario C: main window surfaces with a song open.
    void mainScenario() {
        QSet<QWidget*> before;
        for (auto* w : QApplication::topLevelWidgets()) before.insert(w);
        auto mw = window(false, true);
        auto* sh = mw->studioShell();
        if (!sh) return;
        using mg::shell::Workspace;
        struct PageShot { Workspace ws; const char* surface; const char* catalogue; const char* name; };
        const PageShot pages[] = {{Workspace::Compose, "page_create", "page:compose", "create"},
                                  {Workspace::Edit, "page_edit", "page:edit", "edit"},
                                  {Workspace::Arrange, "page_arrange", "page:arrange", "arrange"},
                                  {Workspace::Analyze, "page_review", "page:analyze", "review"},
                                  {Workspace::History, "page_review", "page:history", "review-history"}};
        for (const QString& theme : themes) {
            mw->applyTheme(theme);
            settle(200);
            for (auto level : {mg::shell::Level::Simple, mg::shell::Level::Professional}) {
                sh->setLevel(level);
                for (const auto& p : pages) {
                    if (!sh->switchTo(p.ws)) {
                        fail(QStringLiteral("cannot switch to %1").arg(QString::fromLatin1(p.name)));
                        continue;
                    }
                    settle(150);
                    auto m = r4meta(QStringLiteral("r4-page"), QStringLiteral("page:%1").arg(QString::fromLatin1(p.name)),
                                    QStringLiteral("Studio page %1, level %2, song open").arg(QString::fromLatin1(p.name), levelName(level)),
                                    QString::fromLatin1(p.surface), QString::fromLatin1(p.catalogue));
                    m["theme"] = theme;
                    m["level"] = levelName(level);
                    if (!cap.grabWith(mw.get(), QStringLiteral("round4-page-%1-%2-%3").arg(QString::fromLatin1(p.name), levelName(level), theme), m))
                        fail(QStringLiteral("cannot grab page %1").arg(QString::fromLatin1(p.name)));
                }
                if (theme == QStringLiteral("light")) {
                    auto m = r4meta(QStringLiteral("r4-indicator"), QStringLiteral("level switch"), QStringLiteral("header Professional switch, level %1").arg(levelName(level)),
                                    QStringLiteral("level_switch"), QStringLiteral("area:levelToggle"));
                    m["theme"] = theme;
                    cap.grabWith(sh->levelToggle(), QStringLiteral("round4-indicator-level-switch-%1").arg(levelName(level)), m);
                }
            }
        }
        mw->applyTheme(QStringLiteral("light"));
        settle(200);
        sh->setLevel(mg::shell::Level::Professional);
        // Review sections (Professional shows every section).
        if (auto* sp = sh->studioPages()) {
            sh->switchTo(Workspace::Analyze);
            settle(150);
            for (const QString& id : sp->reviewSectionIds()) {
                if (!sp->showReviewSection(id)) {
                    cap.note(QStringLiteral("round4"), QStringLiteral("review:%1").arg(id), QStringLiteral("section not shown in this state"));
                    continue;
                }
                settle(150);
                themed(mw.get(), mw.get(), QStringLiteral("round4-section-review-%1").arg(id),
                       r4meta(QStringLiteral("r4-section"), QStringLiteral("review:%1").arg(id), QStringLiteral("Review page, section %1, Professional").arg(id),
                              QStringLiteral("page_review")),
                       false);
            }
        } else {
            fail(QStringLiteral("Studio pages missing"));
        }
        // Panels tab: three themes with the first anchor open, then every anchor (light).
        if (sh->showTopTab(mg::shell::TopTab::Panels)) {
            mg::gui::PanelsTab* panels = sh->panelsTab();
            const auto anchors = panels->anchors();
            if (!anchors.empty() && panels->open(anchors.front().id)) {
                settle(200);
                themed(mw.get(), panels, QStringLiteral("round4-panels-tab"),
                       r4meta(QStringLiteral("r4-panels-group"), QStringLiteral("Panels tab"),
                              QStringLiteral("Panels tab, first anchor open: ") + anchors.front().id, QStringLiteral("panels_tab"),
                              QStringLiteral("area:studioPanelsTabs")),
                       true);
            } else {
                fail(QStringLiteral("Panels tab has no anchor to open"));
            }
            for (const auto& a : anchors) {
                if (!panels->open(a.id)) {
                    cap.note(QStringLiteral("round4"), QStringLiteral("panels:%1").arg(a.id), QStringLiteral("anchor did not open in this state"));
                    continue;
                }
                settle(150);
                auto m = r4meta(QStringLiteral("r4-panel"), QStringLiteral("panels:%1/%2").arg(a.group, a.id),
                                QStringLiteral("Panels tab > %1 > %2").arg(a.group, a.name), QStringLiteral("panels_tab"), a.id);
                m["panels_group"] = a.group;
                m["theme"] = QStringLiteral("light");
                cap.grabWith(panels, QStringLiteral("round4-panel-%1").arg(a.id), m);
            }
            panels->returnAll();
            sh->showTopTab(mg::shell::TopTab::Studio);
            settle(200);
        } else {
            fail(QStringLiteral("Panels tab did not open"));
        }
        // Command palette (Ctrl+K).
        if (mg::gui::CommandPalette* palette = mw->commandPalette()) {
            palette->open();
            settle(250);
            themed(mw.get(), palette, QStringLiteral("round4-dialog-command-palette"),
                   r4meta(QStringLiteral("r4-dialog"), QStringLiteral("command palette"), QStringLiteral("Ctrl+K, empty query"),
                          QStringLiteral("command_palette"), QStringLiteral("dialog:CommandPalette")),
                   true);
            palette->hide();
            settle(100);
        } else {
            fail(QStringLiteral("command palette missing"));
        }
        // Settings window (Ctrl+,): first section in three themes, then every section.
        if (auto* act = mw->findChild<QAction*>(QStringLiteral("actionSettings"))) {
            act->trigger();
            settle(300);
            if (mg::gui::SettingsWindow* sw = mg::gui::settingsWindowFor(mw.get()); sw && sw->isVisible()) {
                themed(mw.get(), sw, QStringLiteral("round4-dialog-settings"),
                       r4meta(QStringLiteral("r4-dialog"), QStringLiteral("Settings window"), QStringLiteral("Ctrl+, first section"),
                              QStringLiteral("settings_window"), QStringLiteral("dialog:SettingsWindow")),
                       true);
                for (const auto& sec : mg::shell::iaCatalogue().settingsSections) {
                    const QString id = QString::fromStdString(sec.id);
                    if (!sw->openSection(id)) {
                        fail(QStringLiteral("Settings section %1 did not open").arg(id));
                        continue;
                    }
                    settle(250);
                    themed(mw.get(), sw, QStringLiteral("round4-section-settings-%1").arg(id),
                           r4meta(QStringLiteral("r4-section"), QStringLiteral("settings:%1").arg(id),
                                  QStringLiteral("Settings window, section %1 (mock local detection: no server)").arg(QString::fromStdString(sec.name)),
                                  QStringLiteral("settings_window"), QStringLiteral("dialog:SettingsWindow")),
                           false);
                }
                sw->close();
                settle(150);
            } else {
                fail(QStringLiteral("Settings window did not open"));
            }
        } else {
            fail(QStringLiteral("actionSettings missing"));
        }
        // AI activity view (opened from its status bar button).
        if (auto* button = mw->findChild<mg::gui::AiActivityButton*>()) {
            button->click();
            settle(250);
            auto* activity = mw->findChild<mg::gui::AiActivityView*>();
            if (activity && activity->isVisible()) {
                themed(mw.get(), activity, QStringLiteral("round4-panel-ai-activity"),
                       r4meta(QStringLiteral("r4-panel"), QStringLiteral("AI activity"), QStringLiteral("opened from its status bar button: ") + activity->summaryText(),
                              QStringLiteral("ai_activity")),
                       false);
            } else {
                fail(QStringLiteral("AI activity view not visible after its button"));
            }
            themed(mw.get(), button, QStringLiteral("round4-indicator-ai-activity-button"),
                   r4meta(QStringLiteral("r4-indicator"), QStringLiteral("AI activity button"), QStringLiteral("status bar button"), QStringLiteral("ai_activity")), false);
        } else {
            fail(QStringLiteral("AI activity button missing"));
        }
        // Contextual AI actions: toolbar and the editor context menu.
        sh->switchTo(Workspace::Edit);
        settle(200);
        if (auto* toolbar = mw->findChild<QToolBar*>(QStringLiteral("toolbarAiActions"))) {
            toolbar->show();
            settle(150);
            themed(mw.get(), toolbar, QStringLiteral("round4-panel-ai-actions-toolbar"),
                   r4meta(QStringLiteral("r4-panel"), QStringLiteral("contextual AI actions toolbar"), QStringLiteral("Edit page, toolbar shown"),
                          QStringLiteral("context_ai_actions"), QStringLiteral("area:aiActionKeys")),
                   false);
        } else {
            fail(QStringLiteral("contextual AI actions toolbar missing"));
        }
        auto* ctx = mw->findChild<mg::gui::ContextAiActions*>();
        const auto editors = ctx ? ctx->editors() : std::vector<QWidget*>{};
        if (ctx && !editors.empty()) {
            if (QMenu* menu = ctx->buildMenu(editors.front())) {
                menu->popup(mw->mapToGlobal(mw->rect().center()));
                settle(250);
                themed(mw.get(), menu, QStringLiteral("round4-menu-ai-actions"),
                       r4meta(QStringLiteral("r4-menu"), QStringLiteral("contextual AI actions menu"),
                              QStringLiteral("context menu of the first attached editor (") + shortClass(editors.front()) + QStringLiteral(")"),
                              QStringLiteral("context_ai_actions"), QStringLiteral("area:aiActionKeys")),
                       false);
                menu->close();
                settle(100);
            } else {
                fail(QStringLiteral("contextual AI actions menu not built"));
            }
        } else {
            cap.note(QStringLiteral("round4"), QStringLiteral("contextual AI actions menu"), QStringLiteral("no attached editor in this state; toolbar captured only"));
        }
        // AI song flow (File > Compose with AI); the connection flow may open its own dialogs, which are closed.
        sh->switchTo(Workspace::Compose);
        settle(150);
        QSet<QWidget*> beforeFlow;
        for (auto* w : QApplication::topLevelWidgets()) beforeFlow.insert(w);
        if (auto* act = mw->findChild<QAction*>(QStringLiteral("actionComposeWithAi"))) {
            act->trigger();
            settle(400);
            closeNewTopLevels(beforeFlow, mw.get(), QStringLiteral("action:actionComposeWithAi"));
            auto* tabs = mw->findChild<QTabWidget*>(QStringLiteral("composerTabs"));
            if (auto* flowPanel = mw->findChild<mg::gui::AiSongFlowPanel*>()) {
                if (tabs) tabs->setCurrentIndex(tabs->indexOf(flowPanel));
                settle(200);
                themed(mw.get(), flowPanel, QStringLiteral("round4-panel-ai-song-flow"),
                       r4meta(QStringLiteral("r4-panel"), QStringLiteral("AI song flow"), QStringLiteral("File > Compose with AI, Brief step"),
                              QStringLiteral("ai_song_flow"), QStringLiteral("tab:dockComposer/ai_song")),
                       false);
            } else {
                fail(QStringLiteral("AI song flow panel missing"));
            }
            // Composer session with the MG-611 tools checkbox.
            if (auto* session = mw->findChild<mg::gui::ComposerSessionPanel*>()) {
                if (tabs)
                    for (int i = 0; i < tabs->count(); ++i)
                        if (tabs->widget(i) == session || tabs->widget(i)->isAncestorOf(session)) tabs->setCurrentIndex(i);
                QString toolsState = QStringLiteral("tools checkbox disabled in this state");
                if (session->toolsCheck() && session->toolsCheck()->isEnabled()) {
                    session->toolsCheck()->setChecked(true);
                    toolsState = QStringLiteral("tools checkbox on");
                }
                settle(200);
                themed(mw.get(), session, QStringLiteral("round4-panel-composer-session"),
                       r4meta(QStringLiteral("r4-panel"), QStringLiteral("composer session"), QStringLiteral("AI composer > Session, ") + toolsState,
                              QStringLiteral("composer_tools"), QStringLiteral("tab:dockComposer/session")),
                       false);
            } else {
                fail(QStringLiteral("composer session panel missing"));
            }
        } else {
            fail(QStringLiteral("actionComposeWithAi missing"));
        }
        // Roles panel: role settings with the tools cost note.
        if (auto* act = mw->findChild<QAction*>(QStringLiteral("actionShowRoleSettings"))) {
            act->trigger();
            settle(250);
            if (auto* roles = waitVisible<mg::gui::RoleConfigPanel>(3000)) {
                themed(mw.get(), roles, QStringLiteral("round4-panel-roles-settings"),
                       r4meta(QStringLiteral("r4-panel"), QStringLiteral("Roles role settings"), QStringLiteral("role settings with the tools cost note"),
                              QStringLiteral("roles_cost_note"), QStringLiteral("tab:dockRoles/settings")),
                       false);
            } else {
                fail(QStringLiteral("Roles role settings not visible"));
            }
        } else {
            fail(QStringLiteral("actionShowRoleSettings missing"));
        }
        noNetwork(mw.get(), QStringLiteral("main scenario"));
        finish(mw, before);
    }

    void run() {
        std::fprintf(stderr, "round4: connection scenario\n");
        connectionScenario();
        std::fprintf(stderr, "round4: local offer scenario\n");
        localOfferScenario();
        std::fprintf(stderr, "round4: main scenario\n");
        mainScenario();
        std::fprintf(stderr, "round4: done (%lld errors)\n", static_cast<long long>(errors.size()));
    }
};

}  // namespace

MG_TEST_MAIN_ARGS(screenshot_inventory, int argc, char** argv) {
    // MG-609: the dry-run must never show a window, so the offscreen platform is chosen before the application exists.
    for (int i = 1; i < argc; ++i)
        if (std::strcmp(argv[i], "--dry-run") == 0) g_dryRun = true;
    if (g_dryRun) {
        qputenv("QT_QPA_PLATFORM", "offscreen");
        g_settleScale = 0.25;
    }
    QApplication::setAttribute(Qt::AA_DontUseNativeDialogs);  // Qt widget dialogs (capturable), never OS pickers
    QApplication app(argc, argv);
    QApplication::setApplicationName(QStringLiteral("MidiGenesis screenshot inventory"));
    QApplication::setOrganizationName(QStringLiteral("MidiGenesis screenshot inventory"));
    QString outDir;
    int timeoutS = 720;
    bool round4Only = false;
    const char* usage = "usage: screenshot_inventory --out DIR [--timeout-s N] [--neutral-dir DIR] [--dry-run] [--round4-only]\n";
    const QStringList args = app.arguments();
    for (int i = 1; i < args.size(); ++i) {
        const bool hasValue = i + 1 < args.size();
        if (args[i] == QStringLiteral("--out") && hasValue) outDir = args[++i];
        else if (args[i] == QStringLiteral("--timeout-s") && hasValue) timeoutS = args[++i].toInt();
        else if (args[i] == QStringLiteral("--neutral-dir") && hasValue) g_neutralDir = args[++i];
        else if (args[i] == QStringLiteral("--dry-run")) continue;  // handled before the application started
        else if (args[i] == QStringLiteral("--round4-only")) round4Only = true;
        else { std::fprintf(stderr, "%s", usage); return 2; }
    }
    if (outDir.isEmpty() || timeoutS <= 0) { std::fprintf(stderr, "%s", usage); return 2; }
    if (g_dryRun && QGuiApplication::platformName() != QStringLiteral("offscreen")) {
        std::fprintf(stderr, "ERROR the dry-run runs only on the offscreen platform (got %s); nothing was shown\n", qPrintable(QGuiApplication::platformName()));
        return 1;
    }
    if (!g_dryRun && QGuiApplication::platformName() == QStringLiteral("offscreen")) {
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
    const ContrastReading contrastBefore = readContrast(g_dryRun);
    Capture cap;
    cap.outDir = outDir;
    const QDateTime started = QDateTime::currentDateTimeUtc();
    QJsonArray errors;
    if (!round4Only) {
        for (const QString& shell : {QStringLiteral("studio2"), QStringLiteral("classic")}) {
            const RunResult r = runShell(cap, shell, tmp);
            if (!r.ok) errors.append(QStringLiteral("%1: %2").arg(shell, r.error));
        }
    }
    {  // MG-609 Round 4 pass
        Round4 r4{cap, tmp};
        r4.run();
        for (const QString& e : r4.errors) errors.append(QStringLiteral("round4: %1").arg(e));
    }

    const ContrastReading contrastAfter = readContrast(g_dryRun);
    if (g_dryRun)
        for (const QString& e : contrastRuleProblems()) errors.append(e);

    QJsonObject root;
    root["schema_version"] = 1;
    root["mode"] = g_dryRun ? QStringLiteral("dry-run") : QStringLiteral("capture");
    root["passes"] = round4Only ? QJsonArray{QStringLiteral("round4")} : QJsonArray{QStringLiteral("studio2"), QStringLiteral("classic"), QStringLiteral("round4")};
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
    root["studio_themes"] = QJsonArray{"dark", "high-contrast", "light"};  // MG-3443: what the studio applied
    root["os_contrast"] = contrastRecord(contrastBefore, contrastAfter);   // and, apart from it, what Windows had on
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
    const QString recordName = g_dryRun ? QStringLiteral("plan.json") : QStringLiteral("capture.json");
    if (!writeFileAtomic(QDir(outDir).filePath(recordName), QJsonDocument(root).toJson(QJsonDocument::Indented))) return 1;
    for (const auto& e : errors) std::fprintf(stderr, "ERROR %s\n", qPrintable(e.toString()));
    std::printf("screenshot_inventory: mode=%s platform=%s shots=%lld errors=%lld\n", g_dryRun ? "dry-run" : "capture",
                qPrintable(QGuiApplication::platformName()), static_cast<long long>(cap.shots.size()), static_cast<long long>(errors.size()));
    return errors.isEmpty() ? 0 : 1;
}
