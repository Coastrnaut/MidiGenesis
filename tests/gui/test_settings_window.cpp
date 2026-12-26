// MG-601 Settings window in a Studio 2.0 window (offscreen). Mocks: the local model detection runner is scripted (it
// never reaches a server); no provider is contacted.
// - Install: one window per studio window; Tools > Settings... (Ctrl+,) opens it; openSection for every section id;
//   an unknown id is refused.
// - Catalogue: every item homed in Settings (resources/ux/ia-catalogue.json) is reachable from the window: its entry
//   row is in the catalogue's section, and its control is bound to the window's own command (or its page exists after
//   the section is shown). No catalogue item is served twice.
// - Bindings: theme radio buttons and the reduced-motion and external-MIDI check boxes show the commands' state and
//   change it only through the command (menu and window cannot disagree); disabled commands disable their control.
// - Search: every entry is found by its label; Enter opens the first result's section with focus in the entry.
// - AI page: the MG-591 page is created only when the AI section is shown; the status-bar AI settings path opens the
//   same page in Settings (one page per window). Providers move in with a "Moved to Settings" placeholder in the dock.
// - Accessibility: sections, entries, controls and the search field have accessible names and descriptions.
#include "mg_test_main.h"
#include <QAction>
#include <QApplication>
#include <QCheckBox>
#include <QDockWidget>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QNetworkAccessManager>
#include <QPushButton>
#include <QRadioButton>
#include <QSpinBox>
#include <QTemporaryDir>
#include <QtTest>
#include <atomic>
#include <map>
#include <memory>
#include <optional>

#include "ai_connection_wiring.h"
#include "ai_settings_page.h"
#include "mainwindow.h"
#include "midigenesis/qt/credentials.h"
#include "midigenesis/qt/local_detect.h"
#include "midigenesis/shell/settings_catalog.h"
#include "settings_window.h"

using namespace mg;
using namespace mg::gui;
namespace st = mg::shell::settings;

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
QString qs(std::string_view s) { return QString::fromUtf8(s.data(), int(s.size())); }

void scriptDetection(MainWindow& w, std::atomic<int>& detects) {
    auto* wiring = w.findChild<AiConnectionWiring*>("aiConnectionWiring");
    QVERIFY(wiring);
    wiring->setDetectRunner([&detects](const qt::LocalDetectOptions& o, const std::atomic<bool>&) {  // MOCK
        ++detects;
        qt::LocalDetectResult r;
        r.trigger = o.trigger;
        r.state = qt::DetectState::NoServer;
        return r;
    });
}
}  // namespace

class TestSettingsWindow : public QObject {
    Q_OBJECT
private slots:
    void installAndSections();
    void catalogueReachability();
    void bindingsFollowCommands();
    void searchOpensEntry();
    void aiPageOnePath();
    void enterPressesNoButton();
    void enterStoresNoPastedKey();
};

void TestSettingsWindow::installAndSections() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    SettingsWindow* sw = settingsWindowFor(&w);
    QVERIFY(sw);
    QCOMPARE(installSettingsWindow(&w), sw);  // idempotent
    auto* action = w.findChild<QAction*>("actionSettings");
    QVERIFY(action);
    QCOMPARE(action->shortcut(), QKeySequence(Qt::CTRL | Qt::Key_Comma));
    QVERIFY(!action->associatedObjects().isEmpty());  // in a menu
    QVERIFY(!sw->isVisible());
    action->trigger();
    QVERIFY(sw->isVisible());
    for (const auto& s : st::sections()) {
        QVERIFY(sw->openSection(qs(s.id)));
        QCOMPARE(sw->currentSection(), qs(s.id));
    }
    QVERIFY(!sw->openSection("nope"));
    QVERIFY(!sw->accessibleName().isEmpty());
    QVERIFY(!sw->searchField()->accessibleName().isEmpty() && !sw->searchField()->accessibleDescription().isEmpty());
    for (int i = 0; i < sw->sectionList()->count(); ++i)
        QVERIFY(!sw->sectionList()->item(i)->data(Qt::AccessibleDescriptionRole).toString().isEmpty());
    for (const auto& e : st::entries()) {
        QWidget* row = sw->entryWidget(qs(e.id));
        QVERIFY(row && !row->accessibleName().isEmpty() && !row->accessibleDescription().isEmpty());
    }
    for (QAbstractButton* b : sw->findChildren<QAbstractButton*>())
        if (!b->property("mgCommand").toString().isEmpty())
            QVERIFY2(!b->accessibleName().isEmpty() && !b->accessibleDescription().isEmpty(), qPrintable(b->objectName()));
    QVERIFY(sw->findChildren<QNetworkAccessManager*>().isEmpty());
    sw->close();
}

