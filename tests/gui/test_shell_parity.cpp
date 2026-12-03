// MG-406 shell integration gate: the classic studio and the Studio 2.0 shell built on the same per-user settings.
// - every named command of the classic menu bar is in a Studio 2.0 menu with the same key sequences (default and an
//   override saved in either shell); every classic panel is shown in Studio 2.0 directly or in its MG-399 merged dock;
// - theme choice, reduced motion and key overrides carry over both ways; the dock arrangement is kept per shell;
// - Studio 2.0 provider entry points use the window's single provider factory (mock adapters, fake key; offline builds
//   nothing); protocol evidence only, never a real model run;
// - end to end in Studio 2.0 on a song workspace: compose offline, edit (one undo step), Arrange, Analyze, History,
//   undo, reopen.
// Prints the parity summary (recorded in docs/round3/ux/shell-parity.md).
#include "mg_test_main.h"
#include <QAction>
#include <QCheckBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QStackedWidget>
#include <QDir>
#include <QDockWidget>
#include <QFile>
#include <QMenu>
#include <QMenuBar>
#include <QSettings>
#include <QTemporaryDir>
#include <QtTest>
#include <map>
#include <mutex>

#include "document.h"
#include "mainwindow.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/pianoroll/edit.h"
#include "midigenesis/qt/credentials.h"
#include "midigenesis/qt/provider_factory.h"
#include "midigenesis/qt/providersettings.h"
#include "midigenesis/shell/consolidation.h"
#include "midigenesis/shell/integration.h"
#include "midigenesis/shell/theme.h"
#include "pianoroll_edit.h"
#include "provider_studio.h"
#include "simple_compose_page.h"
#include "review_hub.h"
#include "studio_shell.h"

using namespace mg;
using namespace mg::gui;
using mg::shell::Reach;

