// ux_baseline: MG-314 usability baseline. Automated measurement, not user research.
//
//   ux_baseline --plan PLAN.mgl [--runs N] [--json OUT.json] [--only J1/novice]
//
// Replays the MG-303 journeys J1..J6 (novice and experienced plans, tools/repo_check/data/ux/task-analysis.md) on the real
// mg::gui::MainWindow with synthetic QTest input: menu-bar titles and menu items are clicked, shortcuts and mnemonics
// are sent as key events, panel controls are clicked or typed into and modal dialogs are answered by handlers that
// run inside the dialog's own event loop. Every plan runs in a fresh window with temporary settings, journal, library,
// extension and output folders, an empty in-memory credential store, no audio device and no network. Preconditions
// are prepared before timing starts. For every step the tool records the input it delivered (clicks, pointing
// gestures, button presses, key chords, keystrokes incl. modifiers, typed characters), dialogs that opened, and the
// target's discoverability when the step starts. Each plan ends with an oracle that decides completed / not_possible /
// script_error, and is timed with QElapsedTimer. Five MG-303 failure points are replayed as probes.
// Exit codes: 0 ok, 1 script error / unstable counts / network object / path leak, 2 usage or not offscreen.
#include "mg_test_main.h"
#include <QAbstractButton>
#include <QAction>
#include <QApplication>
#include <QProgressDialog>
#include <QCheckBox>
#include <QClipboard>
#include <QComboBox>
#include <QDeadlineTimer>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDir>
#include <QDirIterator>
#include <QDockWidget>
#include <QElapsedTimer>
#include <QFile>
#include <QFileDialog>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QNetworkAccessManager>
#include <QPlainTextEdit>
#include <QPointer>
#include <QPushButton>
#include <QSettings>
#include <QShortcut>
#include <QSpinBox>
#include <QStackedWidget>
#include <QStatusBar>
#include <QSysInfo>
#include <QTabBar>
#include <QTabWidget>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QThread>
#include <QTimer>
#include <QtTest>
#include <cmath>
#include <cstdio>
#include <deque>
#include <functional>
#include <memory>
#include <optional>

#include "mainwindow.h"
#include "simple_compose_page.h"
#include "studio_shell.h"
#include "midigenesis/core/project.h"
#include "midigenesis/core/score.h"
#include "midigenesis/mgl/transaction.h"
#include "midigenesis/orchestration/workbench.h"

namespace {

using mg::Result;

class MemoryStore : public mg::qt::CredentialStore {
public:
    std::optional<QString> read(const QString&) const override { return std::nullopt; }
    Result<bool> write(const QString&, const QString&) override { return false; }
    Result<bool> remove(const QString&) override { return false; }
    QString backendName() const override { return QStringLiteral("ux-baseline memory store (empty)"); }
};

QString clean(QString s) {
    s.replace(QStringLiteral("&&"), QStringLiteral("\x01"));
    s.remove(QLatin1Char('&'));
    s.replace(QStringLiteral("\x01"), QStringLiteral("&"));
    return s.simplified();
}

int noteCount(const mg::Composition& c) {
    int n = 0;
    for (const auto& t : c.tracks) n += static_cast<int>(t.notes.size());
    return n;
}

struct Counts {
    int steps = 0, primary = 0, clicks = 0, points = 0, buttonPresses = 0, commandKeys = 0, textKeys = 0, klmKeys = 0, dialogs = 0;
    void add(const Counts& o) {
        steps += o.steps; primary += o.primary; clicks += o.clicks; points += o.points; buttonPresses += o.buttonPresses;
        commandKeys += o.commandKeys; textKeys += o.textKeys; klmKeys += o.klmKeys; dialogs += o.dialogs;
    }
    QJsonObject json() const {
        return {{"steps", steps}, {"primary", primary}, {"clicks", clicks}, {"points", points}, {"button_presses", buttonPresses},
                {"command_keys", commandKeys}, {"text_keys", textKeys}, {"klm_keys", klmKeys}, {"dialogs", dialogs}};
    }
};

struct StepRec {
    QString id, method;
    QStringList refs;
    bool primary = false;
    Counts c;
    QString gestures;
    QJsonObject disc;
    QString assist;
    QJsonObject json() const {
        return {{"id", id}, {"refs", QJsonArray::fromStringList(refs)}, {"method", method}, {"primary", primary},
                {"counts", c.json()}, {"gestures", gestures}, {"discoverability", disc}, {"assist", assist}};
    }
};

struct PlanRun {
    QString journey, level, outcome = QStringLiteral("completed"), evidence;
    std::deque<StepRec> steps;
    QStringList errors;
    double elapsedMs = 0, setupMs = 0;
    QJsonArray stepsJson() const {
        QJsonArray a;
        for (const auto& s : steps) a.append(s.json());
        return a;
    }
    Counts totals() const {
        Counts t;
        for (const auto& s : steps) t.add(s.c);
        return t;
    }
};

// Docks that a View-menu command shows (MainWindow::buildMenus); every other dock has no menu entry (MG-302 gap G1).
QString viewMenuActionFor(const QString& dock) {
    if (dock == QStringLiteral("dockComposerWorkbench")) return QStringLiteral("actionComposerWorkbench");
    if (dock == QStringLiteral("instrumentPreviewDock")) return QStringLiteral("actionInstrumentPreview");
    return {};
}

class Harness : public QObject {
public:
    explicit Harness(QString planText) : planText_(std::move(planText)) {
        poll_.setInterval(5);
        connect(&poll_, &QTimer::timeout, this, [this] { pollModal(); });
        poll_.start();
        qApp->installEventFilter(this);
    }

    QJsonArray runAll(int runs, const QString& only, bool* stable);
    // MG-394: `--shell studio2` replays only the Studio 2.0 first-song journey S1/simple (fresh song workspace per
    // run as the project-setup precondition). The classic journeys and their committed baseline are unchanged.
    void setStudio2(bool on) { studio2_ = on; }
    bool studio2() const { return studio2_; }
    QJsonArray probes();

protected:
    bool eventFilter(QObject* o, QEvent* e) override {
        if (e->type() == QEvent::Show && run_) {
            auto* d = qobject_cast<QDialog*>(o);
            // A progress dialog shows only when work outlasts its minimum duration (host load, a cold first run):
            // it is not a decision, so it is not counted (pollModal ignores it for the same reason).
            if (d && d->isWindow() && !qobject_cast<QProgressDialog*>(d)) {
                if (cur_) ++cur_->c.dialogs;
                else ++pendingDialogs_;  // opened by the studio itself (startup recovery prompt): goes to the step answering it
            }
        }
        return false;
    }

private:
    QString planText_;
    QTimer poll_;
    PlanRun* run_ = nullptr;
    StepRec* cur_ = nullptr;
    QElapsedTimer timer_;
    bool timing_ = false;
    bool inHandler_ = false;
    int pendingDialogs_ = 0;
    QPointer<QWidget> lastModal_;
    std::deque<std::function<void(QWidget*)>> handlers_;
    std::unique_ptr<QTemporaryDir> tmp_;
    std::unique_ptr<mg::gui::MainWindow> mw_;
    bool studio2_ = false;

    // ------------------------------------------------------------------ window lifecycle
    mg::gui::MainWindow::Options options() const {
        mg::gui::MainWindow::Options o;
        o.settingsFile = tmp_->filePath(QStringLiteral("settings.ini"));
        o.journalPath = tmp_->filePath(QStringLiteral("recovery.mgj"));
        o.libraryPath = tmp_->filePath(QStringLiteral("library.sqlite"));
        o.extensionDir = tmp_->filePath(QStringLiteral("extensions"));
        o.autosaveMs = 0;
        o.audioDevice = false;
        o.credentialStore = std::make_shared<MemoryStore>();
        o.credentialTarget = QStringLiteral("MidiGenesis/ux-baseline");
        if (studio2_) {  // MG-394: project setup = a fresh song workspace folder, opened with the window
            o.shell = QStringLiteral("studio2");
            o.workspaceDir = tmp_->filePath(QStringLiteral("song"));
        }
        return o;
    }
    mg::gui::MainWindow& openWindow(bool injectRecovery = true) {
        mw_ = std::make_unique<mg::gui::MainWindow>(options());
        if (injectRecovery) mw_->setRecoveryDecider([] { return false; });
        mw_->setCloseDecider([] { return 1; });
        mw_->setConsentPrompter([](const mg::qt::ConsentRequest&) { return mg::qt::ConsentScope::None; });
        // offscreen platform only (checked in main): show() maps the window without putting anything on a desktop
        mw_->show();
        mw_->activateWindow();
        if (!QTest::qWaitForWindowActive(mw_.get(), 2000)) fail(QStringLiteral("window did not become active"));
        settle();
        return *mw_;
    }
    void closeWindow() {
        if (!mw_) return;
        if (auto* s = mw_->composerSession()) waitUntil([s] { return !s->isRunning(); });
        if (!mw_->findChildren<QNetworkAccessManager*>().isEmpty()) fail(QStringLiteral("a network object exists"));
        mw_->close();
        mw_.reset();
        settle();
    }
    // Each pass first applies every pending layout request, so a snapshot never sees a shown widget whose layout has
    // not run yet (empty visible region). On a loaded CI runner, five plain processEvents passes were not always enough.
    static void settle() {
        for (int i = 0; i < 5; ++i) {
            QCoreApplication::sendPostedEvents(nullptr, QEvent::LayoutRequest);
            QCoreApplication::processEvents();
        }
        QCoreApplication::sendPostedEvents(nullptr, QEvent::LayoutRequest);
        QCoreApplication::processEvents();
    }
    bool waitUntil(const std::function<bool()>& f, int ms = 30000) {
        QDeadlineTimer dl(ms);
        while (!f()) {
            if (dl.hasExpired()) return false;
            QTest::qWait(5);
        }
        return true;
    }
    QString outDir() const { return tmp_->filePath(QStringLiteral("out")); }
    void fail(const QString& why) {
        if (!run_) return;
        run_->outcome = QStringLiteral("script_error");
        run_->errors << why;
    }

