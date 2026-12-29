// MG-5313, FR-001 and FR-011: a reader of the song file says whether every list was read to its last row. Made-up song, no model, no network.
#include "mg_test_main.h"
#include <QTemporaryDir>
#include <QtTest>

#include <functional>
#include <memory>

#include "../core_standalone/session_mode_fixture.h"
#include "mg5313_records.h"

using namespace mg5313;

namespace {

constexpr int kRows = 300;  // of each kind, more than one page holds

template <class R>
int sizeOr(const R& r) {
    return r.ok() ? int(r.value().size()) : -1;
}

// A song with many rows of each kind, all about one session. `lost` names one in the middle.
struct Song {
    QTemporaryDir dir;
    QString path = dir.filePath("song.mgworkspace");
    std::unique_ptr<ws::SqliteWorkspaceStore> store;
    ws::SessionId session;
    struct {
        std::string branch, session, task, attempt, event;
    } lost;
    bool ok = false;

    Song() {
        QDir().mkpath(path);
        auto s = ws::SqliteWorkspaceStore::open(database(path).toStdString());
        if (!s.ok()) return;
        store = std::move(s).take();
        auto song = ws::WorkspaceService::create(*store, "a secret title");
        if (!song.ok()) return;
        auto person = ws::DocumentBridge::attach(song.value());
        if (!person.ok() || !person.value().edit(mgtest::modeSong(), "seed").ok()) return;
        const auto head = song.value().snapshot("main").value().revision.id;
        auto& ids = ws::processIdGenerator();
        auto t = store->write();
        if (!t.ok()) return;
        auto& tx = *t.value();
        const auto branch = tx.branches().value().front().id;
        std::vector<ws::TaskId> tasks;
        for (int i = 0; i < kRows; ++i) {
            const ws::UtcTime at{1'766'826'000'000 + i};
            ws::BranchRecord b;
            b.id = ids.next<ws::IdKind::Branch>().value();
            b.name = "draft/" + std::to_string(i) + std::string(60, 'n');
            b.kind = ws::BranchKind::Draft;
            b.createdAt = at;
            ws::WorkspaceSessionRecord r;
            r.id = ids.next<ws::IdKind::Session>().value();
            r.branch = branch;
            r.policy = "{}";
            r.createdAt = r.updatedAt = at;
            if (i == 0) session = r.id;
            ws::TaskRecord k;
            k.id = ids.next<ws::IdKind::Task>().value();
            k.session = session;
            k.role = "bass";
            k.scope = "song";
            k.baseRevision = head;
            k.reason = std::string(120, 'r');
            k.createdAt = k.updatedAt = at;
            ws::AttemptRecord a;
            a.id = ids.next<ws::IdKind::Attempt>().value();
            a.task = k.id;
            a.createdAt = a.updatedAt = at;
            const auto e = ids.next<ws::IdKind::Event>().value();
            if (!tx.insertBranch(b).ok() || !tx.insertSession(r).ok() || !tx.insertTask(k).ok() || !tx.insertAttempt(a).ok() ||
                (i > 0 && !tx.insertTaskDependency({k.id, tasks.back()}).ok()) ||
                !tx.appendEvent({e, "test.note", session.str(), "{\"text\":\"a secret line of the song\"}", at}).ok())
                return;
            tasks.push_back(k.id);
            if (i == kRows / 2) lost = {b.id.str(), r.id.str(), k.id.str(), a.id.str(), e.str()};
        }
        ok = tx.commit().ok();
    }
    // The list `name`: how many rows it gives, or -1 when it is an error itself.
    int read(ws::StoreReader& r, const QString& name) const {
        if (name == "branches") return sizeOr(r.branches());
        if (name == "sessions") return sizeOr(r.sessions());
        if (name == "tasks") return sizeOr(r.tasks(session));
        if (name == "task order") return sizeOr(r.taskDependencies(session));
        if (name == "requests") return sizeOr(r.attempts(std::nullopt, 100000));
        if (name == "requests of a session") return sizeOr(r.attemptsForSession(session));
        if (name == "all entries") return sizeOr(r.events(100000));
        return sizeOr(r.eventsFor(session.str()));
    }
    // The same list as another program reads it, and an id in the middle of it.
    std::pair<QString, QString> asRead(const QString& name) const {
        const QString s = QString::fromStdString(session.str());
        const auto q = [](const std::string& id) { return QString::fromStdString(id); };
        if (name == "branches") return {"SELECT id, name, created_at FROM branches ORDER BY created_at, rowid", q(lost.branch)};
        if (name == "sessions") return {"SELECT id, policy FROM sessions ORDER BY rowid", q(lost.session)};
        if (name == "tasks") return {"SELECT id, reason FROM tasks WHERE session_id = '" + s + "' ORDER BY rowid", q(lost.task)};
        if (name == "task order")
            return {"SELECT d.task_id, d.depends_on FROM task_dependencies d JOIN tasks t ON t.id = d.task_id WHERE t.session_id = '" + s + "' ORDER BY d.rowid", q(lost.task)};
        if (name == "requests") return {"SELECT id, task_id, created_at FROM attempts ORDER BY rowid", q(lost.attempt)};
        if (name == "requests of a session")
            return {"SELECT a.id, a.created_at FROM attempts a JOIN tasks t ON t.id = a.task_id WHERE t.session_id = '" + s + "' ORDER BY a.rowid", q(lost.attempt)};
        if (name == "all entries") return {"SELECT id, payload FROM events ORDER BY seq DESC", q(lost.event)};
        return {"SELECT id, payload FROM events WHERE subject = '" + s + "' ORDER BY seq", q(lost.event)};
    }
};

}  // namespace

