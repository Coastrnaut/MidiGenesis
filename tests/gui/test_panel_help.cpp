// MG-599 panel help and guided empty states in both shells (offscreen). The oracle is docs/round4/ux/ia-catalogue.json
// read from the source tree (MG_SOURCE_DIR):
// - every dock (minus Studio 2.0 consolidated placeholders) has a help header whose text is the catalogue help of the
//   dock's catalogue owner (verbatim), and the dock still holds a scroll area with its panel inside (MG-402/MG-534);
// - every tab page present, when selected, shows the catalogue help of tab:<dock>/<key>;
// - every catalogued panel has exactly one empty-state rule, and every rule names a catalogued panel;
// - with no song: the Tracks dock (and the Approvals tab in Studio 2.0) show a reason and at most one primary action;
//   with a song that has notes, the Tracks empty state is gone;
// - the help button is focusable, named and emits helpRequested with the catalogue id; an unknown id shows no text;
// - nothing is stored and no network object is created.
#include "mg_test_main.h"
#include <QAbstractButton>
#include <QApplication>
#include <QDockWidget>
#include <QFile>
#include <QLabel>
#include <QNetworkAccessManager>
#include <QPushButton>
#include <QScrollArea>
#include <QSet>
#include <QSignalSpy>
#include <QTabWidget>
#include <QTemporaryDir>
#include <QToolButton>
#include <QtTest>

#include "document.h"
#include "mainwindow.h"
#include "midigenesis/shell/pages.h"
#include "midigenesis/core/json.h"
#include "midigenesis/shell/consolidation.h"
#include "panel_help.h"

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
    o.autosaveDebounceMs = 0;
    return o;
}

struct Item {
    QString kind, name, help;
    QStringList shells, covers;
};

// id -> item, read from the source-tree catalogue
QMap<QString, Item> sourceCatalogue() {
    QMap<QString, Item> out;
    QFile f(QStringLiteral(MG_SOURCE_DIR "/docs/round4/ux/ia-catalogue.json"));
    if (!f.open(QIODevice::ReadOnly)) return out;
    const QByteArray text = f.readAll();
    auto parsed = Json::parse(std::string_view(text.constData(), static_cast<std::size_t>(text.size())));
    if (!parsed.ok()) return out;
    for (const Json& it : parsed.value()["items"].asArray()) {
        Item i;
        i.kind = QString::fromStdString(it["kind"].asString());
        i.name = QString::fromStdString(it["name"].asString());
        i.help = QString::fromStdString(it["help"].asString());
        for (const Json& s : it["shells"].asArray()) i.shells << QString::fromStdString(s.asString());
        for (const Json& c : it["covers"].asArray()) i.covers << QString::fromStdString(c.asString());
        if (it["home"]["type"].asString() == "retire") continue;
        out.insert(QString::fromStdString(it["id"].asString()), i);
    }
    return out;
}

// The catalogue owner of an inventory id in a shell (own item, else the first covering item), computed here.
QString ownerOf(const QMap<QString, Item>& cat, const QString& id, const QString& shell) {
    if (cat.contains(id) && cat.value(id).shells.contains(shell)) return id;
    for (auto it = cat.begin(); it != cat.end(); ++it)
        if (it->shells.contains(shell) && it->covers.contains(id)) return it.key();
    return {};
}

Composition song() {
    Composition c;
    Track t;
    t.id = c.allocateId();
    Note n;
    n.id = c.allocateId();
    n.duration = 480;
    t.notes.push_back(n);
    c.tracks.push_back(t);
    return c;
}

bool isPlaceholder(const QString& shell, QDockWidget* d) {
    return shell == QLatin1String("studio2") && mg::shell::isConsolidatedDock(d->objectName().toStdString());
}

QString tabKey(QWidget* page) {
    const QString t = page->property("mgTab").toString();
    return t.isEmpty() ? page->property("roleView").toString() : t;
}
}  // namespace

class TestPanelHelp : public QObject {
    Q_OBJECT
private slots:
    void everyDockHasCatalogueHelp();
    void everyCataloguePanelHasOneEmptyRule();
    void emptyStatesGuideAndClear();
    void helpButtonAndComponent();
};