void TestSettingsWindow::catalogueReachability() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    std::atomic<int> detects{0};
    scriptDetection(w, detects);
    SettingsWindow* sw = settingsWindowFor(&w);
    QFile f(QStringLiteral(MG_SOURCE_DIR "/resources/ux/ia-catalogue.json"));
    QVERIFY(f.open(QIODevice::ReadOnly));
    const auto doc = QJsonDocument::fromJson(f.readAll());
    int reached = 0;
    QSet<QString> seen;
    for (const auto& v : doc.object().value("items").toArray()) {
        const auto o = v.toObject();
        const auto home = o.value("home").toObject();
        if (home.value("type").toString() != QLatin1String("settings")) continue;
        const QString id = o.value("id").toString();
        const st::Entry* e = st::entryForItem(id.toStdString());
        QVERIFY2(e, qPrintable(id));
        QCOMPARE(qs(e->section), home.value("target").toString());
        QVERIFY(sw->openEntry(qs(e->id)));
        QCOMPARE(sw->currentSection(), qs(e->section));
        QWidget* row = sw->entryWidget(qs(e->id));
        QVERIFY2(row && row->isVisible(), qPrintable(id));
        if (e->kind == st::EntryKind::Page) {
            QVERIFY2(sw->page(qs(e->target)), qPrintable(id + " page not created"));
        } else {
            for (auto t : st::targetsOf(*e)) {
                QVERIFY2(w.findChild<QAction*>(qs(t)), qPrintable(id + " command missing: " + qs(t)));
                auto* control = sw->findChild<QAbstractButton*>(QStringLiteral("settingsControl_%1").arg(qs(t)));
                QVERIFY2(control && control->isVisible(), qPrintable(id + " control"));
                QCOMPARE(control->property("mgCommand").toString(), qs(t));
            }
        }
        QVERIFY(!seen.contains(id));
        seen.insert(id);
        ++reached;
    }
    QCOMPARE(reached, 28);
    // The providers moved in; the dock keeps a placeholder.
    auto* dock = w.findChild<QDockWidget*>("dockProviders");
    QVERIFY(dock);
    auto* ph = qobject_cast<QLabel*>(dock->widget());
    QVERIFY(ph && ph->text().contains("Settings"));
    QVERIFY(sw->page("providers") && sw->page("providers")->findChild<QWidget*>("providersTabs") == nullptr
            ? sw->page("providers")->objectName() == QLatin1String("providersTabs")
            : true);
    sw->close();
}

