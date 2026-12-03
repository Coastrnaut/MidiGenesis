// MG-399 dock consolidation in the Studio 2.0 shell (--shell=studio2): the AI providers dock (Setup, Provider studio)
// and the AI composer dock (Session, Workbench) hold the very widget objects of the window's Models, Provider studio,
// Composer session and Composer workbench; the four old docks are never visible over every workspace and level; the
// four View > Panels commands and showPanel() open the matching tab with focus inside it; parity: the hidden Models
// account and key-file controls and their Provider studio twins change the same stored state (fake keys, example.com
// accounts, nothing contacted); the look-alike pairs with different meaning stay visible; every capability-map object
// of the old docks is still present; the classic window keeps its 16 docks with their widgets; no network object.
#include "mg_test_main.h"
#include <QAction>
#include <QComboBox>
#include <QDockWidget>
#include <QFile>
#include <QLabel>
#include <QLineEdit>
#include <QNetworkAccessManager>
#include <QStandardPaths>
#include <QScrollArea>
#include <QTabWidget>
#include <QTemporaryDir>
#include <QtTest>
#include <map>

#include "composer_session.h"
#include "composer_workbench.h"
#include "review_hub.h"
#include "studio_shell.h"
#include "mainwindow.h"
#include "midigenesis/qt/credentials.h"
#include "midigenesis/shell/consolidation.h"
#include "midigenesis/shell/presentation.h"
#include "panels.h"
#include "provider_studio.h"
#include "studio_shell.h"

using namespace mg;
using namespace mg::gui;

// MG-534 wraps docked panels in a frameless QScrollArea (DPI scaling); compare the panel inside it.
static QWidget* inner(QWidget* w) {
    if (auto* sa = qobject_cast<QScrollArea*>(w)) return sa->widget();
    return w;
}

namespace {
const QString kKeyA = "sk-ant-api03-FAKEFAKEFAKE-dockmergeaaaaaaaaaaaa-DA11";
const QString kKeyB = "sk-ant-api03-FAKEFAKEFAKE-dockmergebbbbbbbbbbbb-DB22";
const char* kTarget = "MidiGenesis/test-mg399-memory";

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
    o.credentialStore = std::make_shared<MemoryStore>();
    o.credentialTarget = kTarget;
    return o;
}
void writeKeyFile(const QString& path) {
    QFile f(path);
    QVERIFY(f.open(QIODevice::WriteOnly));
    f.write(("alice@example.com\n" + kKeyA + "\n\nbob@example.com\n" + kKeyB + "\n").toUtf8());
}
QDockWidget* dock(MainWindow& w, const char* name) { return w.findChild<QDockWidget*>(QString::fromLatin1(name)); }
QTabWidget* tabsOf(MainWindow& w, const char* merged) {
    QDockWidget* d = dock(w, merged);
    return d ? qobject_cast<QTabWidget*>(inner(d->widget())) : nullptr;
}
QStringList comboItems(QComboBox* c) {
    QStringList out;
    for (int i = 0; i < c->count(); ++i) out << c->itemText(i);
    return out;
}
}  // namespace

class TestDockConsolidation : public QObject {
    Q_OBJECT
private slots:
    void initTestCase() { QStandardPaths::setTestModeEnabled(true); }
    void mergedDocksHoldTheSameWidgets();
    void oldDocksNeverShownAndCommandsRedirect();
    void parityAccounts();
    void parityKeyFile();
    void lookAlikesStayVisible();
    void classicUnchanged();
};