void TestPanelHelp::everyDockHasCatalogueHelp() {
    const auto cat = sourceCatalogue();
    QVERIFY(cat.size() > 150);
    for (const QString& shell : {QStringLiteral("studio2"), QStringLiteral("classic")}) {
        QTemporaryDir d;
        MainWindow w(opts(d, shell));
        w.show();
        QVERIFY(QTest::qWaitForWindowExposed(&w));
        int withHelp = 0, tabsChecked = 0, differences = 0;
        QStringList without;
        for (QDockWidget* dock : w.findChildren<QDockWidget*>()) {
            if (dock->window() != &w || isPlaceholder(shell, dock)) continue;
            // MG-596 x MG-600: the Review hub adopted these docks' contents (and their help headers); the docks keep a
            // "Moved to Review" placeholder.
            if (shell == QLatin1String("studio2") && mg::shell::reviewHubDock(dock->objectName().toStdString())) continue;
            auto* sa = qobject_cast<QScrollArea*>(dock->widget());
            QVERIFY2(sa && sa->widget(), qPrintable(dock->objectName()));  // structure kept (MG-534)
            PanelHelpHeader* h = panelHelpHeader(dock);
            const QString owner = ownerOf(cat, QStringLiteral("dock:") + dock->objectName(), shell);
            if (!h || owner.isEmpty()) {
                without << dock->objectName();
                continue;
            }
            ++withHelp;
            QCOMPARE(h->catalogueId(), owner);
            if (h->helpText() != cat.value(owner).help || !h->textLabel()->text().contains(cat.value(owner).help)) {
                ++differences;
                qWarning("%s: help '%s' differs from catalogue '%s'", qPrintable(dock->objectName()), qPrintable(h->helpText()),
                         qPrintable(cat.value(owner).help));
            }
            QVERIFY(h->textLabel()->text().startsWith(cat.value(owner).name));
            // tabs: every page present shows its catalogue help when selected
            dock->show();
            QList<QTabWidget*> tabWidgets = sa->widget()->findChildren<QTabWidget*>();
            if (auto* self = qobject_cast<QTabWidget*>(sa->widget())) tabWidgets.prepend(self);
            for (QTabWidget* tabs : tabWidgets) {
                for (int i = 0; i < tabs->count(); ++i) {
                    const QString key = tabKey(tabs->widget(i));
                    if (key.isEmpty()) continue;
                    const QString tabId = QStringLiteral("tab:%1/%2").arg(dock->objectName(), key);
                    if (!cat.contains(tabId)) continue;  // inner tabs covered by their panel (MG-584 section 7)
                    tabs->setCurrentIndex(i);
                    QTRY_COMPARE(h->tabId(), tabId);
                    QCOMPARE(h->tabHelpText(), cat.value(tabId).help);
                    QVERIFY(h->tabLabel()->isVisibleTo(h) && h->tabLabel()->text().contains(cat.value(tabId).help));
                    ++tabsChecked;
                }
            }
        }
        QVERIFY2(without.isEmpty(), qPrintable(shell + " docks without help: " + without.join(QLatin1Char(' '))));
        QCOMPARE(differences, 0);
        QVERIFY(withHelp >= 10);
        if (shell == QLatin1String("studio2")) QVERIFY(tabsChecked >= 12);  // AI composer and AI providers tabs (MG-596 x MG-600: Compare and Roles tabs are in the Review hub)
        qInfo("panel help %s: %d docks with help, %d without, %d differences, %d tabs checked", qPrintable(shell), withHelp,
              static_cast<int>(without.size()), differences, tabsChecked);
        QVERIFY(w.findChildren<QNetworkAccessManager*>().isEmpty());
    }
}

void TestPanelHelp::everyCataloguePanelHasOneEmptyRule() {
    const auto cat = sourceCatalogue();
    QSet<QString> panels;
    for (auto it = cat.begin(); it != cat.end(); ++it)
        if (it->kind == QLatin1String("dock") || it->kind == QLatin1String("tab") || it->kind == QLatin1String("panel")) panels.insert(it.key());
    QVERIFY(panels.size() > 50);
    QMap<QString, int> count;
    for (const auto& r : emptyRules()) {
        const QString id = QString::fromLatin1(r.panelId);
        count[id] += 1;
        QVERIFY2(panels.contains(id), qPrintable("rule for an unknown panel: " + id));
        if (r.kind == EmptyKind::Never) QVERIFY2(r.never && *r.never, qPrintable(id));
    }
    QStringList missing;
    for (const QString& p : panels) {
        if (!count.contains(p)) missing << p;
        else QVERIFY2(count.value(p) == 1, qPrintable(p));
        QVERIFY(emptyRuleFor(p.toStdString()) != nullptr || !count.contains(p));
    }
    QVERIFY2(missing.isEmpty(), qPrintable("panels without an empty-state rule: " + missing.join(QLatin1Char(' '))));
}