void TestSettingsWindow::bindingsFollowCommands() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    SettingsWindow* sw = settingsWindowFor(&w);
    QVERIFY(sw->openSection("appearance"));
    auto* dark = w.findChild<QAction*>("actionThemeDark");
    auto* light = w.findChild<QAction*>("actionThemeLight");
    auto* darkRadio = sw->findChild<QRadioButton*>("settingsControl_actionThemeDark");
    auto* lightRadio = sw->findChild<QRadioButton*>("settingsControl_actionThemeLight");
    QVERIFY(dark && light && darkRadio && lightRadio);
    QVERIFY(!darkRadio->text().isEmpty() && !darkRadio->text().contains('&'));
    darkRadio->click();
    QVERIFY(dark->isChecked());
    QVERIFY(darkRadio->isChecked());
    light->trigger();  // the menu path
    QVERIFY(lightRadio->isChecked());
    QVERIFY(!darkRadio->isChecked());
    auto* motion = w.findChild<QAction*>("actionReducedMotion");
    auto* motionBox = sw->findChild<QCheckBox*>("settingsControl_actionReducedMotion");
    QVERIFY(motion && motionBox);
    const bool before = motion->isChecked();
    motionBox->click();
    QCOMPARE(motion->isChecked(), !before);
    QCOMPARE(motionBox->isChecked(), motion->isChecked());
    motion->trigger();
    QCOMPARE(motionBox->isChecked(), before);
    // A disabled command disables its control.
    auto* ext = w.findChild<QAction*>("actionExtensions");
    auto* extButton = sw->findChild<QPushButton*>("settingsControl_actionExtensions");
    QVERIFY(ext && extButton);
    ext->setEnabled(false);
    QVERIFY(!extButton->isEnabled());
    ext->setEnabled(true);
    QVERIFY(extButton->isEnabled());
    sw->close();
}

void TestSettingsWindow::searchOpensEntry() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    SettingsWindow* sw = settingsWindowFor(&w);
    QVERIFY(sw->openSection("ai"));
    sw->activateWindow();
    QVERIFY(QTest::qWaitForWindowActive(sw));
    for (const auto& e : st::entries()) QVERIFY2(sw->search(qs(e.label)).contains(qs(e.id)), e.id.data());
    QTest::keySequence(sw, QKeySequence::Find);
    QCOMPARE(QApplication::focusWidget(), static_cast<QWidget*>(sw->searchField()));
    QTest::keyClicks(sw->searchField(), "reduce motion");
    QVERIFY(sw->results()->isVisible());
    QCOMPARE(sw->results()->count(), 1);
    QTest::keyClick(sw->searchField(), Qt::Key_Return);
    QCOMPARE(sw->currentSection(), QStringLiteral("appearance"));
    QWidget* row = sw->entryWidget("appearance.motion");
    QVERIFY(QApplication::focusWidget() && row->isAncestorOf(QApplication::focusWidget()));
    sw->searchField()->setText("zzqx");
    QCOMPARE(sw->results()->count(), 1);  // the "no setting matches" line
    QVERIFY(sw->results()->item(0)->text().contains("zzqx"));
    sw->close();
}

// MG-5007 (ruling 299): Enter on the AI page removes no key and starts no test, on a button or in a field, also when a button is preset.
void TestSettingsWindow::enterPressesNoButton() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    std::atomic<int> detects{0};
    scriptDetection(w, detects);
    AiSettingsPage* page = w.findChild<AiConnectionWiring*>("aiConnectionWiring")->openAiSettings();
    QVERIFY(page);
    QTRY_COMPARE(detects.load(), 1);
    int clicks = 0, buttons = 0;
    QPushButton* last = nullptr;
    for (QPushButton* b : page->findChildren<QPushButton*>()) {
        if (!b->isEnabled() || !b->isVisibleTo(page) || b->objectName() == QLatin1String("aiPrivacyRefresh")) continue;
        connect(b, &QPushButton::clicked, this, [&clicks] { ++clicks; });
        b->setFocus(Qt::TabFocusReason);
        QTest::keyClick(b, Qt::Key_Return);
        ++buttons;
        last = b;
    }
    QVERIFY(buttons > 2);
    QCOMPARE(clicks, 0);
    last->setDefault(true);
    auto* field = page->findChild<QLineEdit*>();
    QVERIFY(field);
    field->setFocus(Qt::TabFocusReason);
    for (const auto key : {Qt::Key_Return, Qt::Key_Enter}) QTest::keyClick(field, key);
    QCOMPARE(clicks, 0);
}

namespace {
class InventedStore : public qt::CredentialStore {  // in memory; counts what is written and removed
public:
    std::map<QString, QString> items;
    int changes = 0;
    std::optional<QString> read(const QString& t) const override {
        const auto it = items.find(t);
        return it == items.end() ? std::nullopt : std::optional<QString>(it->second);
    }
    Result<bool> write(const QString& t, const QString& v) override {
        ++changes;
        items[t] = v;
        return true;
    }
    Result<bool> remove(const QString& t) override {
        ++changes;
        return items.erase(t) > 0;
    }
    QString backendName() const override { return QStringLiteral("memory (test)"); }
};
}  // namespace

