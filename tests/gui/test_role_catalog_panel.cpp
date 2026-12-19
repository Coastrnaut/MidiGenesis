// MG-467 role catalog panel (offscreen): legacy mode shows the 20 roles with capabilities and says work is recorded in a
// song workspace; on a real SQLite song workspace with a stored durable session the roles show available, assigned,
// skipped, completed and contract only by symbol, word and token colour with exact counts; the source can be switched
// (newest session by default, an older one, none); keyboard moves the role and the detail follows; every control is
// named; no percentages; reading writes nothing.
#include "mg_test_main.h"
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QtTest>

#include "accessible_naming.h"
#include "agent_viz_style.h"
#include "document.h"
#include "theme_palette.h"
#include "midigenesis/orchestration/agent_viz.h"
#include "midigenesis/orchestration/session_service.h"
#include "midigenesis/orchestration/task_dag.h"
#include "role_catalog_panel.h"

using namespace mg;
using namespace mg::gui;

namespace {
int rowOf(const orch::RoleCatalog& c, const char* role) {
    for (std::size_t i = 0; i < c.entries.size(); ++i)
        if (c.entries[i].id == role) return static_cast<int>(i);
    return -1;
}
QString digest(ws::WorkspaceService& svc) {
    auto r = svc.store().read().value();
    QString d = QString::number(r->maxSequence().value());
    auto sessions = r->sessions().value();
    for (const auto& s : sessions) {
        auto tasks = r->tasks(s.id).value();
        for (const auto& t : tasks) d += QString::fromStdString(t.id.str()) + QString::number(t.updatedAt.ms);
    }
    d += QString::number(r->events(100000).value().size());
    return d;
}
}  // namespace

class TestRoleCatalogPanel : public QObject {
    Q_OBJECT
private slots:
    void legacyShowsCapabilities() {
        StudioDocument doc;
        RoleCatalogPanel panel(&doc);
        panel.show();
        QVERIFY(QTest::qWaitForWindowExposed(&panel));
        const auto defects = namingDefects(&panel);
        for (const auto& d : defects) qWarning() << d.rule << d.path << d.name << d.detail;
        QVERIFY(defects.isEmpty());
        QCOMPARE(panel.roleCount(), 20);
        QCOMPARE(panel.sourceCount(), 1);
        QVERIFY(panel.statusText().contains("recorded only in a song workspace"));
        QVERIFY(panel.listingText().contains("contract only"));
        QVERIFY(!panel.listingText().contains("assigned"));
    }

    void themeFollowsTokenPalette() {
        // The studio's token palettes name the theme; high contrast uses its own status tokens (FR-010).
        StudioDocument doc;
        for (const char* theme : {"light", "dark", "high-contrast"}) {
            RoleCatalogPanel panel(&doc);
            panel.setPalette(tokenPalette(QString::fromLatin1(theme)));
            QCOMPARE(agentVizTheme(&panel), QString::fromLatin1(theme));
            panel.refresh();
            const int row = rowOf(panel.catalog(), "coordinator");  // contract only (MG-1589: percussion is runnable)
            QCOMPARE(panel.roleColor(row), QColor(QString::fromStdString(*orch::vizThemeColor(theme, "textDisabled"))));
        }
    }