void TestPanelHelp::emptyStatesGuideAndClear() {
    for (const QString& shell : {QStringLiteral("studio2"), QStringLiteral("classic")}) {
        QTemporaryDir d;
        MainWindow w(opts(d, shell));
        // MG-596: the docks below are opened by hand on the Create page; a window with room for both keeps the MG-402
        // automatic fold (which stores its own view state) out of this settings comparison.
        w.resize(1800, 1000);
        w.show();
        QVERIFY(QTest::qWaitForWindowExposed(&w));
        QFile settings(d.filePath("settings.ini"));
        const QByteArray before = settings.open(QIODevice::ReadOnly) ? settings.readAll() : QByteArray();
        settings.close();
        auto* tracks = w.findChild<QDockWidget*>(QStringLiteral("dockTracks"));
        QVERIFY(tracks);
        tracks->show();
        PanelHelpHeader* h = panelHelpHeader(tracks);
        QVERIFY(h);
        QTRY_VERIFY(h->emptyStateShown());
        QVERIFY(!h->emptyReason().isEmpty());
        QVERIFY(h->findChildren<QPushButton*>().size() <= 1);
        QVERIFY(h->primaryButton() && !h->primaryButton()->text().isEmpty() && h->primaryButton()->isVisibleTo(h));
        QVERIFY(!h->primaryButton()->accessibleDescription().isEmpty());
        w.document()->setComposition(song(), "seed");
        QTRY_VERIFY(!h->emptyStateShown());
        if (shell == QLatin1String("studio2")) {
            auto* composer = w.findChild<QDockWidget*>(QStringLiteral("dockComposer"));
            QVERIFY(composer);
            composer->show();
            auto* tabs = composer->findChild<QTabWidget*>(QStringLiteral("composerTabs"));
            QVERIFY(tabs);
            for (int i = 0; i < tabs->count(); ++i)
                if (tabKey(tabs->widget(i)) == QLatin1String("history")) tabs->setCurrentIndex(i);  // MG-596: Approvals is in Review
            PanelHelpHeader* ch = panelHelpHeader(composer);
            QVERIFY(ch);
            QTRY_COMPARE(ch->tabId(), QStringLiteral("tab:dockComposer/history"));
            QTRY_VERIFY(ch->emptyStateShown());  // no song workspace is open in this window
            QVERIFY(!ch->emptyReason().isEmpty());
            QVERIFY(ch->primaryButton() && !ch->primaryButton()->text().isEmpty());
            // the Brief tab is never empty
            for (int i = 0; i < tabs->count(); ++i)
                if (tabKey(tabs->widget(i)) == QLatin1String("brief")) tabs->setCurrentIndex(i);
            QTRY_VERIFY(!ch->emptyStateShown());
        }
        const QByteArray after = settings.open(QIODevice::ReadOnly) ? settings.readAll() : QByteArray();
        QCOMPARE(after, before);
        QVERIFY(w.findChildren<QNetworkAccessManager*>().isEmpty());
    }
}

void TestPanelHelp::helpButtonAndComponent() {
    QWidget host;
    auto* h = new PanelHelpHeader(QStringLiteral("dock:dockTracks"), &host);
    QVERIFY(h->known());
    QVERIFY(!h->helpText().isEmpty());
    QVERIFY(h->helpButton());
    QVERIFY(h->helpButton()->focusPolicy() & Qt::TabFocus);
    QVERIFY(h->helpButton()->accessibleName().contains(h->panelName()));
    QSignalSpy spy(h, &PanelHelpHeader::helpRequested);
    h->helpButton()->click();
    QCOMPARE(spy.count(), 1);
    QCOMPARE(spy.at(0).at(0).toString(), QStringLiteral("dock:dockTracks"));
    h->setTabId(QStringLiteral("tab:dockComposer/brief"));
    h->helpButton()->click();
    QCOMPARE(spy.at(1).at(0).toString(), QStringLiteral("tab:dockComposer/brief"));
    h->setTabId({});
    QVERIFY(h->tabHelpText().isEmpty() && !h->tabLabel()->isVisibleTo(h));
    auto* unknown = new PanelHelpHeader(QStringLiteral("dock:noSuchPanel"), &host);
    QVERIFY(!unknown->known());
    QVERIFY(unknown->helpText().isEmpty() && unknown->textLabel()->text().isEmpty());
    // empty state API: at most one button, hidden without an action
    h->setEmptyState({QStringLiteral("reason"), {}, {}}, nullptr);
    QVERIFY(h->emptyStateShown() && !h->primaryButton()->isVisibleTo(h));
    h->clearEmptyState();
    QVERIFY(!h->emptyStateShown());
}

MG_QTEST_MAIN(test_panel_help, TestPanelHelp)
#include "test_panel_help.moc"