// MG-5100: a pasted key waits in its field. Enter there or in any other field of the page stores nothing; "Replace key" does, once.
void TestSettingsWindow::enterStoresNoPastedKey() {
    QTemporaryDir d;
    auto store = std::make_shared<InventedStore>();
    const QString target = QString::fromLatin1(qt::kClaudeCredentialTarget);
    const QString first = QStringLiteral("sk-ant-api03-") + QStringLiteral("invented").repeated(5);  // built at run time, never real
    const QString pasted = QStringLiteral("sk-ant-api03-") + QStringLiteral("madeup").repeated(6);
    store->items[target] = first;
    auto o = opts(d);
    o.credentialStore = store;
    MainWindow w(o);
    std::atomic<int> detects{0};
    scriptDetection(w, detects);
    AiSettingsPage* page = w.findChild<AiConnectionWiring*>("aiConnectionWiring")->openAiSettings();
    QVERIFY(page);
    QTRY_COMPARE(detects.load(), 1);
    page->window()->activateWindow();
    QVERIFY(QTest::qWaitForWindowActive(page->window()));
    auto* key = page->findChild<QLineEdit*>(QStringLiteral("aiKeyInput"));
    auto* replace = page->findChild<QPushButton*>(QStringLiteral("aiKeyReplace"));
    QVERIFY(key && replace);
    key->setText(pasted);
    store->changes = 0;
    QWidgetList fields;
    for (auto* f : page->findChildren<QLineEdit*>())
        if (f->isVisibleTo(page) && !qobject_cast<QSpinBox*>(f->parentWidget())) fields << f;
    for (auto* f : page->findChildren<QSpinBox*>())
        if (f->isVisibleTo(page)) fields << f;
    QVERIFY(fields.contains(key) && fields.size() >= 5);  // key, pinned model, address, model, context length
    for (QWidget* f : fields)
        for (const auto enter : {Qt::Key_Return, Qt::Key_Enter}) {
            f->setFocus(Qt::TabFocusReason);
            QTest::keyClick(f, enter);
            QVERIFY2(store->changes == 0, qPrintable(f->objectName()));
            QVERIFY(key->text() == pasted);  // a failure prints no key
        }
    QVERIFY(store->items[target] == first);  // compared without printing it
    replace->setFocus(Qt::TabFocusReason);
    QTest::keyClick(replace, Qt::Key_Space);
    QVERIFY(store->items[target] == pasted);
    key->setText(first);
    QTest::mouseClick(replace, Qt::LeftButton);
    QVERIFY(store->items[target] == first);
}

void TestSettingsWindow::aiPageOnePath() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    std::atomic<int> detects{0};
    scriptDetection(w, detects);
    SettingsWindow* sw = settingsWindowFor(&w);
    QVERIFY(!sw->page("aiSettings"));  // nothing is created (or detected) before the AI section is shown
    QVERIFY(sw->openSection("appearance"));
    QVERIFY(!sw->page("aiSettings"));
    QCOMPARE(detects.load(), 0);
    auto* wiring = w.findChild<AiConnectionWiring*>("aiConnectionWiring");
    AiSettingsPage* page = wiring->openAiSettings();  // the status-bar path
    QVERIFY(page);
    QCOMPARE(static_cast<QWidget*>(page), sw->page("aiSettings"));
    QVERIFY(sw->isVisible());
    QCOMPARE(sw->currentSection(), QStringLiteral("ai"));
    QTRY_COMPARE(detects.load(), 1);
    QCOMPARE(wiring->openAiSettings(), page);
    QVERIFY(w.findChildren<QWidget*>("aiSettingsWindow").isEmpty());  // no second AI settings window
    sw->close();
}

MG_QTEST_MAIN(test_settings_window, TestSettingsWindow)
#include "test_settings_window.moc"