    // ------------------------------------------------------------------ steps and discoverability
    void begin(const char* id, QStringList refs, const char* method, bool primary, QObject* target, bool allowAssist = true) {
        if (!timing_) { timer_.start(); timing_ = true; }
        run_->steps.push_back({});
        StepRec& s = run_->steps.back();
        s.id = QString::fromLatin1(id);
        s.refs = std::move(refs);
        s.method = QString::fromLatin1(method);
        s.primary = primary;
        s.c.steps = 1;
        s.c.primary = primary ? 1 : 0;
        s.c.dialogs = pendingDialogs_;
        pendingDialogs_ = 0;
        cur_ = &s;
        // The snapshot follows a wait loop (idle(), waitUntil) as often as a click: a refresh queued from the composer's
        // worker can arrive in that loop, move focus (a disabled focus button hands it on, and the panel's scroll area
        // scrolls to the new focus widget) and post layout requests that one qWait pass leaves pending. Settling first
        // makes every snapshot see finished layouts and scroll positions, as click() and the other inputs already do
        // (CI run of 678af281a4: J4 run 3 saw sessionProposals with an empty visible region at N3, run 1 did not).
        settle();
        // After a menu or dialog the main window is inactive on the offscreen platform (see reactivate). Without this, now and
        // then no widget had the focus at J3 N4; the tab click then did not scroll the panel, and N5 to N12 saw other controls.
        reactivate();
        settle();
        s.disc = discover(target);
        if (allowAssist && s.disc.value("hidden").toBool()) {
            s.assist = ensureVisible(qobject_cast<QWidget*>(target));
            settle();
        }
    }
    bool inTopMenu(QAction* a) const {
        if (!mw_) return false;
        for (QAction* top : mw_->menuBar()->actions())
            if (top->menu() && top->menu()->actions().contains(a)) return true;
        return false;
    }
#ifdef Q_OS_MACOS
    // MAC-TEST-010: the letter after a single '&' (QKeySequence::mnemonic() is always empty on macOS).
    static int accessKeyOf(const QString& t) {
        for (qsizetype i = 0; i + 1 < t.size(); ++i) {
            if (t[i] != QLatin1Char('&')) continue;
            if (t[i + 1] == QLatin1Char('&')) { ++i; continue; }
            return t[i + 1].toUpper().unicode();
        }
        return 0;
    }
#endif
    QJsonObject discover(QObject* t) {
        QJsonObject d{{"visible", false}, {"via_menu", false}, {"hidden", false}, {"accessible_name", false}, {"shortcut", false}};
        if (auto* a = qobject_cast<QAction*>(t)) {
            const bool menu = inTopMenu(a);
            d["visible"] = menu;
            d["via_menu"] = menu;
            d["accessible_name"] = !clean(a->text()).isEmpty();
            d["shortcut"] = !a->shortcut().isEmpty();
        } else if (auto* m = qobject_cast<QMenu*>(t)) {
            d["visible"] = mw_ && mw_->menuBar()->isVisible();
            d["via_menu"] = true;
            d["accessible_name"] = !clean(m->title()).isEmpty();
#ifdef Q_OS_MACOS
            d["shortcut"] = accessKeyOf(m->title()) != 0;
#else
            d["shortcut"] = !QKeySequence::mnemonic(m->title()).isEmpty();
#endif
        } else if (auto* w = qobject_cast<QWidget*>(t)) {
            const bool shown = w->isVisible() && !w->visibleRegion().isEmpty();
            d["visible"] = shown;
            d["hidden"] = !w->isVisible();
            d["accessible_name"] = !w->accessibleName().trimmed().isEmpty() || (qobject_cast<QDockWidget*>(w) && !w->windowTitle().isEmpty());
            QDockWidget* dock = qobject_cast<QDockWidget*>(w);
            for (QWidget* p = w; p && !dock; p = p->parentWidget()) dock = qobject_cast<QDockWidget*>(p);
            d["via_menu"] = dock && !viewMenuActionFor(dock->objectName()).isEmpty();
            bool key = !w->findChildren<QShortcut*>().isEmpty();
            if (auto* b = qobject_cast<QAbstractButton*>(w)) key = key || !b->shortcut().isEmpty();
            d["shortcut"] = key;
        }
        return d;
    }
    // Raises the closed/unraised dock or switches the tab that hides w; returns what was done (empty: nothing needed).
    QString ensureVisible(QWidget* w) {
        if (!w || w->isVisible()) return {};
        QStringList done;
        for (QWidget* p = w; p; p = p->parentWidget()) {
            if (auto* stack = qobject_cast<QStackedWidget*>(p->parentWidget())) {
                if (auto* tabs = qobject_cast<QTabWidget*>(stack->parentWidget()); tabs && tabs->currentWidget() != p) {
                    done << QStringLiteral("switched %1 to tab '%2'").arg(tabs->objectName(), clean(tabs->tabText(tabs->indexOf(p))));
                    tabs->setCurrentWidget(p);
                }
            }
            if (auto* dock = qobject_cast<QDockWidget*>(p); dock && (!dock->isVisible() || dock->visibleRegion().isEmpty())) {
                dock->show();
                dock->raise();
                done.prepend(QStringLiteral("raised dock %1").arg(dock->objectName()));
            }
        }
        return done.join(QStringLiteral("; "));
    }

    // ------------------------------------------------------------------ input (QTest, S432)
    void click(QWidget* w, QPoint p = QPoint(-1, -1)) {
        if (p.x() < 0) p = w->rect().center();
        cur_->c.clicks += 1; cur_->c.points += 1; cur_->c.buttonPresses += 2; cur_->gestures += QStringLiteral("PBB");
        QTest::mouseClick(w, Qt::LeftButton, Qt::NoModifier, p);
        settle();
    }
    void dclick(QWidget* w, QPoint p) {
        cur_->c.clicks += 2; cur_->c.points += 1; cur_->c.buttonPresses += 4; cur_->gestures += QStringLiteral("PBBBB");
        QTest::mouseDClick(w, Qt::LeftButton, Qt::NoModifier, p);
        settle();
    }
    void chord(QWidget* w, Qt::Key key, Qt::KeyboardModifiers mods = Qt::NoModifier) {
        reactivate();
        int k = 1;
        for (auto m : {Qt::ControlModifier, Qt::AltModifier, Qt::ShiftModifier}) k += mods.testFlag(m) ? 1 : 0;
        cur_->c.commandKeys += 1; cur_->c.klmKeys += k; cur_->gestures += QString(k, QLatin1Char('K'));
        QTest::keyClick(w, key, mods);
        settle();
    }
    void type(QWidget* w, const QString& text) {
        int k = 0;
        for (QChar ch : text) k += ch.isUpper() ? 2 : 1;  // Shift is its own keystroke (S431)
        cur_->c.textKeys += static_cast<int>(text.size()); cur_->c.klmKeys += k; cur_->gestures += QString(k, QLatin1Char('K'));
        QTest::keyClicks(w, text);
        settle();
    }
    // The offscreen platform does not hand activation back to the main window when a modal dialog closes (a desktop
    // window manager does). Without an active window no shortcut matches, so the harness restores it; not counted.
    void reactivate() {
        if (!mw_ || QApplication::activeModalWidget() || QApplication::activePopupWidget() || QApplication::activeWindow()) return;
        mw_->activateWindow();
        (void)QTest::qWaitForWindowActive(mw_.get(), 1000);
    }
    QWidget* keyTarget() {
        reactivate();
        if (QWidget* p = QApplication::activePopupWidget()) return p;
        if (QWidget* f = QApplication::focusWidget()) return f;
        return mw_.get();
    }
    QMenu* topMenu(const QString& objectNameOfAction) const {
        for (QAction* top : mw_->menuBar()->actions())
            if (top->menu())
                for (QAction* a : top->menu()->actions())
                    if (a->objectName() == objectNameOfAction) return top->menu();
        return nullptr;
    }
    QMenu* menuTitled(const QString& title) const {
        for (QAction* top : mw_->menuBar()->actions())
            if (top->menu() && clean(top->text()) == title) return top->menu();
        return nullptr;
    }
    QAction* action(const char* name) const { return mw_->findChild<QAction*>(QString::fromLatin1(name)); }
    // Clicks the menu-bar title (opens the popup).
    void openMenu(QMenu* m) {
        QMenuBar* bar = mw_->menuBar();
        click(bar, bar->actionGeometry(m->menuAction()).center());
        if (!waitUntil([m] { return m->isVisible(); }, 2000)) fail(QStringLiteral("menu %1 did not open").arg(clean(m->title())));
    }
    void clickItem(QMenu* m, QAction* a) {
        click(m, m->actionGeometry(a).center());
    }

