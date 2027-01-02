// MG-599 panel help and guided empty states in both shells (offscreen). The oracle is resources/ux/ia-catalogue.json
// read from the source tree (MG_SOURCE_DIR):
// - every dock (minus Studio 2.0 consolidated placeholders) has a help header whose text is the catalogue help of the
//   dock's catalogue owner (verbatim), and the dock still holds a scroll area with its panel inside (MG-402/MG-534);
// - every tab page present, when selected, shows the catalogue help of tab:<dock>/<key>;
// - every catalogued panel has exactly one empty-state rule, and every rule names a catalogued panel;
// - with no song: the Tracks dock (and the Approvals tab in Studio 2.0) show a reason and at most one primary action;
//   with a song that has notes, the Tracks empty state is gone;
// - the help button is focusable, named and emits helpRequested with the catalogue id; an unknown id shows no text;
// - nothing is stored and no network object is created;
// - MG-2585, by what the window shows: an empty section is told apart from an empty song; the help view has the five lines
//   of the catalogue and Escape gives the focus back; the Session tab guides until a session exists; zero jobs show no
//   empty state; an empty library shows its reason and a working New song button.
#include "mg_test_main.h"
#include <QAbstractButton>
#include <QAction>
#include <QApplication>
#include <QComboBox>
#include <QDockWidget>
#include <QFile>
#include <QLabel>
#include <QNetworkAccessManager>
#include <QPushButton>
#include <QRegularExpression>
#include <QScrollArea>
#include <QSet>
#include <QSignalSpy>
#include <QTabWidget>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QToolButton>
#include <QtTest>

#include "composer_session.h"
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
    QString current, group, keys;  // MG-2585: what the help view shows besides name and help
};