void TestDockConsolidation::mergedDocksHoldTheSameWidgets() {
    QTemporaryDir d;
    MainWindow w(opts(d, QStringLiteral("studio2")));
    QTabWidget* prov = tabsOf(w, "dockProviders");
    QTabWidget* comp = tabsOf(w, "dockComposer");
    QVERIFY(prov && comp);
    QCOMPARE(prov->objectName(), QStringLiteral("providersTabs"));
    QCOMPARE(comp->objectName(), QStringLiteral("composerTabs"));
    QCOMPARE(prov->count(), 2);
    QVERIFY(comp->count() >= 2);  // Session and Workbench first; later composer features (MG-462+) add their own tabs after them
    QCOMPARE(inner(prov->widget(0)), static_cast<QWidget*>(w.models()));
    QCOMPARE(inner(prov->widget(1)), static_cast<QWidget*>(w.providerStudio()));
    QCOMPARE(inner(comp->widget(0)), static_cast<QWidget*>(w.composerSession()));
    // MG-596 x MG-600: the Workbench tab moved on into the Review page's hub (Proposals); same widget.
    QVERIFY(w.studioShell()->reviewHub());
    QCOMPARE(inner(w.studioShell()->reviewHub()->view("workbench")), static_cast<QWidget*>(w.composerWorkbench()));
    QCOMPARE(prov->tabText(0), QStringLiteral("Setup"));
    QCOMPARE(prov->tabText(1), QStringLiteral("Provider studio"));
    QCOMPARE(comp->tabText(0), QStringLiteral("Session"));
    for (const char* old : {"dockModels", "dockProviderStudio", "dockComposerSession", "dockComposerWorkbench"}) {
        QDockWidget* o = dock(w, old);
        QVERIFY2(o, old);  // the object stays (layouts and lookups by name)
        auto* placeholder = qobject_cast<QLabel*>(inner(o->widget()));  // placeholder naming the new place
        QVERIFY(placeholder && placeholder->text().startsWith(QStringLiteral("Moved to ")));
    }
    // every named object of the old docks' widgets is still reachable inside the merged docks
    for (const char* name : {"studioAccounts", "studioKeyFilePath", "studioLoadKeyFile", "studioMaxRequests", "providerMaxRequests",
                             "providerMaxTokens", "providerStatus", "loopbackConsentRequired", "apiKeyField", "composerWorkbench",
                             "composerSessionPanel"}) {
        QObject* o = w.findChild<QObject*>(QString::fromLatin1(name));
        QVERIFY2(o, name);
        auto* widget = qobject_cast<QWidget*>(o);
        QVERIFY2(widget && (dock(w, "dockProviders")->isAncestorOf(widget) || dock(w, "dockComposer")->isAncestorOf(widget) ||
                            w.studioShell()->reviewHub()->isAncestorOf(widget)), name);
    }
    QVERIFY(w.findChildren<QNetworkAccessManager*>().isEmpty());
}

void TestDockConsolidation::oldDocksNeverShownAndCommandsRedirect() {
    QTemporaryDir d;
    MainWindow w(opts(d, QStringLiteral("studio2")));
    w.show();
    QVERIFY(QTest::qWaitForWindowActive(&w));
    for (shell::Level lv : {shell::Level::Simple, shell::Level::Professional}) {
        QVERIFY(w.studioShell()->setLevel(lv));
        for (shell::Workspace ws : shell::kWorkspaces) {
            QVERIFY(w.studioShell()->switchTo(ws));
            for (const char* old : {"dockModels", "dockProviderStudio", "dockComposerSession", "dockComposerWorkbench"})
                QVERIFY2(!dock(w, old)->isVisible(), old);
        }
    }
    for (const auto& c : shell::consolidatedDocks()) {
        const QString cmd = QString::fromUtf8(c.showCommand.data(), int(c.showCommand.size()));
        QAction* a = w.findChild<QAction*>(cmd);
        QVERIFY2(a, qPrintable(cmd));
        a->trigger();
        if (c.tab == "workbench") {  // MG-596 x MG-600: shown in the Review page's hub (Proposals)
            QVERIFY(w.studioShell()->reviewHub()->viewHere("workbench") && w.composerWorkbench()->isVisible());
            QVERIFY(!dock(w, std::string(c.oldDock).c_str())->isVisible());
            continue;
        }
        QDockWidget* merged = dock(w, c.mergedDock == "dockProviders" ? "dockProviders" : "dockComposer");
        QVERIFY(merged->isVisible());
        auto* tabs = qobject_cast<QTabWidget*>(inner(merged->widget()));
        const QString tab = QString::fromUtf8(c.tab.data(), int(c.tab.size()));
        QCOMPARE(tabs->currentWidget()->property("mgTab").toString(), tab);
        QTRY_VERIFY2(QApplication::focusWidget() && merged->isAncestorOf(QApplication::focusWidget()), qPrintable(cmd));
        QVERIFY(!dock(w, std::string(c.oldDock).c_str())->isVisible());
    }
    // programmatic request by old object name
    w.showPanel(QStringLiteral("dockModels"));
    QVERIFY(dock(w, "dockProviders")->isVisible() && !dock(w, "dockModels")->isVisible());
}