    // ------------------------------------------------------------------ modal dialogs
    void expectDialog(std::function<void(QWidget*)> h) { handlers_.push_back(std::move(h)); }
    void pollModal() {
        QWidget* w = QApplication::activeModalWidget();
        if (!w || inHandler_ || w == lastModal_.data()) return;
        // Progress dialogs appear only when work outlasts their minimum duration (host load); not a decision.
        if (qobject_cast<QProgressDialog*>(w)) return;
        lastModal_ = w;
        if (handlers_.empty()) {
            fail(QStringLiteral("unexpected dialog %1 '%2'").arg(QString::fromLatin1(w->metaObject()->className()), w->windowTitle()));
            if (auto* d = qobject_cast<QDialog*>(w)) d->done(QDialog::Rejected);
            return;
        }
        auto h = std::move(handlers_.front());
        handlers_.pop_front();
        inHandler_ = true;
        h(w);
        inHandler_ = false;
    }
    // Non-native QFileDialog: the dialog opens in the run's output folder (documented assumption), the name is typed.
    void answerSaveDialog(QWidget* w, const char* id, QStringList refs) {
        auto* fd = qobject_cast<QFileDialog*>(w);
        begin(id, std::move(refs), "dialog", true, w);
        if (!fd) { fail(QStringLiteral("save dialog expected")); return; }
        fd->setDirectory(outDir());
        settle();
        auto* name = fd->findChild<QLineEdit*>(QStringLiteral("fileNameEdit"));
        if (!name) { fail(QStringLiteral("file name field missing")); fd->reject(); return; }
        click(name);
        type(name, QStringLiteral("song"));
        chord(name, Qt::Key_Return);
    }
    void answerDirectoryDialog(QWidget* w, const char* id, QStringList refs) {
        auto* fd = qobject_cast<QFileDialog*>(w);
        begin(id, std::move(refs), "dialog", true, w);
        if (!fd) { fail(QStringLiteral("folder dialog expected")); return; }
        fd->setDirectory(outDir());
        settle();
        auto* box = fd->findChild<QDialogButtonBox*>();
        QPushButton* ok = box ? box->button(QDialogButtonBox::Open) : nullptr;
        if (!ok && box) ok = box->button(QDialogButtonBox::Save);
        if (!ok && box)
            for (auto* b : box->buttons())
                if (box->buttonRole(b) == QDialogButtonBox::AcceptRole) ok = qobject_cast<QPushButton*>(b);
        if (!ok) { fail(QStringLiteral("folder dialog has no accept button")); fd->reject(); return; }
        click(ok);
    }

    // ------------------------------------------------------------------ preconditions
    mg::Composition song(std::uint64_t seed = 5) const {
        mg::gen::ComposeRequest r;
        r.preset = "synthwave";
        r.form = "intro:4,verse:8,chorus:8,outro:4";
        r.seed = seed;
        auto c = mg::gen::composeSong(r);
        return c ? c.value() : mg::Composition{};
    }
    std::string fingerprint() const { return mg::orch::wb::fingerprint(mw_->document()->comp()); }

