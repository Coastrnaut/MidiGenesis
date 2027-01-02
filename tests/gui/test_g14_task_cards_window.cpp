// MG-2524 user path (group 14, part 2): the studio window opens a song folder whose session has three tasks with stored
// results, one of them damaged on disk. The Task cards tab of the real window shows every card: the damaged one says
// "last result: unreadable (<code>) <record>", the others show their results as before. Before MG-2524 the whole tab
// said the cards could not be read. The path only reads (no stored state is written by it), so no kill step applies.
// Offscreen, offline, nothing sent.
#include "mg_test_main.h"
#include <QDir>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QTemporaryDir>
#include <QtTest>
#include <optional>

#include "document.h"
#include "mainwindow.h"
#include "midigenesis/orchestration/candidate_store.h"
#include "midigenesis/orchestration/result_ingestion.h"
#include "midigenesis/orchestration/session_service.h"
#include "midigenesis/orchestration/task_dag.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "midigenesis/workspace_qt/sqlite_store.h"
#include "role_task_cards_panel.h"

using namespace mg;
using namespace mg::gui;

namespace {
constexpr Tick kBar = 1920;

MainWindow::Options studio(QTemporaryDir& d, const QString& song) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.autosaveDebounceMs = 0;
    o.audioDevice = false;
    o.shell = QStringLiteral("studio2");
    o.workspaceDir = song;
    return o;
}

Composition bassSong() {
    Composition c;
    c.title = "Cards";
    Track t;
    t.id = c.allocateId();
    t.name = "Bass";
    for (int b = 0; b < 12; ++b) t.notes.push_back({c.allocateId(), b * kBar, 480, 40, 90});
    c.tracks = {t};
    return c;
}

int g_step = 0;
std::nullopt_t fail(int step) {
    g_step = step;
    return std::nullopt;
}

struct Made {
    std::string damagedRecord;
    std::vector<std::string> keys;  // the three tasks with results
};

// A song folder with a session; three tasks get a stored result each; the second one's record is damaged on disk.
std::optional<Made> makeSong(const QString& folder) {
    {
        StudioDocument doc;
        if (!doc.attachWorkspace(folder).ok() || !doc.shutdown().ok()) return fail(1);
    }
    const QString db = QDir(folder).filePath(QString::fromLatin1(ws::kDatabaseFileName));
    Made m;
    {
        auto store = ws::sqliteStoreOpener()(db.toStdString(), false);
        if (!store.ok()) return fail(2);
        auto svc = ws::WorkspaceService::open(*store.value());
        if (!svc.ok()) return fail(3);
        auto person = ws::DocumentBridge::attach(svc.value());
        if (!person.ok() || !person.value().edit(bassSong(), "seed").ok()) return fail(4);
        orch::SessionService sessions(*store.value());
        orch::DurableSessionConfig cfg;
        cfg.branch = "main";
        auto made = sessions.create(cfg, orch::planSongDag({{"verse", 1, 12}}).value(), orch::TaskActor::user());
        if (!made.ok()) return fail(5);
        int pitch = 43;
        for (const char* key : {"form@song", "harmony@song", "motif@song"}) {
            const auto* t = made.value().task(key);
            if (!t) return fail(6);
            const auto base = svc.value().snapshot("main").value();
            orch::NotePatch p;
            p.add = {orch::NoteAdd{"Bass", pitch++, 2 * kBar + 960, 240, 90}};
            const auto r = orch::checkNotePatch(base.envelope.score, orch::IngestScope::bars(t->record.role, 1, 12, {"Bass"}), p);
            if (r.outcome != orch::IngestOutcome::Accepted) return fail(7);
            auto c = orch::storeIngestedCandidate(svc.value(), ws::processIdGenerator(), t->record.id,
                                                  orch::CandidateProvenance{t->record.role, "offline", "scripted-mock", true}, base, r,
                                                  ws::UtcTime{1700000002000});
            if (!c.ok()) return fail(8);
            m.keys.push_back(key);
            if (std::string(key) == "harmony@song") m.damagedRecord = c.value().recordHash;
        }
    }
    bool ok = false;
    {
        QSqlDatabase c = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), QStringLiteral("g14_cards"));
        c.setDatabaseName(db);
        if (c.open()) {
            // One byte flipped (the table keeps the size): the record no longer matches its hash.
            QSqlQuery q(c);
            q.prepare(QStringLiteral("SELECT data FROM blobs WHERE hash = ?"));
            q.addBindValue(QString::fromStdString(m.damagedRecord));
            QByteArray data;
            if (q.exec() && q.next()) data = q.value(0).toByteArray();
            if (!data.isEmpty()) data[0] = static_cast<char>(data[0] ^ 0x01);
            QSqlQuery u(c);
            u.prepare(QStringLiteral("UPDATE blobs SET data = ? WHERE hash = ?"));
            u.addBindValue(data);
            u.addBindValue(QString::fromStdString(m.damagedRecord));
            ok = !data.isEmpty() && u.exec() && u.numRowsAffected() == 1;
            if (!ok) {
                QSqlQuery n(c);
                n.exec(QStringLiteral("SELECT count(*), min(hash) FROM blobs"));
                n.next();
                qWarning("blob update failed: %s; record %s; blobs %s, first %s", qPrintable(u.lastError().text()), m.damagedRecord.c_str(),
                         qPrintable(n.value(0).toString()), qPrintable(n.value(1).toString()));
            }
            c.close();
        }
    }
    QSqlDatabase::removeDatabase(QStringLiteral("g14_cards"));
    if (!ok) return fail(9);
    return m;
}

}  // namespace

class TestG14TaskCardsWindow : public QObject {
    Q_OBJECT
private slots:
    void damagedResultStaysOnItsCard() {
        QTemporaryDir d;
        const QString folder = d.filePath("song");
        const auto m = makeSong(folder);
        QVERIFY2(m, qPrintable(QStringLiteral("the song folder could not be prepared at step %1").arg(g_step)));
        {
            MainWindow w(studio(d, folder));
            w.show();
            QVERIFY(QTest::qWaitForWindowExposed(&w));
            QVERIFY2(w.document()->workspaceService(), "the song folder was not opened");
            RoleTaskCardsPanel* panel = nullptr;
            QTRY_VERIFY_WITH_TIMEOUT((panel = w.findChild<RoleTaskCardsPanel*>()) != nullptr, 10000);
            panel->refresh();
            QVERIFY2(panel->cardCount() > 0, qPrintable(panel->statusText()));
            auto cardOf = [&](const std::string& key) {
                for (int i = 0; i < panel->cardCount(); ++i)
                    if (panel->cardText(i).contains(QString::fromStdString(key))) return panel->cardText(i);
                return QString();
            };
            const QString damaged = cardOf("harmony@song");
            QVERIFY2(damaged.contains(QStringLiteral("unreadable (")) && damaged.contains(QString::fromStdString(m->damagedRecord)),
                     qPrintable(damaged));
            for (const char* key : {"form@song", "motif@song"}) {
                const QString ok = cardOf(key);
                QVERIFY2(!ok.isEmpty() && !ok.contains(QStringLiteral("unreadable")), qPrintable(ok));
            }
            QVERIFY2(!panel->statusText().contains(QStringLiteral("could not be read")), qPrintable(panel->statusText()));
            QVERIFY(w.document()->shutdown().ok());
        }
    }
};

MG_QTEST_MAIN(test_g14_task_cards_window, TestG14TaskCardsWindow)
#include "test_g14_task_cards_window.moc"
