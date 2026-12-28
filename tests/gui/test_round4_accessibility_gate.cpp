// MG-608 Round 4 accessibility gate (automated part), Studio 2.0 shell on the offscreen platform (never shown on screen).
// Every new or moved Round 4 surface is opened in a named state and checked for:
//   focus.initial  a dialog or window opens with focus on its documented default control (or inside it when none is
//                  documented);
//   unreachable    a visible, enabled, Tab-focusable control of the surface is not visited by repeated Tab from the
//                  surface's first control;
//   trap           Tab or Shift+Tab does not leave a control (the MG-541 rule);
//   order          a dialog's Tab cycle moves up to an earlier row (more than 24 px) more than once (the wrap);
//   name.*         the MG-529 naming scan (accessible_naming.h);
//   desc.missing   an input control (line edit, text edit, spin box, combo box, list/tree view, check box) exposes no
//                  accessible description (what UI Automation reports as help text);
//   contrast       a visible, enabled text-bearing widget's text colour is below 4.5:1 against its background under the
//                  light, dark or high-contrast token palette (MG-533 tokens; disabled widgets exempt).
// Providers are MOCKS (scripted model list; loopback server on a random port, never 1234); nothing real is contacted.
// Automated evidence about the software only: no Narrator, high-contrast or human result is produced here.
#include "mg_test_main.h"
#include <QAbstractButton>
#include <QAbstractItemView>
#include <QAbstractSpinBox>
#include <QAccessible>
#include <QAction>
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDialog>
#include <QDockWidget>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTabWidget>
#include <QTemporaryDir>
#include <QTextEdit>
#include <QToolBar>
#include <QToolButton>
#include <QTreeWidget>
#include <QtTest>
#include <atomic>
#include <cmath>
#include <deque>
#include <map>
#include <mutex>

#include "../support/mock_http_server.h"
#include "accessible_naming.h"
#include "ai_activity_view.h"
#include "ai_connection.h"
#include "ai_song_flow.h"
#include "command_palette.h"
#include "composer_session.h"
#include "connect_claude_dialog.h"
#include "connection_status_indicator.h"
#include "guided_tour.h"
#include "mainwindow.h"
#include "midigenesis/core/project.h"
#include "midigenesis/shell/presentation.h"
#include "panels_tab.h"
#include "role_config_panel.h"
#include "settings_window.h"
#include "start_screen.h"
#include "studio_shell.h"
#include "theme_palette.h"

using namespace mg;
using namespace mg::gui;
using mgtest::MockHttpServer;

namespace {

// The 18 surface ids scanned (15 named Round 4 surfaces; the four Studio pages and the tools checkbox / Roles cost
// note are scanned separately). `mg_repo_check round4-accessibility-gate` reads this list.
const QStringList kSurfaces{"start_screen",  "connect_claude", "local_offer",  "connection_status", "ai_song_flow", "context_ai_actions",
                            "ai_activity",   "page_create",    "page_edit",    "page_arrange",      "page_review",  "panels_tab",
                            "command_palette", "settings_window", "level_switch", "guided_tour",     "composer_tools", "roles_cost_note"};

class MemoryStore : public qt::CredentialStore {
public:
    std::map<QString, QString> items;
    std::optional<QString> read(const QString& t) const override {
        auto it = items.find(t);
        return it == items.end() ? std::nullopt : std::optional<QString>(it->second);
    }
    Result<bool> write(const QString& t, const QString& s) override {
        items[t] = s;
        return true;
    }
    Result<bool> remove(const QString& t) override { return items.erase(t) > 0; }
    QString backendName() const override { return "memory (test)"; }
};
struct MockModels : ai::ClaudeModelsPort {  // scripted MOCK: never a real connection
    std::mutex m;
    std::deque<ai::ModelsPageResponse> script;
    ai::ModelsPageResponse fetchPage(const std::string&, const std::string&, const std::atomic<bool>&) override {
        std::lock_guard<std::mutex> lock(m);
        if (script.empty()) return {ai::makeFailure(ai::FailureKind::Network, "mock.empty", "no scripted reply (mock)"), {}};
        auto r = script.front();
        script.pop_front();
        return r;
    }
    bool isMock() const override { return true; }
};
const QByteArray kLoaded = R"({"models":[{"type":"llm","publisher":"test","key":"test/mock-local-27b","display_name":"Mock Local 27B",
 "loaded_instances":[{"id":"test/mock-local-27b","config":{"context_length":66048,"parallel":1}}],"max_context_length":262144,
 "format":"gguf","capabilities":{"vision":false,"trained_for_tool_use":true}}]})";