    // ------------------------------------------------------------------ journeys
    void j1(bool novice);
    void j2(bool novice);
    void j3(bool novice);
    void j4(bool novice);
    void j5(bool novice);
    void j6(bool novice);
    void s1();  // MG-394 Studio 2.0 first song (Simple mode)
    void runPlan(const QString& journey, bool novice, PlanRun& out);
};

void Harness::j1(bool novice) {
    auto& mw = *mw_;
    const QString prompt = QStringLiteral("calm piano in c");
    QAction* compose = action("actionCompose");
    expectDialog([&, novice](QWidget* w) {
        auto* wiz = qobject_cast<QDialog*>(w);
        auto* text = w->findChild<QPlainTextEdit*>();
        const QStringList promptRef{QStringLiteral("control:CompositionWizard/wizardPrompt")};
        begin(novice ? "N3" : "E2", promptRef, "typing", false, text);
        click(text);
        type(text, prompt);
        if (novice) {
            QPushButton* apply = nullptr;
            for (auto* b : w->findChildren<QPushButton*>())
                if (clean(b->text()) == QStringLiteral("Apply prompt")) apply = b;
            begin("N4", {QStringLiteral("control:CompositionWizard/QPushButton:Apply prompt")}, "button", true, apply);
            if (apply) click(apply); else fail(QStringLiteral("Apply prompt missing"));
            begin("N5", {QStringLiteral("control:CompositionWizard/QComboBox:Genre"), QStringLiteral("control:CompositionWizard/QSpinBox:Tempo (BPM)"),
                         QStringLiteral("control:CompositionWizard/QSpinBox:Duration (seconds)")}, "view", false, w->findChild<QComboBox*>());
        }
        auto* box = w->findChild<QDialogButtonBox*>();
        QPushButton* ok = box ? box->button(QDialogButtonBox::Ok) : nullptr;
        begin(novice ? "N6" : "E3", {QStringLiteral("control:CompositionWizard/QPushButton:OK")}, "button", true, ok);
        if (ok) click(ok); else { fail(QStringLiteral("OK missing")); wiz->reject(); }
    });
    if (novice) {
        QMenu* gen = topMenu(QStringLiteral("actionCompose"));
        begin("N1", {QStringLiteral("menu:Generate")}, "menu", false, gen);
        openMenu(gen);
        begin("N2", {QStringLiteral("action:actionCompose")}, "menu", true, compose);
        clickItem(gen, compose);
        begin("N7", {QStringLiteral("dock:dockJobs"), QStringLiteral("control:dockJobs/QTableWidget:Jobs")}, "view", false,
              mw.findChild<QDockWidget*>(QStringLiteral("dockJobs")), false);
    } else {
        begin("E1", {QStringLiteral("action:actionCompose")}, "shortcut", true, compose);
        chord(keyTarget(), Qt::Key_G, Qt::ControlModifier);
    }
    if (!waitUntil([&] { return noteCount(mw.document()->comp()) > 0; })) fail(QStringLiteral("compose job did not finish"));
    if (novice) begin("N8", {QStringLiteral("control:central/timeline"), QStringLiteral("control:central/pianoRoll")}, "view", false, mw.timeline());
    QAction* play = action("actionPlay");
    if (novice) {
        QMenu* t = topMenu(QStringLiteral("actionPlay"));
        begin("N9", {QStringLiteral("menu:Transport"), QStringLiteral("action:actionPlay")}, "menu", true, play);
        openMenu(t);
        clickItem(t, play);
    } else {
        mw.pianoRoll()->setFocus();  // the result is on screen; the experienced user is in the editor
        begin("E4", {QStringLiteral("action:actionPlay")}, "shortcut", true, play);
        chord(keyTarget(), Qt::Key_Space);
    }
    const bool played = mw.player()->isPlaying();
    QAction* save = action("actionSave");
    expectDialog([&, novice](QWidget* w) {
        answerSaveDialog(w, novice ? "N11" : "E6", {QStringLiteral("dialog:QFileDialog:Save project")});
    });
    if (novice) {
        QMenu* f = topMenu(QStringLiteral("actionSave"));
        begin("N10", {QStringLiteral("menu:File"), QStringLiteral("action:actionSave")}, "menu", true, save);
        openMenu(f);
        clickItem(f, save);
    } else {
        begin("E5", {QStringLiteral("action:actionSave")}, "shortcut", true, save);
        chord(keyTarget(), Qt::Key_S, Qt::ControlModifier);
    }
    const QString path = mw.document()->path();
    const bool saved = !path.isEmpty() && QFileInfo::exists(path) && !mw.document()->dirty();
    bool loads = false;
    if (saved) {
        mg::gui::StudioDocument probe;
        loads = probe.load(path).ok() && noteCount(probe.comp()) == noteCount(mw.document()->comp());
    }
    if (!played) fail(QStringLiteral("playback did not start"));
    if (!saved || !loads) fail(QStringLiteral("project was not saved and reloaded"));
    run_->evidence = QStringLiteral("%1 notes composed; transport started without an audio device; project '%2' saved and reloaded")
                         .arg(noteCount(mw.document()->comp())).arg(QFileInfo(path).fileName());
}

void Harness::j2(bool novice) {
    auto& mw = *mw_;
    mg::gui::StudioDocument* doc = mw.document();
    mw.trackPanel()->setFocus();
    const auto& tracks = doc->comp().tracks;
    if (tracks.size() < 2) { fail(QStringLiteral("precondition: need two tracks")); return; }
    const mg::StableId second = tracks[1].id;
    auto* tp = mw.trackPanel();
    if (novice) begin("N1", {QStringLiteral("dock:dockTracks")}, "view", false, mw.findChild<QDockWidget*>(QStringLiteral("dockTracks")));
    begin(novice ? "N2" : "E1", {QStringLiteral("control:dockTracks/trackPanel")}, "selection", true, tp);
    click(tp->viewport(), tp->visualItemRect(tp->item(1, 0)).center());
    if (mw.pianoRoll()->track() != second) fail(QStringLiteral("track switch did not reach the piano roll"));
    // add a note where the second track has none (high register, first beat)
    auto* roll = mw.pianoRoll();
    const int before = noteCount(doc->comp());
    begin(novice ? "N3" : "E2", {QStringLiteral("control:central/pianoRoll")}, "selection", true, roll);
    const QPointF cell = roll->notePos(roll->snap(), 100);
    dclick(roll, (cell + QPointF(2, 2)).toPoint());
    const bool added = noteCount(doc->comp()) == before + 1;
    if (!added) fail(QStringLiteral("double-click did not add a note: %1").arg(roll->lastError()));
    QString chordFrom, chordTo;
    if (novice) {
        auto* ce = mw.chordEditor();
        begin("N4", {QStringLiteral("control:dockChords/chordEditor")}, "selection", true, ce);
        settle();
        QTableWidgetItem* it = ce->item(0, 1);
        if (!it) { fail(QStringLiteral("no chord rows")); return; }
        chordFrom = it->text();
        chordTo = chordFrom == QStringLiteral("Dm") ? QStringLiteral("Em") : QStringLiteral("Dm");
        // Select the cell and type the new symbol: the first key opens the cell editor (AnyKeyPressed) with that key,
        // Enter commits. (Under synthetic QTest input on the offscreen platform a double-click selects the cell but does
        // not open the editor, so the measured path is select-and-type, which the table supports for people too.)
        click(ce->viewport(), ce->visualItemRect(it).center());
        type(ce, chordTo.left(1));
        QLineEdit* editor = nullptr;
        for (auto* le : ce->viewport()->findChildren<QLineEdit*>())
            if (le->isVisible()) editor = le;
        if (!editor) { fail(QStringLiteral("chord cell editor did not open")); return; }
        type(editor, chordTo.mid(1));
        chord(editor, Qt::Key_Return);
        settle();
        if (QString::fromStdString(doc->comp().chords.front().symbol) != chordTo) fail(QStringLiteral("chord edit not applied: %1").arg(ce->lastError()));
    }
    QAction* play = action("actionPlay");
    if (novice) {
        QMenu* t = topMenu(QStringLiteral("actionPlay"));
        begin("N5", {QStringLiteral("menu:Transport"), QStringLiteral("action:actionPlay")}, "menu", true, play);
        openMenu(t);
        clickItem(t, play);
    } else {
        begin("E3", {QStringLiteral("action:actionPlay")}, "shortcut", true, play);
        chord(keyTarget(), Qt::Key_Space);
    }
    const bool played = mw.player()->isPlaying();
    if (!played) fail(QStringLiteral("playback did not start"));
    QAction* undo = action("actionUndo");
    if (novice) {
        QMenu* e = topMenu(QStringLiteral("actionUndo"));
        begin("N6", {QStringLiteral("menu:Edit"), QStringLiteral("action:actionUndo")}, "menu", true, undo);
        openMenu(e);
        clickItem(e, undo);
        if (QString::fromStdString(doc->comp().chords.front().symbol) != chordFrom) fail(QStringLiteral("undo did not restore the chord"));
    } else {
        begin("E4", {QStringLiteral("action:actionUndo")}, "shortcut", true, undo);
        chord(keyTarget(), Qt::Key_Z, Qt::ControlModifier);
        if (noteCount(doc->comp()) != before) fail(QStringLiteral("undo did not remove the added note"));
    }
    run_->evidence = novice ? QStringLiteral("second track active in the roll; note added; chord %1 -> %2; playback started; undo restored %1").arg(chordFrom, chordTo)
                            : QStringLiteral("second track active in the roll; note added; playback started; undo removed the note");
}

void Harness::j3(bool novice) {
    auto& mw = *mw_;
    auto* wb = mw.composerWorkbench();
    auto* dock = mw.findChild<QDockWidget*>(QStringLiteral("dockComposerWorkbench"));
    auto find = [wb](const char* n) { return wb->findChild<QWidget*>(QString::fromLatin1(n)); };
    auto* tabs = qobject_cast<QTabWidget*>(find("wbTabs"));
    auto revisionRow = [wb] {
        for (std::size_t i = 0; i < wb->proposals().size(); ++i)
            if (wb->proposals()[i].role == "revision_specialist") return static_cast<int>(i);
        return wb->proposals().empty() ? -1 : 0;
    };
    auto selectRow = [&](const char* id) {
        auto* list = wb->proposalList();
        begin(id, {QStringLiteral("control:dockComposerWorkbench/wbProposals")}, "selection", true, list);
        const int row = revisionRow();
        if (row < 0 || !list->item(row)) { fail(QStringLiteral("no proposals to select")); return; }
        list->scrollToItem(list->item(row));
        click(list->viewport(), list->visualItemRect(list->item(row)).center());
        if (list->currentRow() != row) fail(QStringLiteral("proposal selection failed"));
    };
    if (novice) {
        QAction* show = action("actionComposerWorkbench");
        QMenu* v = topMenu(QStringLiteral("actionComposerWorkbench"));
        begin("N1", {QStringLiteral("menu:View"), QStringLiteral("action:actionComposerWorkbench")}, "menu", true, show);
        openMenu(v);
        clickItem(v, show);
        auto* input = qobject_cast<QPlainTextEdit*>(find("wbPlanInput"));
        begin("N2", {QStringLiteral("control:dockComposerWorkbench/wbPlanInput")}, "typing", false, input);
        QGuiApplication::clipboard()->setText(planText_);  // the user copied the plan from elsewhere
        click(input);
        chord(input, Qt::Key_V, Qt::ControlModifier);
        if (input->toPlainText().trimmed().isEmpty()) fail(QStringLiteral("paste did not reach the plan input"));
        begin("N3", {QStringLiteral("control:dockComposerWorkbench/wbLoadPlan")}, "button", true, find("wbLoadPlan"));
        click(find("wbLoadPlan"));
        if (mw.document()->comp().metadata.count(mg::orch::wb::kPlanMetadataKey) != 1) fail(QStringLiteral("plan not stored: %1").arg(wb->diagnosticsText()));
        begin("N4", {QStringLiteral("control:dockComposerWorkbench/wbTabs")}, "selection", true, tabs);
        click(tabs->tabBar(), tabs->tabBar()->tabRect(1).center());
        begin("N5", {QStringLiteral("control:dockComposerWorkbench/wbGenerate")}, "button", true, wb->generateButton());
        click(wb->generateButton());
        if (wb->proposals().empty()) fail(QStringLiteral("no proposals: %1").arg(wb->statusText()));
        selectRow("N6");
        begin("N7", {QStringLiteral("control:dockComposerWorkbench/wbCompare")}, "button", true, wb->compareButton());
        click(wb->compareButton());
        begin("N8", {QStringLiteral("control:dockComposerWorkbench/wbAuditionCandidate")}, "button", true, find("wbAuditionCandidate"));
        click(find("wbAuditionCandidate"));
        // N9: revise the harmony operation of the selected proposal to a different chord
        const int row = revisionRow();
        int op = -1;
        if (row >= 0) {
            const auto& ops = wb->proposals()[static_cast<std::size_t>(row)].transaction.ops;
            for (std::size_t i = 0; i < ops.size() && op < 0; ++i)
                if (ops[i].kind == mg::mgl::TxOpKind::ReviseChord) op = static_cast<int>(i);
        }
        auto* opBox = wb->reviseOpBox();
        begin("N9", {QStringLiteral("control:dockComposerWorkbench/wbReviseOp"), QStringLiteral("control:dockComposerWorkbench/wbReviseChords")},
              "typing", false, opBox);
        if (op < 0) { fail(QStringLiteral("selected proposal has no harmony operation")); return; }
        if (opBox->value() != op) {
            click(opBox);
            chord(opBox, Qt::Key_A, Qt::ControlModifier);
            type(opBox, QString::number(op));
        }
        auto* chords = wb->reviseChordsEdit();
        click(chords);
        type(chords, QStringLiteral("Dm"));
        begin("N10", {QStringLiteral("control:dockComposerWorkbench/wbRevise")}, "button", true, wb->reviseButton());
        click(wb->reviseButton());
        begin("N11", {QStringLiteral("control:dockComposerWorkbench/wbCompare")}, "button", true, wb->compareButton());
        click(wb->compareButton());
    } else {
        // precondition: the song has a stored plan (loaded earlier); the workbench tab sits unraised in the right stack
        QTabBar* bar = nullptr;
        int index = -1;
        for (auto* b : mw.findChildren<QTabBar*>())
            for (int i = 0; i < b->count(); ++i)
                if (b->parentWidget() == &mw && clean(b->tabText(i)) == clean(dock->windowTitle())) { bar = b; index = i; }
        begin("E1", {QStringLiteral("dock:dockComposerWorkbench")}, "selection", true, dock, false);
        if (!bar) { fail(QStringLiteral("workbench tab not found in the dock tab bar")); return; }
        click(bar, bar->tabRect(index).center());
        if (!dock->isVisible() || dock->visibleRegion().isEmpty()) fail(QStringLiteral("workbench tab did not raise"));
        begin("E2", {QStringLiteral("control:dockComposerWorkbench/wbGenerate")}, "button", true, wb->generateButton());
        click(wb->generateButton());
        if (wb->proposals().empty()) fail(QStringLiteral("no proposals: %1").arg(wb->statusText()));
        selectRow("E3");
        begin("E4", {QStringLiteral("control:dockComposerWorkbench/wbCompare")}, "button", true, wb->compareButton());
        click(wb->compareButton());
        begin("E5", {QStringLiteral("control:dockComposerWorkbench/wbAuditionCandidate")}, "button", true, find("wbAuditionCandidate"));
        click(find("wbAuditionCandidate"));
    }
    const std::string before = fingerprint();
    begin(novice ? "N12" : "E6", {QStringLiteral("control:dockComposerWorkbench/wbApprove")}, "button", true, wb->approveButton());
    if (!wb->approveButton()->isEnabled()) fail(QStringLiteral("approve is disabled: %1").arg(wb->compareView()->toPlainText().left(120)));
    click(wb->approveButton());
    if (fingerprint() == before) fail(QStringLiteral("approve did not change the piece: %1").arg(wb->lastError()));
    run_->evidence = QStringLiteral("%1 proposals; the compared %2 proposal was approved as one undo step (undo available: %3)")
                         .arg(wb->proposals().size())
                         .arg(novice ? QStringLiteral("revised") : QStringLiteral("selected"))
                         .arg(mw.document()->canUndo() ? QStringLiteral("yes") : QStringLiteral("no"));
}

void Harness::j4(bool novice) {
    auto* s = mw_->composerSession();
    auto btn = [this](const char* n) { return mw_->composerSession()->findChild<QPushButton*>(QString::fromLatin1(n)); };
    auto table = [this] { return mw_->composerSession()->findChild<QTableWidget*>(QStringLiteral("sessionProposals")); };
    auto idle = [this, btn] {
        return waitUntil([this, btn] { return !mw_->composerSession()->isRunning() && btn("sessionStartBrief")->isEnabled(); });
    };
    if (novice) {
        begin("N1", {QStringLiteral("control:dockComposerSession/sessionStartBrief")}, "button", true, btn("sessionStartBrief"));
        click(btn("sessionStartBrief"));
        if (!idle()) fail(QStringLiteral("session did not reach a decision point"));
    }
    // the session waits for a decision; Cancel stops further role runs (there is no pause)
    begin(novice ? "N2" : "E1", {QStringLiteral("control:dockComposerSession/sessionCancel")}, "button", true, btn("sessionCancel"));
    const bool cancelEnabled = btn("sessionCancel")->isEnabled();
    click(btn("sessionCancel"));
    idle();
    const int paused = table()->rowCount();  // the work the musician wants to continue later
    if (novice) {
        begin("N3", {QStringLiteral("control:dockComposerSession/sessionProposals")}, "view", false, table());
        begin("N4", {QStringLiteral("control:dockComposerSession/sessionApprove"), QStringLiteral("control:dockComposerSession/sessionReject")}, "button",
              true, btn("sessionReject"));
        if (table()->rowCount() > 0) {
            click(table()->viewport(), table()->visualItemRect(table()->item(0, 0)).center());
            click(btn("sessionReject"));
        } else {
            fail(QStringLiteral("no staged change to decide"));
        }
        begin("N5", {QStringLiteral("control:dockComposerSession/sessionStartBrief")}, "button", true, btn("sessionStartBrief"));
        click(btn("sessionStartBrief"));
    } else {
        begin("E2", {QStringLiteral("control:dockComposerSession/sessionStartPlan")}, "button", true, btn("sessionStartPlan"));
        click(btn("sessionStartPlan"));
    }
    if (!idle()) fail(QStringLiteral("restarted session did not reach a decision point"));
    const QString status = s->statusText();
    // context C1: close and reopen the studio (not counted), then look for the session state
    closeWindow();
    openWindow();
    auto* again = mw_->findChild<QDockWidget*>(QStringLiteral("dockComposerSession"));
    again->show();
    again->raise();
    settle();
    const int after = table()->rowCount();
    if (paused > 0 && after == 0) {
        run_->outcome = QStringLiteral("not_possible");
        run_->evidence = QStringLiteral("Cancel was %1 at the decision point and left %2 session row(s); starting again ran a new session (`%3`); "
                                        "after closing and reopening the studio the panel shows %4 rows: the session cannot be resumed")
                             .arg(cancelEnabled ? QStringLiteral("enabled") : QStringLiteral("disabled"))
                             .arg(paused)
                             .arg(status)
                             .arg(after);
    } else if (paused == 0) {
        fail(QStringLiteral("no session state when cancelled (%1)").arg(status));
    } else {
        run_->evidence = QStringLiteral("session state survived the restart (%1 rows)").arg(after);
    }
}

void Harness::j5(bool novice) {
    // precondition (not timed): window A edited a song and its journal was written; A ended without a normal close
    const mg::Composition c = song(7);
    {
        auto& a = openWindow();
        a.document()->setComposition(c, QStringLiteral("edit"));
        if (!a.document()->autosave().ok()) fail(QStringLiteral("journal could not be written"));
        mw_.reset();  // no close event: the journal stays, as after a crash
        settle();
    }
    auto& mw = openWindow(false);  // production recovery prompt (QMessageBox)
    const std::string journaled = mg::toJson(c).dump();
    expectDialog([&, novice](QWidget* w) {
        auto* box = qobject_cast<QMessageBox*>(w);
        QAbstractButton* yes = box ? box->button(QMessageBox::Yes) : nullptr;
        begin(novice ? "N1" : "E1", {QStringLiteral("dialog:QMessageBox:Recover")}, "dialog", true, w);
        if (yes) click(yes); else { fail(QStringLiteral("recovery prompt without Yes")); if (box) box->reject(); }
    });
    timing_ = false;  // starts at the first input (Yes)
    bool restored = false;
    QTimer::singleShot(0, &mw, [&] { restored = mw.checkRecovery(); });
    if (!waitUntil([&] { return restored || !run_->steps.empty(); }, 5000)) fail(QStringLiteral("recovery prompt did not appear"));
    waitUntil([&] { return restored; }, 5000);
    if (!restored) fail(QStringLiteral("recovery did not restore"));
    const bool equal = mg::toJson(mw.document()->comp()).dump() == journaled;
    if (novice) begin("N2", {QStringLiteral("control:central/timeline"), QStringLiteral("control:central/pianoRoll")}, "view", false, mw.timeline());
    QAction* save = action("actionSave");
    expectDialog([&, novice](QWidget* w) {
        answerSaveDialog(w, novice ? "N4" : "E3", {QStringLiteral("dialog:QFileDialog:Save project")});
    });
    if (novice) {
        QMenu* f = topMenu(QStringLiteral("actionSave"));
        begin("N3", {QStringLiteral("menu:File"), QStringLiteral("action:actionSave")}, "menu", true, save);
        openMenu(f);
        clickItem(f, save);
    } else {
        mw.timeline()->setFocus();
        begin("E2", {QStringLiteral("action:actionSave")}, "shortcut", true, save);
        chord(keyTarget(), Qt::Key_S, Qt::ControlModifier);
    }
    const bool saved = !mw.document()->path().isEmpty() && QFileInfo::exists(mw.document()->path()) && !mw.document()->dirty();
    if (!equal) fail(QStringLiteral("recovered score differs from the journaled score"));
    if (!saved) fail(QStringLiteral("recovered song was not saved"));
    run_->evidence = QStringLiteral("recovered score equals the journaled score (%1 notes); saved as '%2'")
                         .arg(noteCount(mw.document()->comp()))
                         .arg(QFileInfo(mw.document()->path()).fileName());
}

void Harness::j6(bool novice) {
    auto& mw = *mw_;
    QAction* exp = action("actionExportProductionMidi");
    QMenu* f = topMenu(QStringLiteral("actionExportProductionMidi"));
    expectDialog([&, novice](QWidget* w) {
        answerDirectoryDialog(w, novice ? "N3" : "E2", {QStringLiteral("dialog:QFileDialog:Export production MIDI into")});
    });
    if (novice) {
        begin("N1", {QStringLiteral("menu:File")}, "menu", false, f);
        openMenu(f);
        begin("N2", {QStringLiteral("action:actionExportProductionMidi")}, "menu", true, exp);
        clickItem(f, exp);
    } else {
        mw.timeline()->setFocus();
        begin("E1", {QStringLiteral("menu:File"), QStringLiteral("action:actionExportProductionMidi")}, "shortcut", true, exp);
#ifdef Q_OS_MACOS
        // MAC-TEST-010: the macOS menu bar is native and Qt has no menu mnemonics there (QKeySequence::mnemonic() is
        // empty, Alt+F opens nothing). The step checks the same access keys from the texts (File is &F, the item has
        // a letter), counts the keystrokes a Windows or Linux user types (Alt+F, then the letter) and triggers the item.
        QAction* fileTitle = nullptr;
        for (QAction* top : mw.menuBar()->actions())
            if (top->menu() == f) fileTitle = top;
        if (!fileTitle || accessKeyOf(fileTitle->text()) != Qt::Key_F) { fail(QStringLiteral("the File menu has no F access key")); return; }
        if (!accessKeyOf(exp->text())) { fail(QStringLiteral("the export item has no access key")); return; }
        if (!exp->isEnabled()) { fail(QStringLiteral("the export item is disabled")); return; }
        reactivate();
        cur_->c.commandKeys += 2; cur_->c.klmKeys += 3; cur_->gestures += QStringLiteral("KKK");  // Alt+F, then the letter
        emit f->aboutToShow();
        exp->trigger();
        settle();
#else
        chord(keyTarget(), Qt::Key_F, Qt::AltModifier);
        if (!waitUntil([f] { return f->isVisible(); }, 2000)) { fail(QStringLiteral("Alt+F did not open the File menu")); return; }
        const QKeySequence mn = QKeySequence::mnemonic(exp->text());
        chord(f, Qt::Key(mn[0].key()));
#endif
    }
    int mids = 0;
    QString folder;
    for (const QFileInfo& d : QDir(outDir()).entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot)) {
        folder = d.fileName();
        QDirIterator it(d.absoluteFilePath(), {QStringLiteral("*.mid")}, QDir::Files, QDirIterator::Subdirectories);
        while (it.hasNext()) { it.next(); ++mids; }
    }
    if (mids < 2) fail(QStringLiteral("export wrote %1 MIDI files").arg(mids));
    run_->evidence = QStringLiteral("folder '%1' (from the song title) holds %2 MIDI files").arg(folder).arg(mids);
}