class TestMg5313Reader : public QObject {
    Q_OBJECT
private slots:
    // A list that breaks off is an error, or the reader says so afterwards. The first reason stays, and the next read begins empty (FR-001).
    void readerSaysWhole_data() {
        QTest::addColumn<QString>("list");
        QTest::addColumn<bool>("writing");
        for (const char* list : {"branches", "sessions", "tasks", "task order", "requests", "requests of a session", "all entries", "entries about one subject"})
            for (const bool writing : {false, true}) QTest::addRow("%s%s", list, writing ? ", in a write" : "") << QString::fromLatin1(list) << writing;
    }
    void readerSaysWhole() {
        QFETCH(QString, list);
        QFETCH(bool, writing);
        Song s;
        QVERIFY(s.ok);
        const auto with = [&](const std::function<void(ws::StoreReader&)>& look) {
            if (writing) {
                auto t = s.store->write();
                QVERIFY2(t.ok(), t.ok() ? "" : t.error().message.c_str());
                look(*t.value());
            } else {
                auto r = s.store->read();
                QVERIFY2(r.ok(), r.ok() ? "" : r.error().message.c_str());
                look(*r.value());
            }
        };
        int all = 0;
        with([&](ws::StoreReader& r) {
            all = s.read(r, list);
            QVERIFY(all >= kRows - 1);
            QVERIFY(r.whole().ok());
        });
        if (QTest::currentTestFailed()) return;
        const auto [query, id] = s.asRead(list);
        Broken broken(s.path, id, query);
        QVERIFY(broken.works() || broken.failsAtOnce());
        with([&](ws::StoreReader& r) {
            QVERIFY(r.whole().ok());  // nothing was read yet
            const int seen = s.read(r, list);
            QVERIFY(seen < all);
            if (seen < 0) return;  // the list is the error itself
            const auto said = r.whole();
            QVERIFY(!said.ok());
            QCOMPARE(QString::fromStdString(said.error().code), kCode);
            (void)r.workspace();
            (void)s.read(r, list == "sessions" ? QStringLiteral("branches") : QStringLiteral("sessions"));
            const auto again = r.whole();
            QVERIFY(!again.ok());
            QCOMPARE(again.error().message, said.error().message);
        });
        if (QTest::currentTestFailed()) return;
        QVERIFY(broken.putBack());
        with([&](ws::StoreReader& r) {
            QCOMPARE(s.read(r, list), all);
            QVERIFY(r.whole().ok());
        });
    }

    // The reason holds no text of the song, no name and no path (FR-011).
    void reasonHoldsNoText() {
        Song s;
        QVERIFY(s.ok);
        const auto [query, id] = s.asRead(QStringLiteral("entries about one subject"));
        Broken broken(s.path, id, query);
        QVERIFY(broken.works());
        auto r = s.store->read();
        QVERIFY(r.ok());
        QVERIFY(s.read(*r.value(), QStringLiteral("entries about one subject")) > 0);
        const auto said = r.value()->whole();
        QVERIFY(!said.ok());
        const QString words = QString::fromStdString(said.error().message);
        QVERIFY2(words.startsWith("part of the song's records could not be read (ws.store."), qPrintable(words));
        QVERIFY2(!words.contains("secret") && !words.contains(QString::fromStdString(s.session.str())) && !words.contains(s.dir.path(), Qt::CaseInsensitive) &&
                     !words.contains(QDir::toNativeSeparators(s.dir.path()), Qt::CaseInsensitive) && !words.contains("sqlite", Qt::CaseInsensitive) &&
                     !words.contains("SELECT"),
                 qPrintable(words));
    }
};

MG_QTEST_MAIN(test_mg5313_reader, TestMg5313Reader)
#include "test_mg5313_reader.moc"
