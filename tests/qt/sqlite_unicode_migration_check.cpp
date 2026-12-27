// MG-2436 backlog.r8_163.ac01_unicode_title_after_migration (residual after MG-323): a song title with accented letters,
// CJK characters, a combining mark and a 4-byte emoji, and a 256-byte emoji title (the kMaxTitleBytes limit), stay
// byte-identical through create, close, a downgrade to schema 4, the upgrade on open, close and a second reopen; the head
// and the score hash of every version stay, the integrity check passes. A planted lossy copy (the title replaced by
// question marks, as a lossy text conversion would leave it) is rejected by the same comparison, which names the title.
// Direct SQL is test-only tampering through a separate connection; production code never does this. Offline.
#include "mg_test_main.h"
#include <QFile>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QTemporaryDir>
#include <QtTest>

#include <map>
#include <string>

#include "midigenesis/workspace/ids.h"
#include "midigenesis/workspace/schema.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

using namespace mg::ws;

namespace {

// Test-only raw connection for tampering; removed when the guard goes out of scope.
class Raw {
public:
    explicit Raw(const QString& path) : name_(QStringLiteral("raw2436_%1").arg(++counter_)) {
        auto db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), name_);
        db.setDatabaseName(path);
        ok_ = db.open();
    }
    ~Raw() {
        { QSqlDatabase::database(name_).close(); }
        QSqlDatabase::removeDatabase(name_);
    }
    bool ok() const { return ok_; }
    bool exec(const QString& sql) {
        QSqlQuery q(QSqlDatabase::database(name_));
        const bool r = q.exec(sql);
        if (!r) qWarning() << "raw exec failed:" << sql << q.lastError().text();
        return r;
    }

private:
    static inline int counter_ = 0;
    QString name_;
    bool ok_ = false;
};

// The statements of tests/workspace_qt/test_workspace_sqlite.cpp upgradesVersionFourWorkspaceInPlace that turn a file
// back into a schema-4 workspace. A new migration must be added there and here.
bool downgradeToSchema4(const QString& path) {
    Raw raw(path);
    if (!raw.ok()) return false;
    bool ok = raw.exec(QStringLiteral("DROP TABLE request_journal")) &&
              raw.exec(QStringLiteral("ALTER TABLE provider_budgets DROP COLUMN max_call_cost_micros")) &&       // 0012 (MG-2529)
              raw.exec(QStringLiteral("ALTER TABLE provider_budgets DROP COLUMN breaker_threshold")) &&          // 0012 (MG-2529)
              raw.exec(QStringLiteral("ALTER TABLE provider_attempts DROP COLUMN retained_context_tokens")) &&   // 0012 (MG-2529)
              raw.exec(QStringLiteral("ALTER TABLE provider_audit DROP COLUMN link_hash")) &&    // 0011 (MG-1718)
              raw.exec(QStringLiteral("ALTER TABLE provider_audit DROP COLUMN chain_hash")) &&   // 0011 (MG-1718)
              raw.exec(QStringLiteral("ALTER TABLE revisions DROP COLUMN build_compiler")) &&    // 0010 (MG-645)
              raw.exec(QStringLiteral("ALTER TABLE revisions DROP COLUMN build_fp_mode")) &&     // 0010 (MG-645)
              raw.exec(QStringLiteral("ALTER TABLE revisions DROP COLUMN build_type")) &&        // 0010 (MG-645)
              raw.exec(QStringLiteral("ALTER TABLE revisions DROP COLUMN engine_version")) &&    // 0009 (research item 8)
              raw.exec(QStringLiteral("DROP TABLE prompt_history"));                              // MG-450 (0008)
    for (const char* idx : {"checkpoints_branch_created", "events_kind", "proposals_status", "decisions_created"})  // MG-546 (0007)
        ok = ok && raw.exec(QStringLiteral("DROP INDEX %1").arg(QLatin1String(idx)));
    ok = ok && raw.exec(QStringLiteral("DELETE FROM schema_migrations WHERE version > 4")) &&
         raw.exec(QStringLiteral("PRAGMA user_version = 4"));
    return ok;
}

int userVersionOf(const QString& path) {
    const QString name = QStringLiteral("uv2436");
    int v = -1;
    {
        auto db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), name);
        db.setDatabaseName(path);
        if (db.open()) {
            QSqlQuery q(db);
            if (q.exec(QStringLiteral("PRAGMA user_version")) && q.next()) v = q.value(0).toInt();
        }
        db.close();
    }
    QSqlDatabase::removeDatabase(name);
    return v;
}

struct RecordSnapshot {
    std::string titleBytes, head;
    std::map<std::uint64_t, std::string> versionHashes;  // sequence -> score hash
};

bool recordOf(WorkspaceStore& store, RecordSnapshot& out) {
    {
        auto reader = store.read();
        if (!reader.ok()) return false;
        auto w = reader.value()->workspace();
        if (!w.ok() || !w.value()) return false;
        out.titleBytes = w.value()->title;
    }
    auto svc = WorkspaceService::open(store);
    if (!svc.ok()) return false;
    auto head = svc->snapshot("main");
    if (!head.ok()) return false;
    out.head = head->token.str();
    auto h = svc->history("main", 1000);
    if (!h.ok()) return false;
    for (const auto& r : h.value()) out.versionHashes[r.record.sequence] = r.record.scoreHash;
    return true;
}