// MG-394 Studio 2.0 first song (S1/simple). Precondition (not timed, not counted): the window opened on a fresh song
// workspace, Compose workspace shown (the default). Steps: type a description (text entry), Create song (primary),
// wait for the job, the named next action Listen (primary). Oracle: playback started, the song is a committed version
// of the workspace and a second, read-only document on the same workspace reads the same note count.
void Harness::s1() {
    auto& mw = *mw_;
    mg::gui::StudioShell* shellView = mw.studioShell();
    mg::gui::SimpleComposePage* page = shellView ? shellView->composePage() : nullptr;
    if (!page || !page->isVisible()) {
        fail(QStringLiteral("Studio 2.0 Compose page not shown"));
        return;
    }
    QPlainTextEdit* prompt = page->promptEdit();
    begin("S1", {QStringLiteral("control:composePage/QPlainTextEdit:Describe your song")}, "typing", false, prompt);
    click(prompt);
    type(prompt, QStringLiteral("calm piano in c"));
    QPushButton* create = page->createButton();
    begin("S2", {QStringLiteral("control:simpleCreate")}, "button", true, create);
    click(create);
    if (!waitUntil([page] { return page->flow().state() != mg::shell::FlowState::Creating; }))
        fail(QStringLiteral("compose job did not finish"));
    if (page->flow().state() != mg::shell::FlowState::Created) fail(QStringLiteral("song not created"));
    QPushButton* next = page->nextButton();
    begin("S3", {QStringLiteral("control:simpleNext")}, "button", true, next);
    if (clean(next->text()) != QStringLiteral("Listen")) fail(QStringLiteral("next action is not Listen"));
    click(next);
    const bool played = mw.player()->isPlaying();
    const bool committed = mw.document()->attached() && mw.document()->revisionToken().startsWith(QStringLiteral("w1-"));
    const int n = noteCount(mw.document()->comp());
    int reread = -1;
    {
        mg::gui::StudioDocument probe;  // the window holds the project lock: this opens the head read-only
        if (probe.attachWorkspace(tmp_->filePath(QStringLiteral("song"))).ok()) reread = noteCount(probe.comp());
    }
    if (!played) fail(QStringLiteral("playback did not start"));
    if (!committed) fail(QStringLiteral("song is not a committed workspace version"));
    if (n <= 0 || reread != n) fail(QStringLiteral("workspace head does not hold the created song"));
    run_->evidence = QStringLiteral("%1 notes composed offline; committed as a workspace version and re-read from the workspace; "
                                    "transport started without an audio device")
                         .arg(n);
}