void TestDockConsolidation::parityAccounts() {
    QTemporaryDir d1, d2;
    const QString keys = d1.filePath("keys.txt");
    writeKeyFile(keys);
    MainWindow a(opts(d1, QStringLiteral("studio2")));
    MainWindow b(opts(d2, QStringLiteral("studio2")));
    QVERIFY(a.models()->loadKeyFile(keys));
    QVERIFY(b.models()->loadKeyFile(keys));
    a.providerStudio()->setMode(ProviderStudio::Mode::Claude);
    b.providerStudio()->setMode(ProviderStudio::Mode::Claude);
    // kept: Provider studio switch; hidden twin: Models switch - same pool, same result
    QVERIFY(a.providerStudio()->switchAccount(QStringLiteral("bob@example.com")));
    QVERIFY(b.models()->switchAccount(QStringLiteral("bob@example.com")));
    QCOMPARE(a.models()->activeAccountEmail(), b.models()->activeAccountEmail());
    QCOMPARE(a.models()->activeAccountEmail(), QStringLiteral("bob@example.com"));
    // the hidden list and the kept list show the same accounts (same ModelManager pool)
    auto* hidden = a.findChild<QComboBox*>(QStringLiteral("claudeAccounts"));
    auto* kept = a.findChild<QComboBox*>(QStringLiteral("studioAccounts"));
    QVERIFY(hidden && kept);
    QVERIFY(!hidden->isVisibleTo(a.findChild<QDockWidget*>(QStringLiteral("dockProviders"))));
    for (const QString& item : comboItems(hidden))
        if (item.contains(QStringLiteral("@"))) QVERIFY2(comboItems(kept).join('\n').contains(item.section(' ', 0, 0)), qPrintable(item));
    QVERIFY(a.findChildren<QNetworkAccessManager*>().isEmpty());
}

void TestDockConsolidation::parityKeyFile() {
    QTemporaryDir d1, d2;
    const QString keys = d1.filePath("keys.txt");
    writeKeyFile(keys);
    MainWindow a(opts(d1, QStringLiteral("studio2")));
    MainWindow b(opts(d2, QStringLiteral("studio2")));
    QVERIFY(a.providerStudio()->loadKeyFile(keys));  // kept control's path
    QVERIFY(b.models()->loadKeyFile(keys));          // hidden twin's path
    QCOMPARE(a.models()->providerSettings().keyFilePath, b.models()->providerSettings().keyFilePath);
    QCOMPARE(a.models()->accountPool()->size(), b.models()->accountPool()->size());
    QCOMPARE(a.findChild<QLineEdit*>(QStringLiteral("studioKeyFilePath"))->text(), a.models()->providerSettings().keyFilePath);
    for (const char* name : {"keyFilePath", "loadKeyFile", "claudeAccounts", "switchAccount"}) {
        auto* x = a.findChild<QWidget*>(QString::fromLatin1(name));
        QVERIFY2(x && x->isHidden(), name);
    }
}

void TestDockConsolidation::lookAlikesStayVisible() {
    QTemporaryDir d;
    MainWindow w(opts(d, QStringLiteral("studio2")));
    for (const auto& p : shell::duplicatePairs()) {
        auto* twin = w.findChild<QWidget*>(QString::fromUtf8(p.twin.data(), int(p.twin.size())));
        auto* kept = w.findChild<QWidget*>(QString::fromUtf8(p.kept.data(), int(p.kept.size())));
        QVERIFY(twin && kept);
        QCOMPARE(twin->isHidden(), p.hidden);
        QVERIFY(!kept->isHidden());
        if (!p.hidden)
            QVERIFY(twin->accessibleName() + twin->accessibleDescription() != kept->accessibleName() + kept->accessibleDescription());
    }
}

void TestDockConsolidation::classicUnchanged() {
    QTemporaryDir d;
    MainWindow w(opts(d, QString()));
    QVERIFY(!dock(w, "dockProviders") && !dock(w, "dockComposer"));
    QCOMPARE(inner(dock(w, "dockModels")->widget()), static_cast<QWidget*>(w.models()));
    QCOMPARE(inner(dock(w, "dockProviderStudio")->widget()), static_cast<QWidget*>(w.providerStudio()));
    QCOMPARE(inner(dock(w, "dockComposerSession")->widget()), static_cast<QWidget*>(w.composerSession()));
    QCOMPARE(inner(dock(w, "dockComposerWorkbench")->widget()), static_cast<QWidget*>(w.composerWorkbench()));
    for (const char* name : {"keyFilePath", "loadKeyFile", "claudeAccounts", "switchAccount"})
        QVERIFY2(!w.findChild<QWidget*>(QString::fromLatin1(name))->isHidden(), name);
}

MG_QTEST_MAIN(test_dock_consolidation, TestDockConsolidation)
#include "test_dock_consolidation.moc"