void settle() {
    for (int i = 0; i < 5; ++i) QCoreApplication::processEvents();
}
QString path(QWidget* w) {
    QStringList parts;
    for (QWidget* p = w; p && !p->isWindow(); p = p->parentWidget())
        if (!p->objectName().isEmpty()) parts.prepend(p->objectName());
    const QString leaf = w->objectName().isEmpty() ? QString::fromLatin1(w->metaObject()->className()) : QString();
    if (!leaf.isEmpty()) parts << leaf;
    return parts.join('/');
}

struct Gate {
    QStringList findings;
    QMap<QString, QString> summary;  // surface -> measured line
    QSet<QString> scanned;
};

bool focusable(QWidget* c, QWidget* window) {
    return c->window() == window && c->isVisibleTo(window) && c->isEnabled() && (c->focusPolicy() & Qt::TabFocus) && !c->focusProxy() &&
           !c->visibleRegion().isEmpty();
}
QList<QWidget*> focusables(QWidget* root) {
    QWidget* window = root->window();
    QList<QWidget*> out;
    if (focusable(root, window)) out << root;
    for (QWidget* c : root->findChildren<QWidget*>())
        if (focusable(c, window)) out << c;
    return out;
}
bool isInput(QWidget* c) {
    if (qobject_cast<QComboBox*>(c->parentWidget()) || qobject_cast<QAbstractSpinBox*>(c->parentWidget())) return false;
    return qobject_cast<QLineEdit*>(c) || qobject_cast<QTextEdit*>(c) || qobject_cast<QPlainTextEdit*>(c) || qobject_cast<QAbstractSpinBox*>(c) ||
           qobject_cast<QComboBox*>(c) || qobject_cast<QAbstractItemView*>(c) || qobject_cast<QCheckBox*>(c);
}
double luminance(const QColor& c) {
    auto ch = [](double v) {
        v /= 255.0;
        return v <= 0.04045 ? v / 12.92 : std::pow((v + 0.055) / 1.055, 2.4);
    };
    return 0.2126 * ch(c.red()) + 0.7152 * ch(c.green()) + 0.0722 * ch(c.blue());
}
double ratio(const QColor& a, const QColor& b) {
    const double la = luminance(a), lb = luminance(b);
    return (std::max(la, lb) + 0.05) / (std::min(la, lb) + 0.05);
}

