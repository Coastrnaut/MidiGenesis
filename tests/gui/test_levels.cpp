// MG-602 Simple and Professional levels in a Studio 2.0 window (offscreen) over a real temporary song workspace.
// - Per level against the catalogue (resources/ux/ia-catalogue.json): at Simple every catalogued AI composer and
//   Compare tab is shown exactly when the catalogue rule puts it at Simple; uncatalogued tabs (the MG-592 Compose with
//   AI step tab) are shown; every open catalogued dock is Simple; Review hub sections and actions follow the same rule;
//   at Professional every tab, section and action is shown.
// - View only: switching Simple <-> Professional (header switch, Ctrl+Shift+L dispatch) keeps the song revision, the
//   tab widgets (same objects, same count), the settings other than the level and the dock widgets' contents; docks
//   closed at Simple come back at Professional.
// - Switch any time: works from every workspace and back.
#include "mg_test_main.h"
#include <QAction>
#include <QApplication>
#include <QDockWidget>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSettings>
#include <QTabWidget>
#include <QTemporaryDir>
#include <QtTest>
#include <memory>

#include "document.h"
#include "level_presenter.h"
#include "midigenesis/qt/transport.h"
#include "mainwindow.h"
#include "midigenesis/shell/layout.h"
#include "midigenesis/shell/levels.h"
#include "midigenesis/shell/review_hub.h"
#include "review_hub.h"
#include "review_hub_wiring.h"
#include "shell_presentation.h"
#include "studio_shell.h"

using namespace mg;
using namespace mg::gui;
namespace lv = mg::shell::levels;
using mg::shell::Level;

namespace {
MainWindow::Options opts(QTemporaryDir& d, const QString& workspace) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.shell = QStringLiteral("studio2");
    o.workspaceDir = workspace;
    return o;
}
QString qs(std::string_view s) { return QString::fromUtf8(s.data(), int(s.size())); }

struct CatalogueRule {
    QHash<QString, bool> simple;  // catalogue id -> shown at Simple (rule over the catalogue facts)
    bool load() {
        QFile f(QStringLiteral(MG_SOURCE_DIR "/resources/ux/ia-catalogue.json"));
        if (!f.open(QIODevice::ReadOnly)) return false;
        for (const auto& v : QJsonDocument::fromJson(f.readAll()).object().value("items").toArray()) {
            const auto o = v.toObject();
            bool newUser = false;
            for (const auto& u : o.value("users").toArray()) newUser = newUser || u.toString() == QLatin1String("new_user");
            const QByteArray id = o.value("id").toString().toUtf8();
            const QByteArray home = o.value("home").toObject().value("type").toString().toUtf8();
            lv::ItemFacts facts{std::string_view(id.constData(), std::size_t(id.size())), o.value("primary").toBool(), newUser,
                            std::string_view(home.constData(), std::size_t(home.size()))};
            simple.insert(o.value("id").toString(), lv::minimumLevel(facts) == Level::Simple);
        }
        return !simple.isEmpty();
    }
};

[[maybe_unused]] QStringList tabState(QTabWidget* t) {
    QStringList out;
    for (int i = 0; i < t->count(); ++i)
        out << QStringLiteral("%1=%2").arg(t->widget(i)->property("mgTab").toString()).arg(t->isTabVisible(i));
    return out;
}
}  // namespace

class TestLevels : public QObject {
    Q_OBJECT
private slots:
    void perLevelAgainstCatalogue();
    void viewOnlyAndSwitchAnytime();
};

void TestLevels::perLevelAgainstCatalogue() {
    CatalogueRule rule;
    QVERIFY(rule.load());
    QTemporaryDir d, song;
    MainWindow w(opts(d, song.filePath("song")));
    auto* presenter = w.findChild<LevelPresenter*>("levelPresenter");
    QVERIFY(presenter);
    std::unique_ptr<ReviewHub> hub(buildReviewHub(&w, nullptr, {false}));
    presenter->addReviewHub(hub.get());
    w.show();
    for (Level l : {Level::Simple, Level::Professional, Level::Simple}) {
        QVERIFY(w.studioShell()->setLevel(l));
        QCOMPARE(presenter->applied(), l);
        int checked = 0;
        for (const char* tabsName : {"composerTabs", "compareTabs"}) {
            QTabWidget* tabs = w.findChild<QTabWidget*>(tabsName);
            if (!tabs) tabs = hub->findChild<QTabWidget*>(tabsName);  // the Compare dock lives in the Review hub
            QVERIFY(tabs);
            const QString dock = tabsName == QByteArray("composerTabs") ? "dockComposer" : "dockCompare";
            for (int i = 0; i < tabs->count(); ++i) {
                const QString id = QStringLiteral("tab:%1/%2").arg(dock, tabs->widget(i)->property("mgTab").toString());
                const bool want = l == Level::Professional || !rule.simple.contains(id) || rule.simple.value(id);
                QVERIFY2(tabs->isTabVisible(i) == want, qPrintable(id));
                ++checked;
            }
        }
        QVERIFY(checked >= 20);
        for (const auto& p : mg::shell::panelCatalog()) {
            auto* dock = w.findChild<QDockWidget*>(qs(p.dock));
            if (!dock || !dock->isVisible() || l == Level::Professional) continue;
            const QString id = "dock:" + qs(p.dock);
            QVERIFY2(!rule.simple.contains(id) || rule.simple.value(id), qPrintable(id + " open at Simple"));
        }
        for (const auto& a : mg::shell::review::actions()) {
            QString item = qs(a.item);
            if (item.isEmpty() && a.kind == mg::shell::review::ActionKind::View && a.subview.empty())
                item = qs(mg::shell::review::findView(a.target)->item);
            if (item.isEmpty() && a.kind == mg::shell::review::ActionKind::Inbox) item = "tab:dockComposer/approvals";
            const bool want = l == Level::Professional || (!item.isEmpty() && rule.simple.value(item, false));
            QVERIFY2(hub->actionVisible(qs(a.id)) == want, a.id.data());
        }
    }
    // The core table equals the rule over the catalogue.
    for (auto it = rule.simple.begin(); it != rule.simple.end(); ++it)
        QVERIFY2(lv::itemVisibleAt(it.key().toStdString(), Level::Simple) == it.value(), qPrintable(it.key()));
}