namespace {
const char* kFakeKey = "sk-ant-api03-FAKEFAKEFAKE-shellparity-0000000000000-QE01";
// A key no default binding uses (the override probe).
const char* kOverrideKey = "Ctrl+Alt+Shift+F12";

class MemoryStore : public qt::CredentialStore {
public:
    std::map<QString, QString> items;
    std::optional<QString> read(const QString& t) const override {
        auto it = items.find(t);
        return it == items.end() ? std::nullopt : std::optional<QString>(it->second);
    }
    Result<bool> write(const QString& t, const QString& s) override {
        auto v = qt::validateApiKey(s);
        if (!v) return v.error();
        items[t] = v.value();
        return true;
    }
    Result<bool> remove(const QString& t) override { return items.erase(t) > 0; }
    QString backendName() const override { return "memory"; }
};

void writeApprovedLlmManifest(const QString& dir) {
    QDir().mkpath(dir);
    QFile f(dir + "/local_llm.json");
    if (!f.open(QIODevice::WriteOnly)) return;
    f.write(R"({"schema":"midigenesis.model-manifest","version":1,"entries":[{"name":"Local LLM endpoint","kind":"local-llm-endpoint",)"
            R"("approval":{"status":"approved","approver":"test-owner","evidence":"test fixture","reason":"test"}}]})");
}

MainWindow::Options opts(const QTemporaryDir& d, const QString& shell, const QString& workspace = {}) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath(shell + "-recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.manifestDir = d.filePath("approved_manifests");
    writeApprovedLlmManifest(o.manifestDir);
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.shell = shell;  // empty = classic
    o.workspaceDir = workspace;
    o.credentialStore = std::make_shared<MemoryStore>();
    o.credentialTarget = "MidiGenesis/test-mg406-memory";
    return o;
}
void settle() {
    for (int i = 0; i < 6; ++i) QCoreApplication::processEvents();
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
int noteCount(const Composition& c) {
    int n = 0;
    for (const auto& t : c.tracks) n += int(t.notes.size());
    return n;
}

struct MenuEntry {
    QString path;
    QList<QKeySequence> keys;
};
QString clean(QString t) { return t.remove('&').remove(QStringLiteral("...")).trimmed(); }
void collect(QMenu* m, const QString& path, std::map<QString, MenuEntry>& out) {
    for (QAction* a : m->actions()) {
        if (a->isSeparator()) continue;
        const QString p = path + " > " + clean(a->text());
        if (a->menu()) {
            collect(a->menu(), p, out);
            continue;
        }
        if (a->objectName().isEmpty()) continue;
        out.emplace(a->objectName(), MenuEntry{p, a->shortcuts()});
    }
}
std::map<QString, MenuEntry> menuCommands(MainWindow& w) {
    std::map<QString, MenuEntry> out;
    for (QAction* top : w.menuBar()->actions())
        if (top->menu()) collect(top->menu(), clean(top->text()), out);
    return out;
}

struct Recorder {
    std::mutex m;
    std::vector<std::string> entries;
    std::atomic<int> sends{0};
    void install(qt::ProviderFactory& f) {
        f.setAdapterBuilder([this](const qt::AdapterSpec& spec) -> std::unique_ptr<ai::ModelProvider> {
            ai::StructuredResponse r;
            r.ok = true;
            r.text = "this is a mock reply, not a plan";
            r.stopReason = ai::StopReason::EndTurn;
            r.model = "test-model";
            auto caps = spec.kind == ai::ProviderKind::Claude ? ai::claudeCapabilities() : ai::localCompatibleCapabilities(false);
            caps.maxOutputTokens = spec.claude ? spec.claude->maxTokens : spec.local->maxTokens;
            ++sends;
            return std::make_unique<ai::ScriptedModelProvider>("mock-" + ai::providerKindName(spec.kind), caps,
                                                               std::vector<ai::StructuredResponse>{r, r, r, r});
        });
        f.setObserver([this](const qt::ChainRecord& rec) {
            std::lock_guard lock(m);
            entries.push_back(qt::entryPointName(rec.entry));
        });
    }
    std::vector<std::string> list() {
        std::lock_guard lock(m);
        return entries;
    }
};
void readyForLocal(ModelManager* m) {
    m->setNetworkMode(qt::NetworkMode::LocalOnly);
    m->setProvider(qt::ProviderChoice::LocalCompatible);
    QVERIFY(m->setProviderModel("test-model"));
    m->setProviderEndpoint("http://127.0.0.1:9/v1");  // never contacted: the adapter is a mock
    m->setEndpoint("http://127.0.0.1:9/v1");
    m->setModelName("test-model");
}
void readyForClaude(ModelManager* m) {
    m->setProvider(qt::ProviderChoice::Claude);
    QVERIFY(m->setProviderModel("test-model"));
    m->setProviderEndpoint("http://127.0.0.1:9");
    m->setNetworkMode(qt::NetworkMode::LocalOnly);
    QVERIFY(m->saveApiKey(kFakeKey));
}
}  // namespace

class TestShellParity : public QObject {
    Q_OBJECT
private slots:
    void everyClassicCommandAndPanelIsReachable();
    void preferencesCarryOverBothWays();
    void dockArrangementIsKeptPerShell();
    void providerEntryPointsUseTheOneFactory();
    void endToEndInStudio2();
};

void TestShellParity::everyClassicCommandAndPanelIsReachable() {
    QTemporaryDir d;
    {  // a key override saved before either window starts (as by the MG-527 editor)
        QSettings s(d.filePath("settings.ini"), QSettings::IniFormat);
        s.setValue("keymap/actionSaveLayout", QString::fromLatin1(kOverrideKey));
    }
    MainWindow classic(opts(d, {}));
    MainWindow studio(opts(d, QStringLiteral("studio2")));
    QCOMPARE(classic.shellName(), QStringLiteral("classic"));
    QCOMPARE(studio.shellName(), QStringLiteral("studio2"));
    classic.show();
    studio.show();
    QVERIFY(QTest::qWaitForWindowExposed(&studio));
    const auto c = menuCommands(classic);
    const auto s = menuCommands(studio);
    QVERIFY(c.size() > 50);
    shell::ParityReport report;
    QStringList problems;
    for (const auto& [name, entry] : c) {
        shell::ParityRow row{name.toStdString(), "action", Reach::Missing, {}, false};
        if (auto it = s.find(name); it != s.end()) {
            row.reach = Reach::SameMenuCommand;
            row.route = it->second.path.toStdString();
            row.keysDiffer = it->second.keys != entry.keys;
            if (row.keysDiffer) problems << name + ": keys differ";
        } else {
            problems << name + ": no Studio 2.0 menu route (" + entry.path + ")";
        }
        report.rows.push_back(row);
    }
    QCOMPARE(c.at("actionSaveLayout").keys.value(0), QKeySequence(QString::fromLatin1(kOverrideKey)));
    QCOMPARE(s.at("actionSaveLayout").keys.value(0), QKeySequence(QString::fromLatin1(kOverrideKey)));
    for (QDockWidget* dock : classic.findChildren<QDockWidget*>()) {
        const QString name = dock->objectName();
        if (name.isEmpty()) continue;
        shell::ParityRow row{name.toStdString(), "dock", Reach::Missing, {}, false};
        studio.showPanel(name);
        settle();
        if (const auto r = shell::redirectFor(name.toStdString())) {
            auto* merged = studio.findChild<QDockWidget*>(QString::fromUtf8(r->mergedDock.data(), int(r->mergedDock.size())));
            if (merged && merged->isVisible()) {
                row.reach = Reach::MergedDock;
                row.route = std::string(r->mergedDock) + " > " + std::string(r->tab);
            } else if (merged) {
                problems << QStringLiteral("merged %1: hidden %2 floating %3 area %4 tabified %5 visibleRegion %6")
                                .arg(merged->objectName())
                                .arg(merged->isHidden())
                                .arg(merged->isFloating())
                                .arg(int(studio.dockWidgetArea(merged)))
                                .arg(studio.tabifiedDockWidgets(merged).size())
                                .arg(merged->visibleRegion().isEmpty());
            }
        } else if (const QString view = StudioShell::reviewViewFor(name); !view.isEmpty() && studio.studioShell()->reviewHub() &&
                   studio.studioShell()->reviewHub()->viewHere(view) && studio.studioShell()->reviewHub()->isVisible()) {
            // MG-596 x MG-600 (intended difference, docs/round3/ux/shell-parity.md): the panel's content lives in the
            // Review page's hub; showing the panel opens Review at that view.
            row.reach = Reach::MergedDock;
            row.route = "Review > " + view.toStdString();
        } else if (auto* same = studio.findChild<QDockWidget*>(name); same && same->isVisible()) {
            row.reach = Reach::SameDock;
            row.route = name.toStdString();
        }
        if (row.reach == Reach::Missing) {
            auto* same = studio.findChild<QDockWidget*>(name);
            problems << name + ": panel not shown in Studio 2.0" +
                            (same ? QStringLiteral(" (hidden %1, parent visible %2)").arg(same->isHidden()).arg(same->parentWidget() && same->parentWidget()->isVisible())
                                  : QStringLiteral(" (no dock)"));
        }
        report.rows.push_back(row);
    }
    const QString summary = QString::fromStdString(report.summary());
    qInfo().noquote() << summary;
    QVERIFY2(problems.isEmpty(), qPrintable(problems.join("; ")));
    QVERIFY2(report.passes(), qPrintable(summary));
    QCOMPARE(shell::kStudio2IsDefault, report.passes());  // the recorded default matches the gate
}

void TestShellParity::preferencesCarryOverBothWays() {
    QTemporaryDir d;
    {
        MainWindow classic(opts(d, {}));
        classic.setThemeChoice(shell::ThemeChoice::Dark);  // saved per user
        classic.setReducedMotion(true);
    }
    {
        MainWindow studio(opts(d, QStringLiteral("studio2")));
        QCOMPARE(int(studio.themeChoice()), int(shell::ThemeChoice::Dark));
        QVERIFY(studio.reducedMotion());
        studio.setThemeChoice(shell::ThemeChoice::HighContrast);
        studio.setReducedMotion(false);
    }
    MainWindow classic(opts(d, {}));
    QCOMPARE(int(classic.themeChoice()), int(shell::ThemeChoice::HighContrast));
    QVERIFY(!classic.reducedMotion());
    // Every key either shell wrote is classified by the preference table.
    QSettings s(d.filePath("settings.ini"), QSettings::IniFormat);
    for (const QString& k : s.allKeys()) QVERIFY2(shell::preferenceRule(k.toStdString()) != nullptr, qPrintable(k));
}

void TestShellParity::dockArrangementIsKeptPerShell() {
    QTemporaryDir d;
    QByteArray classicState;
    {
        MainWindow classic(opts(d, {}));
        classic.show();
        QVERIFY(QTest::qWaitForWindowExposed(&classic));
        classic.findChild<QDockWidget*>("dockQuality")->hide();
        classic.saveLayout();
        classicState = QSettings(d.filePath("settings.ini"), QSettings::IniFormat).value("window/state").toByteArray();
        QVERIFY(!classicState.isEmpty());
    }
    {
        MainWindow studio(opts(d, QStringLiteral("studio2")));
        studio.show();
        QVERIFY(QTest::qWaitForWindowExposed(&studio));
        studio.saveLayout();
        QSettings s(d.filePath("settings.ini"), QSettings::IniFormat);
        QVERIFY(!s.value(QString::fromStdString(shell::dockStateKey(shell::kStudio2Shell))).toByteArray().isEmpty());
        QCOMPARE(s.value("window/state").toByteArray(), classicState);  // Studio 2.0 never overwrote the classic one
        (void)studio.restoreLayout();
        for (const auto& c : shell::consolidatedDocks())  // the classic arrangement never brings consolidated docks back
            QVERIFY(!studio.findChild<QDockWidget*>(QString::fromUtf8(c.oldDock.data(), int(c.oldDock.size())))->isVisible());
    }
    MainWindow classic(opts(d, {}));
    classic.show();
    QVERIFY(QTest::qWaitForWindowExposed(&classic));
    QVERIFY(classic.restoreLayout());
    QVERIFY(!classic.findChild<QDockWidget*>("dockQuality")->isVisible());  // the classic arrangement is intact
}

void TestShellParity::providerEntryPointsUseTheOneFactory() {
    QTemporaryDir d;
    MainWindow w(opts(d, QStringLiteral("studio2")));
    Recorder rec;
    rec.install(w.providerFactory());
    // Offline: nothing is built or sent from any entry point.
    QCOMPARE(w.composeWithProvider("ambient", 1), -1);
    QCOMPARE(w.composeWithLocalLlm("ambient", 1), -1);
    w.providerStudio()->setMode(ProviderStudio::Mode::Offline);
    QCOMPARE(w.providerStudio()->checkStatus(), ProviderStudio::Outcome::Gated);
    QVERIFY(rec.list().empty());
    QCOMPARE(rec.sends.load(), 0);
    // Local (mock): compose, connection test and provider check, each through the one factory.
    readyForLocal(w.models());
    const int id = w.composeWithLocalLlm("ambient at 70 bpm in C major, 1 minute", 3);
    QVERIFY(id > 0);
    QVERIFY(w.jobs()->waitFor(id, 60000));
    settle();
    QVERIFY2(w.models()->testConnection().contains("Connected"), "connection test");
    auto* ps = w.providerStudio();
    ps->setConsentPrompter([](const qt::ConsentRequest&) { return qt::ConsentScope::Session; });
    ps->setMode(ProviderStudio::Mode::Local);
    QCOMPARE(ps->checkStatus(), ProviderStudio::Outcome::Done);
    // Claude-like (mock): the composer session, reached through the merged AI composer dock.
    readyForClaude(w.models());
    w.setConsentPrompter([](const qt::ConsentRequest&) { return qt::ConsentScope::Session; });
    w.showPanel(QStringLiteral("dockComposerSession"));
    auto* p = w.composerSession();
    p->providerCheck()->setChecked(true);
    QVERIFY2(p->startFromBrief(), qPrintable(p->statusText()));
    QTRY_VERIFY_WITH_TIMEOUT(!p->isRunning(), 60000);
    QCOMPARE(rec.list(), (std::vector<std::string>{"studio_compose_local", "models_connection_test", "provider_studio_check", "composer_session"}));
}

void TestShellParity::endToEndInStudio2() {
    QTemporaryDir d, ws;
    int notesSaved = 0;
    {
        MainWindow w(opts(d, QStringLiteral("studio2"), ws.path()));
        QVERIFY(w.document()->attached());
        w.show();
        QVERIFY(QTest::qWaitForWindowExposed(&w));
        StudioShell* sh = w.studioShell();
        // Compose (offline, Simple page)
        QVERIFY(sh->switchTo(shell::Workspace::Compose));
        SimpleComposePage* page = sh->composePage();
        QTest::keyClicks(page->promptEdit(), "calm piano in c");
        QTest::mouseClick(page->createButton(), Qt::LeftButton);
        QVERIFY(waitFor([&] { return page->flow().state() == shell::FlowState::Created; }));
        const int composed = noteCount(w.document()->comp());
        QVERIFY(composed > 0);
        // Edit: one gesture through the layered roll's edit path is one undo step
        QVERIFY(sh->switchTo(shell::Workspace::Edit));
        QCOMPARE(sh->pages()->currentWidget(), sh->page(shell::Workspace::Edit));
        LayeredRollEditor* ed = sh->rollEditor();
        QVERIFY(ed);
        const StableId track = ed->layers().active();
        const Track* t = nullptr;
        for (const auto& x : w.document()->comp().tracks)
            if (x.id == track) t = &x;
        QVERIFY(t && !t->notes.empty());
        roll::NoteEdit e;
        e.kind = roll::EditKind::Delete;
        e.targets = {roll::NoteTarget{t->notes.front().id, track}};
        const roll::EditScope scope = ed->currentScope();
        e.scopeToken = scope.token();
        QVERIFY(ed->submit(e, scope).ok());
        settle();
        QCOMPARE(noteCount(w.document()->comp()), composed - 1);
        // Arrange, Analyze, History pages show the same song
        for (auto wsp : {shell::Workspace::Arrange, shell::Workspace::Analyze, shell::Workspace::History}) {
            QVERIFY(sh->switchTo(wsp));
            QCOMPARE(sh->pages()->currentWidget(), sh->page(wsp));
            QCOMPARE(noteCount(w.document()->comp()), composed - 1);  // the one song, unchanged by switching
            QVERIFY(!w.presentation()->revision().isEmpty());
        }
        // Undo the edit (one step), then the song is stored as a version
        QVERIFY(w.document()->canUndo());
        w.document()->undo();
        settle();
        QCOMPARE(noteCount(w.document()->comp()), composed);
        (void)w.document()->revisionToken();  // flush to the workspace
        notesSaved = noteCount(w.document()->comp());
        QVERIFY(w.close());
    }
    MainWindow again(opts(d, QStringLiteral("studio2"), ws.path()));  // reopen
    QVERIFY(again.document()->attached());
    QCOMPARE(noteCount(again.document()->comp()), notesSaved);
}

MG_QTEST_MAIN(test_shell_parity, TestShellParity)
#include "test_shell_parity.moc"