// Scans one root of a surface. `dialog`: reading-order rule; `expected`: documented default focus (null: focus must be
// inside the root when `window` is true).
void scan(Gate& g, const QString& surface, QWidget* root, bool dialog, QWidget* expected = nullptr, bool window = false, bool escapeExit = false) {
    QVERIFY2(kSurfaces.contains(surface), qPrintable(surface));
    g.scanned.insert(surface);
    settle();
    int controls = 0, reachable = 0, traps = 0, order = 0, names = 0, inputs = 0, described = 0, contrastRows = 0, low = 0;
    // focus.initial
    if (expected || window) {
        QWidget* f = QApplication::focusWidget();
        const bool ok = expected ? f == expected : (f && root->isAncestorOf(f));
        if (!ok) g.findings << QStringLiteral("%1 focus.initial: expected %2, focus on %3").arg(surface, expected ? path(expected) : QStringLiteral("a control inside"), f ? path(f) : QStringLiteral("nothing"));
    }
    const QList<QWidget*> all = focusables(root);
    controls = int(all.size());
    // unreachable + order: Tab cycle from the first control
    if (!all.isEmpty()) {
        QWidget* start = (expected && all.contains(expected)) ? expected : all.first();
        start->setFocus(Qt::TabFocusReason);
        settle();
        QSet<QWidget*> visited;
        QList<QWidget*> seq;
        QWidget* cur = QApplication::focusWidget();
        for (int i = 0; i < 4 * controls + 400 && cur; ++i) {
            if (all.contains(cur)) {
                if (visited.contains(cur) && cur == start) break;
                if (!visited.contains(cur)) seq << cur;
                visited.insert(cur);
            }
            QTest::keyClick(cur, Qt::Key_Tab);
            cur = QApplication::focusWidget();
            if (cur == start && visited.size() > 0) break;
        }
        reachable = int(visited.size());
        for (QWidget* c : all)
            if (!visited.contains(c)) g.findings << QStringLiteral("%1 unreachable: %2").arg(surface, path(c));
        if (dialog && seq.size() > 1) {
            int up = 0;
            for (int i = 0; i < seq.size(); ++i) {
                QWidget* a = seq[i];
                QWidget* b = seq[(i + 1) % seq.size()];
                const int ya = a->mapTo(a->window(), QPoint(0, 0)).y(), yb = b->mapTo(b->window(), QPoint(0, 0)).y();
                if (yb < ya - 24) ++up;
            }
            if (up > 1) {
                ++order;
                QStringList chain;
                for (QWidget* c : seq) chain << path(c);
                g.findings << QStringLiteral("%1 order: %2 upward jumps in the Tab cycle (%3)").arg(surface).arg(up).arg(chain.join(" > "));
            }
        }
    }
    // traps (MG-541 rule). escapeExit: a one-field popup keeps Tab in its field; that is not a trap when the field says
    // how to leave and Escape closes the popup and returns focus outside it (checked after the other rules).
    QStringList trapFindings;
    for (QWidget* c : all) {
        c->setFocus(Qt::TabFocusReason);
        settle();
        if (QApplication::focusWidget() != c) continue;
        QTest::keyClick(c, Qt::Key_Tab);
        const bool tabLeft = QApplication::focusWidget() != c;
        c->setFocus(Qt::TabFocusReason);
        QTest::keyClick(c, Qt::Key_Backtab, Qt::ShiftModifier);
        const bool backLeft = QApplication::focusWidget() != c;
        if (!tabLeft || !backLeft) {
            ++traps;
            trapFindings << QStringLiteral("%1 trap: %2 (%3)").arg(surface, path(c), !tabLeft ? "Tab" : "Shift+Tab");
        }
    }
    // names
    for (const auto& d : namingDefects(root)) {
        ++names;
        g.findings << QStringLiteral("%1 %2: %3 '%4'").arg(surface, d.rule, d.path, d.name);
    }
    // descriptions
    for (QWidget* c : all) {
        if (!isInput(c)) continue;
        ++inputs;
        QAccessibleInterface* ai = QAccessible::queryAccessibleInterface(c);
        if (ai && !ai->text(QAccessible::Description).trimmed().isEmpty()) ++described;
        else g.findings << QStringLiteral("%1 desc.missing: %2 '%3'").arg(surface, path(c), spokenName(c));
    }
    // contrast in the three token themes
    const QPalette original = QApplication::palette();
    for (const char* theme : {"light", "dark", "high-contrast"}) {
        QApplication::setPalette(tokenPalette(QString::fromLatin1(theme)));
        settle();
        QList<QWidget*> widgets{root};
        widgets += root->findChildren<QWidget*>();
        for (QWidget* c : widgets) {
            if (!c->isVisibleTo(root->window()) || !c->isEnabled() || c->visibleRegion().isEmpty()) continue;
            QPalette::ColorRole fg, bg;
            if (auto* l = qobject_cast<QLabel*>(c)) {
                if (l->text().trimmed().isEmpty()) continue;
                fg = l->foregroundRole();
                bg = l->backgroundRole();
            } else if (qobject_cast<QLineEdit*>(c) || qobject_cast<QTextEdit*>(c) || qobject_cast<QPlainTextEdit*>(c) || qobject_cast<QAbstractItemView*>(c) ||
                       qobject_cast<QAbstractSpinBox*>(c)) {
                fg = QPalette::Text;
                bg = QPalette::Base;
            } else if (qobject_cast<QAbstractButton*>(c) || qobject_cast<QComboBox*>(c)) {
                fg = QPalette::ButtonText;
                bg = QPalette::Button;
            } else {
                continue;
            }
            ++contrastRows;
            const double r = ratio(c->palette().color(QPalette::Active, fg), c->palette().color(QPalette::Active, bg));
            if (r < 4.5) {
                ++low;
                g.findings << QStringLiteral("%1 contrast: %2 %3 %4:1").arg(surface, QString::fromLatin1(theme), path(c)).arg(r, 0, 'f', 2);
            }
        }
    }
    QApplication::setPalette(original);
    settle();
    if (escapeExit && traps > 0 && all.size() == 1) {
        QWidget* field = all.first();
        field->setFocus(Qt::TabFocusReason);
        settle();
        QAccessibleInterface* ai = QAccessible::queryAccessibleInterface(field);
        const bool says = ai && ai->text(QAccessible::Description).contains(QStringLiteral("Escape"));
        QTest::keyClick(field, Qt::Key_Escape);
        settle();
        QWidget* f = QApplication::focusWidget();
        const bool left = !root->isVisible() && f && !root->isAncestorOf(f) && f != root;
        if (says && left) {
            traps = 0;  // the documented exit; recorded in the summary line
            trapFindings.clear();
        } else {
            trapFindings << QStringLiteral("%1 trap: Escape exit %2, description names Escape %3").arg(surface, left ? "works" : "fails", says ? "yes" : "no");
        }
    }
    g.findings << trapFindings;
    QString line = QStringLiteral("controls %1, reachable %2, traps %3, order %4, names %5, descriptions %6/%7, contrast rows %8 (3 themes), low %9")
                             .arg(controls)
                             .arg(reachable)
                             .arg(traps)
                             .arg(order)
                             .arg(names)
                             .arg(described)
                             .arg(inputs)
                             .arg(contrastRows)
                             .arg(low);
    if (escapeExit) line += QStringLiteral(" (one-field popup: Escape closes it and returns focus)");
    g.summary[surface] = g.summary.contains(surface) ? g.summary[surface] + QStringLiteral("; ") + line : line;
}