void Harness::runPlan(const QString& journey, bool novice, PlanRun& out) {
    out = PlanRun{};
    out.journey = journey;
    out.level = journey == QStringLiteral("S1") ? QStringLiteral("simple") : novice ? QStringLiteral("novice") : QStringLiteral("experienced");
    run_ = &out;
    cur_ = nullptr;
    pendingDialogs_ = 0;
    timing_ = false;
    handlers_.clear();
    lastModal_.clear();
    tmp_ = std::make_unique<QTemporaryDir>();
    QDir(tmp_->path()).mkpath(QStringLiteral("extensions"));
    QDir(tmp_->path()).mkpath(QStringLiteral("manifests"));
    QDir(tmp_->path()).mkpath(QStringLiteral("out"));
    QElapsedTimer setup;
    setup.start();
    if (journey != QStringLiteral("J5")) {
        auto& mw = openWindow();
        if (journey == QStringLiteral("J2") || journey == QStringLiteral("J6")) mw.document()->setComposition(song(), QStringLiteral("Compose"));
        if (journey == QStringLiteral("J3") && !novice) {
            mw.document()->setComposition(song(), QStringLiteral("Compose"));
            if (!mw.composerWorkbench()->loadPlanText(planText_, 5)) fail(QStringLiteral("precondition: plan fixture did not load"));
        }
        if (journey == QStringLiteral("J3") && novice) mw.document()->setComposition(song(), QStringLiteral("Compose"));
        if (journey == QStringLiteral("J4")) {
            auto* d = mw.findChild<QDockWidget*>(QStringLiteral("dockComposerSession"));
            d->show();
            d->raise();
            if (!novice) {
                mw.mglEditor()->setPlanText(planText_);
                mw.composerSession()->startFromBrief();
                auto* startBtn = mw.composerSession()->findChild<QPushButton*>(QStringLiteral("sessionStartBrief"));
                if (!waitUntil([&mw, startBtn] { return !mw.composerSession()->isRunning() && startBtn->isEnabled(); }))
                    fail(QStringLiteral("precondition: session did not run"));
            }
        }
        settle();
    }
    out.setupMs = static_cast<double>(setup.nsecsElapsed()) / 1e6;
    if (journey == QStringLiteral("J1")) j1(novice);
    else if (journey == QStringLiteral("J2")) j2(novice);
    else if (journey == QStringLiteral("J3")) j3(novice);
    else if (journey == QStringLiteral("J4")) j4(novice);
    else if (journey == QStringLiteral("J5")) j5(novice);
    else if (journey == QStringLiteral("J6")) j6(novice);
    else if (journey == QStringLiteral("S1")) s1();
    out.elapsedMs = timing_ ? static_cast<double>(timer_.nsecsElapsed()) / 1e6 : 0.0;
    cur_ = nullptr;
    if (!handlers_.empty()) fail(QStringLiteral("%1 expected dialog(s) never appeared").arg(handlers_.size()));
    closeWindow();
    run_ = nullptr;
    tmp_.reset();
}