// id -> item, read from the source-tree catalogue
QMap<QString, Item> sourceCatalogue() {
    QMap<QString, Item> out;
    QFile f(QStringLiteral(MG_SOURCE_DIR "/resources/ux/ia-catalogue.json"));
    if (!f.open(QIODevice::ReadOnly)) return out;
    const QByteArray text = f.readAll();
    auto parsed = Json::parse(std::string_view(text.constData(), static_cast<std::size_t>(text.size())));
    if (!parsed.ok()) return out;
    for (const Json& it : parsed.value()["items"].asArray()) {
        Item i;
        i.kind = QString::fromStdString(it["kind"].asString());
        i.name = QString::fromStdString(it["name"].asString());
        i.help = QString::fromStdString(it["help"].asString());
        i.current = QString::fromStdString(it["current"].asString()).remove(QRegularExpression("\\s*\\(MG-\\d+(, MG-\\d+)*\\)")).trimmed();
        i.keys = QString::fromStdString(it["keys"].asString());
        for (const Json& g : parsed.value()["panels_groups"].asArray())
            if (g["id"].asString() == it["panels_group"].asString()) i.group = QString::fromStdString(g["name"].asString());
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

// MG-2585: the lines the open help view of a header shows, top down.
QStringList shownLines(PanelHelpHeader* h) {
    QStringList out;
    if (!h->helpView() || !h->helpView()->isVisible()) return out;
    for (QLabel* l : h->helpView()->findChildren<QLabel*>(QString(), Qt::FindDirectChildrenOnly)) out << l->text();
    return out;
}

QStringList fiveLines(const Item& i, const QString& before = {}) {
    const auto said = [](const QString& s) { return s.isEmpty() ? QStringLiteral("not listed") : s; };
    return {before + "Panel: " + i.name, before + "Help: " + said(i.help), before + "Home: " + said(i.current),
            before + "Panels group: " + said(i.group), before + "Keys: " + said(i.keys)};
}

// The dock with this tab of its panel in front (an empty key: no tab asked for).
PanelHelpHeader* showPanel(MainWindow& w, const char* dock, const QString& tab = {}) {
    auto* d = w.findChild<QDockWidget*>(QString::fromLatin1(dock));
    if (!d) return nullptr;
    d->show();
    d->raise();
    for (QTabWidget* t : d->findChildren<QTabWidget*>())
        for (int i = 0; i < t->count() && !tab.isEmpty(); ++i)
            if (tabKey(t->widget(i)) == tab) t->setCurrentIndex(i);
    return panelHelpHeader(d);
}

QString named(const QWidget* w) {
    return w ? QStringLiteral("%1 \"%2\"").arg(QLatin1String(w->metaObject()->className()), w->objectName()) : QStringLiteral("none");
}

int openViews() {
    int n = 0;
    for (QWidget* t : QApplication::topLevelWidgets()) n += t->objectName() == QLatin1String("panelHelpView") && t->isVisible();
    return n;
}

const char* kSessionGuide =
    "No composer session has run in this song yet. Start one from a brief or from the MGL plan with the buttons below.";
const char* kSessionPlan =
    "MGL 1\nCOMPOSITION \"Guide\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS\nHARMONY { C | Am | F | G }\n"
    "TRACK BASS { ENGINE bass_root_fifth; ROLE bass }\n";
}  // namespace

class TestPanelHelp : public QObject {
    Q_OBJECT
private slots:
    void everyDockHasCatalogueHelp();
    void everyCataloguePanelHasOneEmptyRule();
    void emptyStatesGuideAndClear();
    void helpButtonAndComponent();
    void emptySectionVsSong();
    void helpViewFieldsAndEscape();
    void sessionTabGuidance();
    void jobsNeverRendered();
    void emptyLibraryRendered();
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

void TestPanelHelp::emptySectionVsSong() {
    QTemporaryDir d;
    MainWindow w(opts(d, QStringLiteral("studio2")));
    w.resize(1800, 1000);
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    Composition c = song();
    c.sections = {Section{"Verse", "verse", 0, 2}, Section{"Chorus", "chorus", 2, 2}, Section{"Ending", "outro", 4, 2}, Section{"", "custom", 6, 2}};
    Note second;
    second.id = c.allocateId();
    second.start = c.timeMap.barToTick(2);
    second.duration = 480;
    c.tracks[0].notes.push_back(second);
    w.document()->setComposition(c, "seed");
    PanelHelpHeader* h = showPanel(w, "dockSectionEdit");
    QVERIFY(h);
    auto* combo = w.findChild<QComboBox*>(QStringLiteral("sectionEditSection"));
    QVERIFY(combo);
    QTRY_COMPARE(combo->count(), 4);
    combo->setCurrentIndex(2);
    QTRY_COMPARE(h->emptyReason(), QStringLiteral("Section Ending has no notes yet; other sections do."));
    QVERIFY(h->primaryButton()->isVisibleTo(h));
    QCOMPARE(h->primaryButton()->text(), QStringLiteral("Compose..."));
    combo->setCurrentIndex(3);  // a section without a label is named by its place
    QTRY_COMPARE(h->emptyReason(), QStringLiteral("Section 4 has no notes yet; other sections do."));
    for (int filled : {0, 1}) {
        combo->setCurrentIndex(filled);
        QTRY_VERIFY(!h->emptyStateShown());
    }
    combo->setCurrentIndex(2);
    QTRY_VERIFY(h->emptyStateShown());
    c.tracks[0].notes.clear();
    w.document()->setComposition(c, "no notes");
    QTRY_COMPARE(h->emptyReason(), QStringLiteral("The song has no notes yet."));
}

void TestPanelHelp::helpViewFieldsAndEscape() {
    const auto cat = sourceCatalogue();
    QTemporaryDir d;
    MainWindow w(opts(d, QStringLiteral("studio2")));
    w.resize(1800, 1000);
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    w.activateWindow();
    w.document()->setComposition(song(), "seed");
    const auto open = [](PanelHelpHeader* h) {  // with the keyboard: on the button, Space
        h->helpButton()->setFocus(Qt::TabFocusReason);
        QTest::keyClick(h->helpButton(), Qt::Key_Space);
    };
    PanelHelpHeader* h = showPanel(w, "dockTracks");
    QVERIFY(h);
    QVERIFY(h->helpButton()->focusPolicy() & Qt::TabFocus);
    open(h);
    QCOMPARE(shownLines(h), fiveLines(cat.value(QStringLiteral("dock:dockTracks"))));
    QCOMPARE(h->helpView()->accessibleName(), QStringLiteral("Help: Tracks"));
    QCOMPARE(h->helpView()->accessibleDescription(), shownLines(h).join(QLatin1Char('\n')));  // the same words for a screen reader
    open(h);
    QCOMPARE(openViews(), 1);
    // opened from a control of the panel (a click that leaves the focus there): Escape gives it back to that control
    QTest::keyClick(h->helpView(), Qt::Key_Escape);
    QCOMPARE(openViews(), 0);
    auto* list = w.findChild<QDockWidget*>(QStringLiteral("dockTracks"))->findChild<QTableWidget*>();
    QVERIFY(list);
    list->setFocus();
    QTRY_COMPARE(QApplication::focusWidget(), list);
    h->helpButton()->click();
    QCOMPARE(openViews(), 1);
    QTest::keyClick(h->helpView(), Qt::Key_Escape);
    QCOMPARE(openViews(), 0);
    QTRY_COMPARE(QApplication::focusWidget(), list);
    // opened with the button: back on the button, in a plain panel and in one with tabs
    for (const auto& [dock, tab] : {std::pair<const char*, QString>{"dockTracks", {}}, {"dockLibrary", {}}, {"dockComposer", QStringLiteral("brief")}}) {
        PanelHelpHeader* p = showPanel(w, dock, tab);
        QVERIFY2(p, dock);
        if (!tab.isEmpty()) QTRY_COMPARE(p->tabId(), QStringLiteral("tab:dockComposer/brief"));
        open(p);
        QStringList want = fiveLines(cat.value(p->catalogueId()));
        if (!tab.isEmpty()) want += fiveLines(cat.value(p->tabId()), QStringLiteral("Tab "));
        QCOMPARE(shownLines(p), want);
        QTest::keyClick(p->helpView(), Qt::Key_Escape);
        QCOMPARE(openViews(), 0);
        QTRY_VERIFY2(QApplication::focusWidget() == p->helpButton(),
                     qPrintable(QStringLiteral("%1: focus %2, active window %3, button visible %4, in window %5 (active %6), its focus %7")
                                    .arg(QLatin1String(dock), named(QApplication::focusWidget()), named(QApplication::activeWindow()))
                                    .arg(p->helpButton()->isVisible())
                                    .arg(named(p->helpButton()->window()))
                                    .arg(p->helpButton()->isActiveWindow())
                                    .arg(named(p->helpButton()->window()->focusWidget()))));
    }
    // every panel of the window: five labelled lines, one view at a time
    int panels = 0;
    for (QDockWidget* dock : w.findChildren<QDockWidget*>()) {
        PanelHelpHeader* p = panelHelpHeader(dock);
        if (!p) continue;
        p->setTabId({});
        p->helpButton()->click();
        QCOMPARE(shownLines(p), fiveLines(cat.value(p->catalogueId())));
        QCOMPARE(openViews(), 1);
        ++panels;
    }
    QVERIFY(panels >= 10);
    for (QWidget* t : QApplication::topLevelWidgets())
        if (t->objectName() == QLatin1String("panelHelpView")) t->close();
    // a field that the catalogue does not hold is said, not left empty
    QCOMPARE(PanelHelpHeader::helpLines(QStringLiteral("dock:noSuchPanel")),
             (QStringList{"Panel: dock:noSuchPanel", "Help: not listed", "Home: not listed", "Panels group: not listed", "Keys: not listed"}));
}

void TestPanelHelp::sessionTabGuidance() {
    QTemporaryDir d;
    auto o = opts(d, QStringLiteral("studio2"));
    o.workspaceDir = d.filePath("song");
    {
        MainWindow w(o);
        w.resize(1800, 1000);
        w.show();
        QVERIFY(QTest::qWaitForWindowExposed(&w));
        PanelHelpHeader* h = showPanel(w, "dockComposer", QStringLiteral("session"));
        QVERIFY(h);
        QTRY_COMPARE(h->tabId(), QStringLiteral("tab:dockComposer/session"));
        QTRY_COMPARE(h->emptyReason(), QString::fromLatin1(kSessionGuide));
        QVERIFY(!h->primaryButton()->isVisibleTo(h));
        ComposerSessionPanel* session = w.composerSession();
        session->setPlanSupplier([] { return QString::fromLatin1(kSessionPlan); });
        QVERIFY2(session->startFromPlan(), qPrintable(session->statusText()));  // offline: no provider is asked for
        QCOMPARE(h->tabId(), QStringLiteral("tab:dockComposer/session"));
        QTRY_VERIFY_WITH_TIMEOUT(!session->isRunning(), 60000);
        QTRY_VERIFY(!h->emptyStateShown());
        QVERIFY(session->service()->persist().ok());
        QVERIFY(w.findChildren<QNetworkAccessManager*>().isEmpty());
    }
    MainWindow again(o);
    again.resize(1800, 1000);
    again.show();
    QVERIFY(QTest::qWaitForWindowExposed(&again));
    PanelHelpHeader* h = showPanel(again, "dockComposer", QStringLiteral("session"));
    QVERIFY(h);
    QVERIFY(again.composerSession()->service()->restoredRecord().has_value());
    QTRY_COMPARE(h->tabId(), QStringLiteral("tab:dockComposer/session"));
    QTRY_VERIFY(!h->emptyStateShown());
}

void TestPanelHelp::jobsNeverRendered() {
    const EmptyRule* rule = emptyRuleFor("dock:dockJobs");
    QVERIFY(rule && rule->kind == EmptyKind::Never);
    QCOMPARE(QString::fromLatin1(rule->never), QStringLiteral("a status list; an empty list is its normal state and needs no action"));
    QTemporaryDir d;
    MainWindow w(opts(d, QStringLiteral("studio2")));
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    PanelHelpHeader* h = showPanel(w, "dockJobs");
    QVERIFY(h);
    QCoreApplication::processEvents();
    for (QTableWidget* t : w.findChild<QDockWidget*>(QStringLiteral("dockJobs"))->findChildren<QTableWidget*>()) QCOMPARE(t->rowCount(), 0);
    QVERIFY(h->isVisible() && !h->emptyStateShown());
}

void TestPanelHelp::emptyLibraryRendered() {
    QTemporaryDir d;
    MainWindow w(opts(d, QStringLiteral("studio2")));
    w.resize(1800, 1000);
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    PanelHelpHeader* h = showPanel(w, "dockLibrary");
    QVERIFY(h);
    auto* table = w.findChild<QDockWidget*>(QStringLiteral("dockLibrary"))->findChild<QTableWidget*>();
    QVERIFY(table);
    QCOMPARE(table->rowCount(), 0);
    QTRY_COMPARE(h->emptyReason(), QStringLiteral("No songs are stored on this computer yet."));
    auto* reason = h->findChild<QLabel*>(QStringLiteral("panelHelpEmptyReason"));
    QVERIFY(reason && reason->isVisible() && reason->text() == h->emptyReason());
    QVERIFY(h->primaryButton()->isVisible() && h->primaryButton()->isEnabled());
    QCOMPARE(h->primaryButton()->text(), QStringLiteral("New song..."));
    auto* newSong = w.findChild<QAction*>(QStringLiteral("actionNewSong"));
    QVERIFY(newSong);
    newSong->disconnect(SIGNAL(triggered(bool)));  // the command is counted, its dialog is not opened
    QSignalSpy ran(newSong, &QAction::triggered);
    h->primaryButton()->click();
    QCOMPARE(ran.count(), 1);
}

MG_QTEST_MAIN(test_panel_help, TestPanelHelp)
#include "test_panel_help.moc"