    void attachedSessionStatuses() {
        QTemporaryDir dir;
        StudioDocument doc;
        QVERIFY(doc.attachWorkspace(dir.filePath("ws")).ok());
        auto* svc = doc.workspaceService();
        QVERIFY(svc);
        orch::SessionService sessions(svc->store());
        orch::DurableSessionConfig cfg;
        cfg.branch = "main";
        auto older = sessions.create(cfg, orch::planSongDag({{"verse", 1, 8}}).value(), orch::TaskActor::user());
        QVERIFY(older.ok());
        auto id = [&](const char* key) { return older.value().task(key)->record.id; };
        const auto sys = orch::TaskActor::systemActor();
        QVERIFY(sessions.transition(id("form@song"), orch::TaskState::Queued, 0, orch::TaskState::Ready, sys, "").ok());
        QVERIFY(sessions.transition(id("form@song"), orch::TaskState::Ready, 1, orch::TaskState::Running, sys, "").ok());
        QVERIFY(sessions.transition(id("form@song"), orch::TaskState::Running, 2, orch::TaskState::Succeeded, sys, "").ok());
        QVERIFY(sessions.transition(id("harmony@song"), orch::TaskState::Queued, 0, orch::TaskState::Ready, sys, "").ok());
        QVERIFY(sessions.transition(id("harmony@song"), orch::TaskState::Ready, 1, orch::TaskState::Running, sys, "").ok());
        QVERIFY(sessions.transition(id("bass@s01"), orch::TaskState::Queued, 0, orch::TaskState::Cancelled, orch::TaskActor::user(), "").ok());

        RoleCatalogPanel panel(&doc);
        panel.show();
        QVERIFY(QTest::qWaitForWindowExposed(&panel));
        QCOMPARE(panel.sourceCount(), 2);  // none + one session
        QCOMPARE(panel.roleCount(), 20);
        const auto& cat = panel.catalog();
        QVERIFY(cat.source.session == older.value().record.id);
        const int form = rowOf(cat, "form_specialist"), harmony = rowOf(cat, "harmony_specialist"), bass = rowOf(cat, "bass_specialist"),
                  theorist = rowOf(cat, "music_theorist"), perc = rowOf(cat, "coordinator");  // contract only
        QVERIFY(panel.roleText(form).contains("completed"));
        QVERIFY(panel.roleText(harmony).contains("assigned") && panel.roleText(harmony).contains("1 running of 1"));
        QVERIFY(panel.roleText(bass).contains("skipped"));
        QVERIFY(panel.roleText(theorist).contains("available"));
        QVERIFY(panel.roleText(perc).contains("contract only"));
        // Symbols differ and lead each line; colours follow the status tokens of the light theme.
        QVERIFY(panel.roleText(form).startsWith(QString::fromUtf8(orch::vizCue("completed").symbol.data())));
        QVERIFY(panel.roleColor(form) != panel.roleColor(harmony));
        QCOMPARE(panel.roleColor(form), QColor(QString::fromStdString(*orch::vizThemeColor("light", "statusAccepted"))));
        for (int r = 0; r < panel.roleCount(); ++r) QVERIFY(!orch::containsPercentOrEstimate(panel.roleText(r).toStdString()));
        QVERIFY(panel.statusText().contains("1 completed"));

        // MG-3517: the details say which specialists an AI song does not use.
        panel.selectRole(harmony);
        QVERIFY2(panel.detailText().contains("AI song: not run"), qPrintable(panel.detailText()));
        panel.selectRole(theorist);
        QVERIFY2(!panel.detailText().contains("AI song: not run"), qPrintable(panel.detailText()));

        // Keyboard: Down moves the current role, the detail follows.
        panel.selectRole(0);
        auto* list = panel.findChild<QWidget*>("roleCatalogList");
        QVERIFY(list);
        list->setFocus();
        QTest::keyClick(list, Qt::Key_Down);
        QVERIFY(panel.detailText().contains(QString::fromStdString(cat.entries[1].title)));

        // A newer session becomes the default after Refresh only if nothing was chosen; switching sources by index.
        const QString before = digest(*svc);
        auto newer = sessions.create(cfg, orch::planSongDag({{"chorus", 1, 4}}).value(), orch::TaskActor::user());
        QVERIFY(newer.ok());
        const QString afterCreate = digest(*svc);
        panel.refresh();
        QCOMPARE(panel.sourceCount(), 3);
        QVERIFY(panel.catalog().source.session == older.value().record.id);  // the person's choice is kept
        QVERIFY(panel.selectSource(1));
        QVERIFY(panel.catalog().source.session == newer.value().record.id);
        QVERIFY(panel.roleText(form).contains("assigned"));
        QVERIFY(panel.selectSource(0));
        QVERIFY(panel.roleText(form).contains("available"));
        QCOMPARE(digest(*svc), afterCreate);  // reading wrote nothing
        QVERIFY(before != afterCreate);
        QVERIFY(namingDefects(&panel).isEmpty());
    }
};

MG_QTEST_MAIN(test_role_catalog_panel, TestRoleCatalogPanel)
#include "test_role_catalog_panel.moc"