struct Studio {
    QTemporaryDir dir;
    std::shared_ptr<MemoryStore> store = std::make_shared<MemoryStore>();
    std::shared_ptr<MockModels> models = std::make_shared<MockModels>();
    MockHttpServer local;
    std::unique_ptr<MainWindow> w;
    explicit Studio(bool loopbackModel = false) {
        if (loopbackModel) local.body = kLoaded;
        else {
            local.status = 404;
            local.reason = "Not Found";
            local.body = "{}";
        }
        MainWindow::Options o;
        o.settingsFile = dir.filePath("settings.ini");
        o.journalPath = dir.filePath("recovery.mgj");
        o.libraryPath = dir.filePath("library.sqlite");
        o.extensionDir = dir.filePath("extensions");
        o.autosaveMs = 0;
        o.audioDevice = false;
        o.shell = QStringLiteral("studio2");
        o.workspaceDir = dir.filePath("song.mgworkspace");
        o.credentialStore = store;
        w = std::make_unique<MainWindow>(o);
        if (auto* conn = findStudioAiConnection(w.get())) {
            conn->setLocalLookAsk([] { return true; });  // MG-2576: the person allows the look for a local model
            conn->setDetectPorts({static_cast<int>(local.server.serverPort())});
            auto m = models;
            conn->setModelsPortFactory([m] { return m; });
        }
        w->resize(1400, 900);
        w->show();
        w->activateWindow();
        (void)QTest::qWaitForWindowActive(w.get());
        Composition c;
        c.title = "Gate";
        c.tracks.resize(2);
        for (int t = 0; t < 2; ++t) {
            c.tracks[t].name = "Track " + std::to_string(t + 1);
            Note n;
            n.start = 480 * t;
            n.duration = 480;
            n.pitch = 60 + t * 4;
            c.tracks[t].notes.push_back(n);
        }
        w->document()->setComposition(c, QStringLiteral("Gate song"));
        settle();
    }
    StudioShell* shell() const { return w->studioShell(); }
    void activate(QWidget* win) {
        win->activateWindow();
        (void)QTest::qWaitForWindowActive(win, 2000);
        settle();
    }
};
template <class T>
T* waitVisible(QObject* root) {
    for (int i = 0; i < 300; ++i) {
        for (auto* c : root->findChildren<T*>())
            if (c->isVisible()) return c;
        QTest::qWait(20);
    }
    return nullptr;
}

}  // namespace