// The one comparison of the real and the planted case: empty when equal, else the parts that differ.
QString compareRecord(const RecordSnapshot& before, const RecordSnapshot& after) {
    QStringList diff;
    if (before.titleBytes != after.titleBytes)
        diff << QStringLiteral("title (%1 -> %2 bytes)").arg(before.titleBytes.size()).arg(after.titleBytes.size());
    if (before.head != after.head) diff << QStringLiteral("head");
    if (before.versionHashes != after.versionHashes) diff << QStringLiteral("version hashes");
    return diff.join(QStringLiteral(", "));
}

mg::Composition scoreNamed(const std::string& trackName, int offset) {
    mg::Composition c;
    c.title = "Unicode";
    mg::Track t;
    t.id = c.allocateId();
    t.name = trackName;
    for (int i = 0; i < 3; ++i) {
        mg::Note n;
        n.id = c.allocateId();
        n.start = i * 480;
        n.duration = 480;
        n.pitch = 60 + i + offset;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}

std::string mixedTitle() { return "Cafe\xCC\x81 \xE5\xA4\x9C\xE6\x9B\xB2 \xF0\x9F\x8E\xB9"; }  // "Cafe" U+0301 " 夜曲 " U+1F3B9
std::string emojiTitle() {
    std::string s;
    for (int i = 0; i < 64; ++i) s += "\xF0\x9F\x8E\xB9";  // 64 x U+1F3B9 = 256 bytes
    return s;
}

}  // namespace

class SqliteUnicodeMigrationCheck : public QObject {
    Q_OBJECT

    static std::string u8(const QString& s) { return s.toUtf8().toStdString(); }

    // Creates a song with `title` and 3 versions with Unicode track names in `path`; returns its record.
    static bool makeSong(const QString& path, const std::string& title, RecordSnapshot& rec) {
        auto store = SqliteWorkspaceStore::open(u8(path));
        if (!store.ok()) return false;
        auto svc = WorkspaceService::create(*store.value(), title);
        if (!svc.ok()) return false;
        const char* names[] = {"Me\xCC\x81lodie", "\xE5\xA4\x9C\xE6\x9B\xB2", "Piano \xF0\x9F\x8E\xB9"};
        for (int i = 0; i < 3; ++i) {
            auto base = svc->snapshot("main");
            if (!base.ok()) return false;
            ChangeRequest r;
            r.branch = "main";
            r.baseToken = base->token.str();
            r.proposed = envelopeFromScore(scoreNamed(names[i], i)).value();
            r.reason = std::string("edit ") + names[i];
            if (!svc->commit(r, Actor::user()).ok()) return false;
        }
        return recordOf(*store.value(), rec);
    }

private slots:
    void titleSurvivesUpgrade_data() {
        QTest::addColumn<QByteArray>("title");
        QTest::newRow("mixed") << QByteArray::fromStdString(mixedTitle());
        QTest::newRow("emoji256") << QByteArray::fromStdString(emojiTitle());
    }

    void titleSurvivesUpgrade() {
        QFETCH(QByteArray, title);
        const std::string t = title.toStdString();
        QVERIFY(t.size() <= kMaxTitleBytes);
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath(QStringLiteral("workspace.sqlite"));
        RecordSnapshot before;
        QVERIFY(makeSong(path, t, before));
        QCOMPARE(before.titleBytes, t);
        QCOMPARE(before.versionHashes.size(), std::size_t(4));  // the first version and 3 edits
        QVERIFY(downgradeToSchema4(path));
        QCOMPARE(userVersionOf(path), 4);
        for (int open = 0; open < 2; ++open) {  // the upgrade on open, then a second reopen
            auto store = SqliteWorkspaceStore::open(u8(path));
            QVERIFY2(store.ok(), store.ok() ? "" : store.error().message.c_str());
            auto diag = store.value()->diagnostics();
            QVERIFY(diag.ok());
            QCOMPARE(diag->userVersion, kSchemaVersion);
            RecordSnapshot after;
            QVERIFY(recordOf(*store.value(), after));
            const QString diff = compareRecord(before, after);
            QVERIFY2(diff.isEmpty(), qPrintable(diff));
            QVERIFY(store.value()->integrityProblems().value().empty());
        }
    }

    void plantedLossyTitleRejected() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath(QStringLiteral("workspace.sqlite"));
        RecordSnapshot before;
        QVERIFY(makeSong(path, mixedTitle(), before));
        QVERIFY(downgradeToSchema4(path));
        { QVERIFY(SqliteWorkspaceStore::open(u8(path)).ok()); }  // upgraded
        {
            Raw raw(path);
            QVERIFY(raw.ok());
            QVERIFY(raw.exec(QStringLiteral("UPDATE workspace SET title = 'Cafe? ?? ?'")));
        }
        auto store = SqliteWorkspaceStore::open(u8(path));
        QVERIFY(store.ok());
        RecordSnapshot after;
        QVERIFY(recordOf(*store.value(), after));
        const QString diff = compareRecord(before, after);
        QVERIFY2(diff.startsWith(QStringLiteral("title")), qPrintable(QStringLiteral("the lossy copy was not rejected by its title: '") + diff + "'"));
    }
};

MG_QTEST_GUILESS_MAIN(sqlite_unicode_migration_check, SqliteUnicodeMigrationCheck)
#include "sqlite_unicode_migration_check.moc"