QJsonArray Harness::runAll(int runs, const QString& only, bool* stable) {
    QJsonArray plans;
    *stable = true;
    const std::vector<const char*> journeys = studio2_ ? std::vector<const char*>{"S1"} : std::vector<const char*>{"J1", "J2", "J3", "J4", "J5", "J6"};
    const std::vector<bool> levels = studio2_ ? std::vector<bool>{true} : std::vector<bool>{true, false};
    for (const char* j : journeys) {
        for (bool novice : levels) {
            const QString key = QStringLiteral("%1/%2").arg(QString::fromLatin1(j), studio2_ ? QStringLiteral("simple")
                                                                              : novice ? QStringLiteral("novice") : QStringLiteral("experienced"));
            if (!only.isEmpty() && only != key) continue;
            QJsonArray elapsed, setupMs;
            QJsonArray firstSteps;
            PlanRun first;
            for (int r = 0; r < runs; ++r) {
                PlanRun pr;
                runPlan(QString::fromLatin1(j), novice, pr);
                elapsed.append(std::round(pr.elapsedMs * 10.0) / 10.0);
                setupMs.append(std::round(pr.setupMs * 10.0) / 10.0);
                for (const QString& e : pr.errors) std::fprintf(stderr, "ERROR %s run %d: %s\n", qPrintable(key), r + 1, qPrintable(e));
                if (r == 0) {
                    first = pr;
                    firstSteps = pr.stepsJson();
                } else if (pr.stepsJson() != firstSteps || pr.outcome != first.outcome) {
                    *stable = false;
                    std::fprintf(stderr, "ERROR %s run %d: counts or outcome differ from run 1\n", qPrintable(key), r + 1);
                    // Name what differs, so an unstable run can be diagnosed from the gate log alone.
                    const QJsonArray steps = pr.stepsJson();
                    const qsizetype n = steps.size() > firstSteps.size() ? steps.size() : firstSteps.size();
                    for (qsizetype i = 0; i < n; ++i) {
                        const QJsonValue a = i < firstSteps.size() ? firstSteps.at(i) : QJsonValue();
                        const QJsonValue b = i < steps.size() ? steps.at(i) : QJsonValue();
                        if (a != b)
                            std::fprintf(stderr, "  step %lld run 1: %s\n  step %lld run %d: %s\n", static_cast<long long>(i),
                                         QJsonDocument(QJsonArray{a}).toJson(QJsonDocument::Compact).constData(),
                                         static_cast<long long>(i), r + 1,
                                         QJsonDocument(QJsonArray{b}).toJson(QJsonDocument::Compact).constData());
                    }
                    if (pr.outcome != first.outcome)
                        std::fprintf(stderr, "  outcome run 1: %s, run %d: %s\n", qPrintable(first.outcome), r + 1,
                                     qPrintable(pr.outcome));
                }
                if (pr.outcome == QStringLiteral("script_error")) first.outcome = pr.outcome;
            }
            QJsonObject p{{"journey", first.journey}, {"level", first.level}, {"outcome", first.outcome}, {"evidence", first.evidence},
                          {"steps", firstSteps}, {"totals", first.totals().json()}, {"elapsed_ms", elapsed}, {"setup_ms", setupMs},
                          {"errors", QJsonArray::fromStringList(first.errors)}};
            int assists = 0;
            for (const auto& s : first.steps) assists += s.assist.isEmpty() ? 0 : 1;
            p["assists"] = assists;
            plans.append(p);
            std::fprintf(stderr, "%s: %s\n", qPrintable(key), qPrintable(first.outcome));
        }
    }
    return plans;
}

QJsonArray Harness::probes() {
    QJsonArray out;
    PlanRun scratch;
    auto start = [&](const char* id) {
        scratch = PlanRun{};
        scratch.journey = QString::fromLatin1(id);
        run_ = &scratch;
        cur_ = nullptr;
        pendingDialogs_ = 0;
        timing_ = false;
        handlers_.clear();
        lastModal_.clear();
        tmp_ = std::make_unique<QTemporaryDir>();
        QDir(tmp_->path()).mkpath(QStringLiteral("extensions"));
        QDir(tmp_->path()).mkpath(QStringLiteral("manifests"));
        QDir(tmp_->path()).mkpath(QStringLiteral("out"));
    };
    auto finish = [&](const char* id, const QString& act, const QString& observed, bool reproduced) {
        cur_ = nullptr;
        if (!handlers_.empty()) scratch.errors << QStringLiteral("expected dialog never appeared");
        closeWindow();
        for (const QString& e : scratch.errors) std::fprintf(stderr, "ERROR probe %s: %s\n", id, qPrintable(e));
        out.append(QJsonObject{{"id", QString::fromLatin1(id)}, {"action", act}, {"observed", observed},
                               {"reproduced", reproduced && scratch.errors.isEmpty()}});
        run_ = nullptr;
        tmp_.reset();
    };

    {  // J1-F5: cancel the save dialog
        start("J1-F5");
        auto& mw = openWindow();
        mw.document()->setComposition(song(), QStringLiteral("Compose"));
        QAction* save = action("actionSave");
        expectDialog([&](QWidget* w) {
            begin("P", {}, "dialog", true, w);
            auto* fd = qobject_cast<QFileDialog*>(w);
            auto* box = fd ? fd->findChild<QDialogButtonBox*>() : nullptr;
            if (box && box->button(QDialogButtonBox::Cancel)) click(box->button(QDialogButtonBox::Cancel));
            else if (fd) fd->reject();
        });
        begin("P", {}, "shortcut", true, save);
        chord(keyTarget(), Qt::Key_S, Qt::ControlModifier);
        const bool dirty = mw.document()->dirty();
        const bool noFile = QDir(outDir()).entryList(QDir::Files).isEmpty() && mw.document()->path().isEmpty();
        const bool star = mw.windowTitle().endsWith(QStringLiteral(" *"));
        finish("J1-F5", QStringLiteral("Ctrl+S on an unsaved song, then Cancel in the save dialog"),
               QStringLiteral("song still unsaved: %1; no project file: %2; only sign is the title asterisk: %3; no message in the status bar: %4")
                   .arg(dirty ? "yes" : "no", noFile ? "yes" : "no", star ? "yes" : "no", mw.statusText().isEmpty() || !mw.statusText().contains(QStringLiteral("save"), Qt::CaseInsensitive) ? "yes" : "no"),
               dirty && noFile && star);
    }
    {  // J3-F1: a wizard song has no stored plan
        start("J3-F1");
        auto& mw = openWindow();
        mw.document()->setComposition(song(), QStringLiteral("Compose"));
        auto* d = mw.findChild<QDockWidget*>(QStringLiteral("dockComposerWorkbench"));
        d->show();
        d->raise();
        auto* tabs = mw.composerWorkbench()->findChild<QTabWidget*>(QStringLiteral("wbTabs"));
        tabs->setCurrentIndex(1);
        settle();
        begin("P", {}, "button", true, mw.composerWorkbench()->generateButton());
        click(mw.composerWorkbench()->generateButton());
        const QString st = mw.composerWorkbench()->statusText();
        const bool none = mw.composerWorkbench()->proposals().empty();
        finish("J3-F1", QStringLiteral("Generate proposals in the workbench on a song made by composing (no MGL plan)"),
               QStringLiteral("0 proposals: %1; workbench status: `%2`").arg(none ? "yes" : "no", st), none && st.contains(QStringLiteral("No plan")));
    }
    {  // J4-F2: session state is lost when the studio closes
        start("J4-F2");
        auto& mw = openWindow();
        auto* sp = mw.composerSession();
        sp->startFromBrief();
        auto* startBtn = sp->findChild<QPushButton*>(QStringLiteral("sessionStartBrief"));
        waitUntil([sp, startBtn] { return !sp->isRunning() && startBtn->isEnabled(); });
        auto* t = sp->findChild<QTableWidget*>(QStringLiteral("sessionProposals"));
        const int before = t->rowCount();
        closeWindow();
        auto& again = openWindow();
        const int after = again.composerSession()->findChild<QTableWidget*>(QStringLiteral("sessionProposals"))->rowCount();
        finish("J4-F2", QStringLiteral("Run an offline session from the brief, close and reopen the studio"),
               QStringLiteral("%1 staged change(s) before closing, %2 after reopening; the score alone is saved").arg(before).arg(after),
               before > 0 && after == 0);
    }
    {  // J5-F1: No at the recovery prompt deleted the journal (fixed by MG-1632: No keeps it; reproduced is false since)
        start("J5-F1");
        {
            auto& a = openWindow();
            a.document()->setComposition(song(7), QStringLiteral("edit"));
            a.document()->autosave();
            mw_.reset();
            settle();
        }
        auto& mw = openWindow(false);
        const bool had = mw.document()->hasRecovery();
        expectDialog([&](QWidget* w) {
            begin("P", {}, "dialog", true, w);
            auto* box = qobject_cast<QMessageBox*>(w);
            if (box && box->button(QMessageBox::No)) click(box->button(QMessageBox::No));
            else if (box) box->reject();
        });
        bool done = false;
        QTimer::singleShot(0, &mw, [&] { mw.checkRecovery(); done = true; });
        waitUntil([&] { return done; }, 5000);
        const bool gone = !mw.document()->hasRecovery() && !QFileInfo::exists(tmp_->filePath(QStringLiteral("recovery.mgj")));
        finish("J5-F1", QStringLiteral("Answer No at the startup recovery prompt"),
               QStringLiteral("journal present before: %1; journal present after: %2; no confirmation dialog: %3")
                   .arg(had ? "yes" : "no", gone ? "no" : "yes", scratch.steps.size() == 1 ? "yes" : "no"),
               had && gone);
    }
    {  // J6-F3: the export dialog chooses a folder only; the output name is the song title
        start("J6-F3");
        auto& mw = openWindow();
        mw.document()->setComposition(song(), QStringLiteral("Compose"));
        const QString title = QString::fromStdString(mw.document()->comp().title);
        QString mode;
        bool nameField = false;
        expectDialog([&](QWidget* w) {
            auto* fd = qobject_cast<QFileDialog*>(w);
            mode = fd && fd->fileMode() == QFileDialog::Directory ? QStringLiteral("folder only") : QStringLiteral("other");
            if (fd) {
                if (auto* label = fd->findChild<QLabel*>(QStringLiteral("fileNameLabel"))) nameField = !label->text().contains(QStringLiteral("Directory"), Qt::CaseInsensitive);
            }
            answerDirectoryDialog(w, "P", {});
        });
        begin("P", {}, "menu", true, action("actionExportProductionMidi"));
        action("actionExportProductionMidi")->trigger();  // the probe looks at the dialog, not at the menu path
        const QStringList dirs = QDir(outDir()).entryList(QDir::Dirs | QDir::NoDotAndDotDot);
        const QString folder = dirs.isEmpty() ? QString() : dirs.front();
        finish("J6-F3", QStringLiteral("Export production MIDI and inspect the folder dialog and the output"),
               QStringLiteral("dialog mode: %1; separate output-name field: %2; output folder '%3' for song title '%4'")
                   .arg(mode, nameField ? "yes" : "no", folder, title),
               mode == QStringLiteral("folder only") && !nameField && !folder.isEmpty());
    }
    return out;
}