class TestRound4AccessibilityGate : public QObject {
    Q_OBJECT
private slots:
    void gate();
};

void TestRound4AccessibilityGate::gate() {
    Gate g;
    {  // start screen, Connect Claude (MOCK loopback without a model), fallback (MOCK model list fails)
        Studio s;
        StartScreenDialog* start = s.shell()->openStartScreen();
        QVERIFY(start);
        s.activate(start);
        scan(g, "start_screen", start, true, start->composeAiButton(), true);
        start->composeAiButton()->click();
        auto* dlg = waitVisible<ConnectClaudeDialog>(s.w.get());
        QVERIFY(dlg);
        s.activate(dlg);
        scan(g, "connect_claude", dlg, true, dlg->findChild<QLineEdit*>("connectClaudeKey"), true);
        s.models->script = {{ai::makeFailure(ai::FailureKind::Network, "provider.network", "connection refused (mock)"), {}}};
        dlg->findChild<QLineEdit*>("connectClaudeKey")->setText(QStringLiteral("sk-ant-api03-fake-gate-key-0000000000000000"));
        dlg->startConnect();
        QTRY_VERIFY_WITH_TIMEOUT(start->announcementLabel()->isVisible(), 10000);
        settle();
        s.activate(start);
        scan(g, "connection_status", start, true, start->composeOfflineButton(), true);
        start->composeOfflineButton()->click();
        QTRY_VERIFY(!start->isVisible());
        s.activate(s.w.get());
        auto* indicator = s.w->findChild<ConnectionStatusIndicator*>();
        QVERIFY(indicator);
        scan(g, "connection_status", indicator, false);
    }
    {  // local model offer (MOCK loopback model)
        Studio s(true);
        StartScreenDialog* start = s.shell()->openStartScreen();
        start->composeAiButton()->click();
        auto* offer = waitVisible<LocalModelOfferDialog>(s.w.get());
        QVERIFY(offer);
        s.activate(offer);
        scan(g, "local_offer", offer, true, offer->findChild<QPushButton*>(QStringLiteral("localModelOfferCancel")), true);  // MG-4864: Enter agrees to nothing
        offer->reject();
        start->reject();
        settle();
    }
    {  // main-window surfaces
        Studio s;
        StudioShell* sh = s.shell();
        // Studio pages (Simple level)
        const std::pair<shell::Workspace, const char*> pages[] = {{shell::Workspace::Compose, "page_create"},
                                                                  {shell::Workspace::Edit, "page_edit"},
                                                                  {shell::Workspace::Arrange, "page_arrange"},
                                                                  {shell::Workspace::Analyze, "page_review"}};
        for (const auto& [ws, id] : pages) {
            QVERIFY(sh->switchTo(ws, shell::CommandSource::Script));
            settle();
            scan(g, id, sh->page(ws), false);
        }
        QVERIFY(sh->switchTo(shell::Workspace::Compose, shell::CommandSource::Script));
        // level switch
        auto* level = s.w->findChild<QToolButton*>("levelToggle");
        QVERIFY(level);
        scan(g, "level_switch", level, false);
        // AI song flow (File > Compose with AI)
        s.w->findChild<QAction*>("actionComposeWithAi")->trigger();
        settle();
        auto* flowPanel = s.w->findChild<AiSongFlowPanel*>();
        QVERIFY(flowPanel);
        if (auto* tabs = s.w->findChild<QTabWidget*>("composerTabs"))
            tabs->setCurrentIndex(tabs->indexOf(flowPanel));
        settle();
        scan(g, "ai_song_flow", flowPanel, false);
        // MG-611 tools checkbox (composer Session tab)
        auto* session = s.w->findChild<ComposerSessionPanel*>();
        QVERIFY(session);
        if (auto* tabs = s.w->findChild<QTabWidget*>("composerTabs")) {
            for (int i = 0; i < tabs->count(); ++i)
                if (tabs->widget(i)->isAncestorOf(session) || tabs->widget(i) == session) tabs->setCurrentIndex(i);
        }
        settle();
        QVERIFY(session->toolsCheck()->isVisible());
        scan(g, "composer_tools", session, false);
        // contextual AI actions toolbar
        auto* toolbar = s.w->findChild<QToolBar*>("toolbarAiActions");
        QVERIFY(toolbar);
        toolbar->show();
        settle();
        scan(g, "context_ai_actions", toolbar, false);
        // Toolbar buttons are not Tab stops (Qt toolbar convention): every visible action needs a key of its own.
        int keyed = 0, shown = 0;
        for (QAction* a : toolbar->actions()) {
            if (a->isSeparator() || !toolbar->widgetForAction(a) || !toolbar->widgetForAction(a)->isVisible()) continue;
            ++shown;
            if (!a->shortcut().isEmpty()) ++keyed;
            else g.findings << QStringLiteral("context_ai_actions shortcut.missing: %1").arg(a->text());
        }
        g.summary["context_ai_actions"] += QStringLiteral("; toolbar actions with a key %1/%2").arg(keyed).arg(shown);
        // AI activity view (status bar button opens it)
        auto* activityButton = s.w->findChild<AiActivityButton*>();
        QVERIFY(activityButton);
        activityButton->click();
        settle();
        auto* activity = s.w->findChild<AiActivityView*>();
        QVERIFY(activity && activity->isVisible());
        scan(g, "ai_activity", activity, false);
        scan(g, "ai_activity", activityButton, false);
        // Roles panel: role settings with the tools cost note
        s.w->findChild<QAction*>("actionShowRoleSettings")->trigger();
        settle();
        auto* roles = waitVisible<RoleConfigPanel>(s.w.get());
        QVERIFY(roles);
        scan(g, "roles_cost_note", roles, false);
        // Panels tab with one anchor open (help header shown)
        QVERIFY(sh->showTopTab(shell::TopTab::Panels));
        PanelsTab* panels = sh->panelsTab();
        QVERIFY(panels->open(QStringLiteral("dock:dockMgl")));
        settle();
        QVERIFY(panels->helpHeader());
        scan(g, "panels_tab", panels, false);
        QVERIFY(sh->showTopTab(shell::TopTab::Studio));
        settle();
        // command palette (Ctrl+K)
        s.activate(s.w.get());
        QTest::keyClick(s.w.get(), Qt::Key_K, Qt::ControlModifier);
        settle();
        CommandPalette* palette = s.w->commandPalette();
        QVERIFY(palette->isVisible());
        scan(g, "command_palette", palette, true, palette->query(), true, true);
        palette->hide();
        settle();
        // Settings window (Ctrl+,)
        s.activate(s.w.get());
        s.w->findChild<QAction*>("actionSettings")->trigger();
        settle();
        SettingsWindow* sw = settingsWindowFor(s.w.get());
        QVERIFY(sw && sw->isVisible());
        s.activate(sw);
        scan(g, "settings_window", sw, false, nullptr, true);
        sw->close();
        settle();
        // guided tour
        GuidedTourDialog* tour = sh->openGuidedTour();
        QVERIFY(tour);
        s.activate(tour);
        scan(g, "guided_tour", tour, true, tour->nextButton(), true);
        tour->reject();
        settle();
    }
    for (const QString& id : kSurfaces) {
        if (!g.scanned.contains(id)) g.findings << QStringLiteral("%1 not scanned").arg(id);
        qInfo("surface %s: %s", qPrintable(id), qPrintable(g.summary.value(id)));
    }
    for (const QString& f : g.findings) qInfo("FINDING %s", qPrintable(f));
    qInfo("round4 accessibility gate: %lld surfaces, %lld findings", static_cast<long long>(kSurfaces.size()), static_cast<long long>(g.findings.size()));
    QVERIFY2(g.findings.isEmpty(), qPrintable(QStringLiteral("%1 findings").arg(g.findings.size())));
}

MG_QTEST_MAIN(test_round4_accessibility_gate, TestRound4AccessibilityGate)
#include "test_round4_accessibility_gate.moc"