void TestLevels::viewOnlyAndSwitchAnytime() {
    QTemporaryDir d, song;
    MainWindow w(opts(d, song.filePath("song")));
    w.resize(1600, 1000);  // large enough that no panel area folds by itself (MG-402)
    w.show();
    auto* shell = w.studioShell();
    auto* presenter = w.findChild<LevelPresenter*>("levelPresenter");
    QVERIFY(presenter);
    auto* composer = w.findChild<QTabWidget*>("composerTabs");
    QVERIFY(composer);
    QList<QWidget*> pages;
    for (int i = 0; i < composer->count(); ++i) pages << composer->widget(i);
    QVERIFY(shell->setLevel(Level::Professional));
    auto* roles = w.findChild<QDockWidget*>("dockRoles");
    QVERIFY(roles);
    Composition c;
    Track t;
    t.id = c.allocateId();
    t.name = "Keys";
    for (int i = 0; i < 8; ++i) t.notes.push_back({c.allocateId(), i * 480, 480, 60 + i, 90});
    c.tracks.push_back(t);
    w.document()->setComposition(c, "seed");
    const auto& track = w.document()->comp().tracks.front();
    QVERIFY(shell->selection().selectTrack(track.id));
    QVERIFY(shell->selection().setNotes({track.notes[1].id, track.notes[2].id}));
    w.findChild<QAction*>("actionPlay")->trigger();
    QVERIFY(w.transport()->isPlaying());
    w.transport()->seek(1.0);  // without an audio device the position moves only when it is set
    const auto selected = shell->selection().notes();
    const auto active = shell->selection().activeTrack();
    const auto playing = w.transport()->snapshot();
    QVERIFY(playing.position > 0.0);
    roles->show();  // a Professional panel the person opened
    QWidget* rolesContent = roles->widget();
    const QString revision = w.presentation()->revision();
    QSettings before(d.filePath("settings.ini"), QSettings::IniFormat);
    QStringList keysBefore = before.allKeys();
    for (auto ws : {mg::shell::Workspace::Compose, mg::shell::Workspace::Edit, mg::shell::Workspace::Arrange,
                    mg::shell::Workspace::Analyze, mg::shell::Workspace::History}) {
        QVERIFY(shell->switchTo(ws));
        QVERIFY(w.presentation()->dispatch(QStringLiteral("actionToggleLevel"), mg::shell::CommandSource::Shortcut));
        QCOMPARE(shell->level(), Level::Simple);
        QVERIFY(w.presentation()->dispatch(QStringLiteral("actionToggleLevel"), mg::shell::CommandSource::Shortcut));
        QCOMPARE(shell->level(), Level::Professional);
    }
    QCOMPARE(w.presentation()->revision(), revision);
    // MG-602 FR-004: the selection and the transport are as they were.
    QVERIFY(shell->selection().notes() == selected);
    QCOMPARE(shell->selection().activeTrack(), active);
    QVERIFY(w.transport()->isPlaying());
    QCOMPARE(w.transport()->snapshot().position, playing.position);
    QCOMPARE(w.transport()->snapshot().contentKey, playing.contentKey);
    QCOMPARE(composer->count(), pages.size());
    for (int i = 0; i < composer->count(); ++i) QCOMPARE(composer->widget(i), pages.at(i));
    for (int i = 0; i < composer->count(); ++i) QVERIFY(composer->isTabVisible(i));
    QCOMPARE(roles->widget(), rolesContent);
    // Docks closed at Simple come back at Professional.
    QVERIFY(shell->switchTo(mg::shell::Workspace::Edit));
    roles->show();
    QVERIFY(shell->setLevel(Level::Simple));
    QVERIFY(!roles->isVisible());
    QVERIFY(presenter->closedDocks().contains("dockRoles"));
    QVERIFY(shell->setLevel(Level::Professional));
    QVERIFY(presenter->closedDocks().isEmpty());
    QVERIFY(!roles->isHidden());
    // Only view preferences changed in the settings (level, layout, workspace and view keys).
    QSettings after(d.filePath("settings.ini"), QSettings::IniFormat);
    for (const QString& k : after.allKeys())
        if (!keysBefore.contains(k))
            QVERIFY2(k.startsWith("shell/") || k.startsWith("ui/") || k.startsWith("view"), qPrintable(k));
}

MG_QTEST_MAIN(test_levels, TestLevels)
#include "test_levels.moc"