QString cpuName() {
    QSettings reg(QStringLiteral("HKEY_LOCAL_MACHINE\\HARDWARE\\DESCRIPTION\\System\\CentralProcessor\\0"), QSettings::NativeFormat);
    const QString n = reg.value(QStringLiteral("ProcessorNameString")).toString().simplified();
    return n.isEmpty() ? QSysInfo::currentCpuArchitecture() : n;
}

}  // namespace

MG_TEST_MAIN_ARGS(ux_baseline, int argc, char** argv) {
    QApplication::setAttribute(Qt::AA_DontUseNativeDialogs);  // Qt widget dialogs, never OS pickers
    QApplication app(argc, argv);
    QApplication::setApplicationName(QStringLiteral("MidiGenesis UX baseline"));
    QApplication::setOrganizationName(QStringLiteral("MidiGenesis"));
    QString planPath, jsonOut, only, shellName;
    int runs = 3;
    const QStringList args = app.arguments();
    for (int i = 1; i < args.size(); ++i) {
        const bool hasValue = i + 1 < args.size();
        if (args[i] == QStringLiteral("--plan") && hasValue) planPath = args[++i];
        else if (args[i] == QStringLiteral("--runs") && hasValue) runs = args[++i].toInt();
        else if (args[i] == QStringLiteral("--json") && hasValue) jsonOut = args[++i];
        else if (args[i] == QStringLiteral("--only") && hasValue) only = args[++i];
        else if (args[i] == QStringLiteral("--shell") && hasValue) shellName = args[++i];
        else {
            std::fprintf(stderr, "ERROR usage: ux_baseline --plan PLAN.mgl [--runs N] [--json OUT] [--only J1/novice] [--shell studio2]\n");
            return 2;
        }
    }
    if (planPath.isEmpty() || runs < 1 || runs > 50) {
        std::fprintf(stderr, "ERROR usage: --plan is required and --runs must be 1..50\n");
        return 2;
    }
    if (QGuiApplication::platformName() != QStringLiteral("offscreen")) {
        std::fprintf(stderr, "ERROR not offscreen: run with QT_QPA_PLATFORM=offscreen (no windows or dialogs on a desktop)\n");
        return 2;
    }
    qunsetenv(mg::qt::kDevKeyEnvironmentVariable);
    QFile pf(planPath);
    if (!pf.open(QIODevice::ReadOnly)) {
        std::fprintf(stderr, "ERROR cannot read the plan fixture\n");
        return 2;
    }
    const QString planText = QString::fromUtf8(pf.readAll()).remove(QLatin1Char('\r'));

    if (!shellName.isEmpty() && shellName != QStringLiteral("studio2")) {
        std::fprintf(stderr, "ERROR usage: --shell accepts only studio2 (the classic journeys run without it)\n");
        return 2;
    }
    Harness h(planText);
    h.setStudio2(shellName == QStringLiteral("studio2"));
    bool stable = true;
    QJsonArray plans = h.runAll(runs, only, &stable);
    if (h.studio2()) {
        // MG-394: one summary line for CTest; the JSON goes to --json only. Automated measurement, not user research.
        const QJsonObject p = plans.isEmpty() ? QJsonObject{} : plans.at(0).toObject();
        const int primary = p.value("totals").toObject().value("primary").toInt(-1);
        const QString outcome = p.value("outcome").toString(QStringLiteral("script_error"));
        if (!jsonOut.isEmpty()) {
            QFile f(jsonOut);
            if (f.open(QIODevice::WriteOnly)) f.write(QJsonDocument(QJsonObject{{"tool", "ux_baseline"}, {"shell", "studio2"}, {"runs", runs}, {"plans", plans}}).toJson());
        }
        std::printf("first song (studio2 simple): primary=%d outcome=%s runs=%d stable=%s\n", primary, qPrintable(outcome), runs,
                    stable ? "yes" : "no");
        return (outcome == QStringLiteral("completed") && stable && primary >= 0 && primary <= 3) ? 0 : 1;
    }
    QJsonArray probes = only.isEmpty() ? h.probes() : QJsonArray{};

#if defined(_MSC_FULL_VER)
    const QString compiler = QStringLiteral("MSVC %1").arg(_MSC_FULL_VER);
#else
    const QString compiler = QStringLiteral("unknown");
#endif
#if defined(NDEBUG)
    const QString build = QStringLiteral("Release");
#else
    const QString build = QStringLiteral("Debug");
#endif
    QJsonObject env{{"qt_version", QString::fromLatin1(qVersion())}, {"platform", QGuiApplication::platformName()},
                    {"compiler", compiler}, {"build_type", build}, {"cpu", cpuName()},
                    {"logical_cores", QThread::idealThreadCount()},
                    {"os", QStringLiteral("%1 (kernel %2)").arg(QSysInfo::prettyProductName(), QSysInfo::kernelVersion())}};
    QJsonObject root{{"tool", "ux_baseline"}, {"schema", 1}, {"runs", runs}, {"environment", env}, {"plans", plans}, {"probes", probes}};
    const QByteArray out = QJsonDocument(root).toJson(QJsonDocument::Indented);

    int rc = 0;
    for (const auto& v : plans)
        if (v.toObject().value("outcome").toString() == QStringLiteral("script_error")) rc = 1;
    for (const auto& v : probes)
        if (!v.toObject().value("reproduced").toBool()) std::fprintf(stderr, "NOTE probe %s not reproduced\n", qPrintable(v.toObject().value("id").toString()));
    if (!stable) rc = 1;
    const QString text = QString::fromUtf8(out);
    const QString tmpRoot = QDir::cleanPath(QDir::tempPath());
    if (text.contains(QDir::toNativeSeparators(tmpRoot).replace(QStringLiteral("\\"), QStringLiteral("\\\\")), Qt::CaseInsensitive) ||
        text.contains(tmpRoot, Qt::CaseInsensitive) || text.contains(QStringLiteral(":\\\\Users"), Qt::CaseInsensitive)) {
        std::fprintf(stderr, "ERROR output contains a temporary or user-profile path\n");
        rc = 1;
    }
    if (jsonOut.isEmpty()) {
        std::fwrite(out.constData(), 1, static_cast<size_t>(out.size()), stdout);
    } else {
        QFile f(jsonOut);
        if (!f.open(QIODevice::WriteOnly)) return 1;
        f.write(out);
    }
    return rc;
}
