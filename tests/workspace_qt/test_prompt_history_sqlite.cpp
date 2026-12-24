// MG-450 prompt history on a real SQLite workspace file: entries survive closing and reopening; erasing an entry
// removes its words from the database file itself (scanned after the write-ahead log is folded) while every version
// stays; the schema is version 8; a schema-7 file (the prompt table removed and the migration record rolled back)
// upgrades in place with its versions unchanged.
#include "mg_test_main.h"
#include <QFile>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QTemporaryDir>
#include <QtTest>

#include "midigenesis/composer/prompt_history.h"
#include "midigenesis/workspace/schema.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

using namespace mg;

namespace {
QString dbPath(const QTemporaryDir& d) { return d.filePath(QStringLiteral("workspace.sqlite")); }

std::unique_ptr<ws::SqliteWorkspaceStore> openStore(const QString& path) {
    auto s = ws::SqliteWorkspaceStore::open(path.toStdString());
    if (!s.ok()) qFatal("open failed: %s", s.error().message.c_str());
    return std::move(s).take();
}

composer::SongBrief brief(const char* text) {
    composer::SongBrief b;
    b.prompt = text;
    b.genre = "ambient";
    b.instruments = {"pads"};
    return b;
}

class Raw {
public:
    explicit Raw(const QString& path) : name_(QStringLiteral("raw_prompt_%1").arg(++counter_)) {
        auto db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), name_);
        db.setDatabaseName(path);
        db.open();
    }
    ~Raw() {
        { QSqlDatabase::database(name_).close(); }
        QSqlDatabase::removeDatabase(name_);
    }
    bool exec(const QString& sql) {
        QSqlQuery q(QSqlDatabase::database(name_));
        return q.exec(sql);
    }
    int count(const QString& sql) {
        QSqlQuery q(QSqlDatabase::database(name_));
        if (!q.exec(sql) || !q.next()) return -1;
        return q.value(0).toInt();
    }

private:
    static inline int counter_ = 0;
    QString name_;
};
}  // namespace

class TestPromptHistorySqlite : public QObject {
    Q_OBJECT
private slots:
    void persistsAndErasesFromFile() {
        QTemporaryDir dir;
        const char* secret = "Zanzibar marimba lullaby over warm pads";
        std::int64_t first = 0;
        {
            auto store = openStore(dbPath(dir));
            auto svc = ws::WorkspaceService::create(*store, "History file");
            QVERIFY(svc.ok());
            auto r1 = composer::recordPrompt(svc.value(), "main", brief(secret), "plan");
            QVERIFY(r1.ok());
            first = r1.value();
            QVERIFY(composer::recordPrompt(svc.value(), "main", brief("Second idea with strings"), "reuse").ok());
        }
        {
            auto store = openStore(dbPath(dir));
            auto svc = ws::WorkspaceService::open(*store);
            QVERIFY(svc.ok());
            auto list = composer::listPrompts(svc.value());
            QVERIFY(list.ok());
            QCOMPARE(int(list.value().size()), 2);
            QCOMPARE(QString::fromStdString(list.value()[1].brief->prompt), QString::fromLatin1(secret));
            QCOMPARE(int(composer::searchPrompts(svc.value(), "MARIMBA").value().size()), 1);
            const auto head = svc.value().snapshot("main");
            const std::string headHash = head.value().revision.envelopeHash;
            auto notice = composer::erasePrompt(svc.value(), first, ws::Actor::user());
            QVERIFY(notice.ok());
            QVERIFY(composer::searchPrompts(svc.value(), "marimba").value().empty());
            QCOMPARE(svc.value().snapshot("main").value().revision.envelopeHash, headHash);
            QVERIFY(store->checkpointJournal(ws::JournalCheckpointMode::Truncate).ok());
        }
        QFile f(dbPath(dir));
        QVERIFY(f.open(QIODevice::ReadOnly));
        const QByteArray bytes = f.readAll();
        QVERIFY(!bytes.contains(QByteArray("Zanzibar marimba")));
        QVERIFY(bytes.contains(QByteArray("Second idea with strings")));
        {
            Raw raw(dbPath(dir));
            QCOMPARE(raw.count(QStringLiteral("PRAGMA user_version")), ws::kSchemaVersion);
            QCOMPARE(raw.count(QStringLiteral("SELECT count(*) FROM prompt_history WHERE erased_at IS NOT NULL AND prompt_text = ''")), 1);
        }
    }

    void upgradesFromSchema7() {
        QTemporaryDir dir;
        std::string headHash;
        {
            auto store = openStore(dbPath(dir));
            auto svc = ws::WorkspaceService::create(*store, "Old file");
            QVERIFY(svc.ok());
            headHash = svc.value().snapshot("main").value().revision.envelopeHash;
        }
        {  // turn the file back into a schema-7 workspace (test-only tampering through a separate connection)
            Raw raw(dbPath(dir));
            QVERIFY(raw.exec(QStringLiteral("ALTER TABLE provider_budgets DROP COLUMN max_call_cost_micros")));  // 0012 (MG-2529)
            QVERIFY(raw.exec(QStringLiteral("ALTER TABLE provider_budgets DROP COLUMN breaker_threshold")));  // 0012 (MG-2529)
            QVERIFY(raw.exec(QStringLiteral("ALTER TABLE provider_attempts DROP COLUMN retained_context_tokens")));  // 0012 (MG-2529)
            QVERIFY(raw.exec(QStringLiteral("ALTER TABLE provider_audit DROP COLUMN link_hash")));  // 0011 (MG-1718)
            QVERIFY(raw.exec(QStringLiteral("ALTER TABLE provider_audit DROP COLUMN chain_hash")));  // 0011 (MG-1718)
            QVERIFY(raw.exec(QStringLiteral("ALTER TABLE revisions DROP COLUMN build_compiler")));  // 0010 (MG-645)
            QVERIFY(raw.exec(QStringLiteral("ALTER TABLE revisions DROP COLUMN build_fp_mode")));  // 0010 (MG-645)
            QVERIFY(raw.exec(QStringLiteral("ALTER TABLE revisions DROP COLUMN build_type")));  // 0010 (MG-645)
            QVERIFY(raw.exec(QStringLiteral("ALTER TABLE revisions DROP COLUMN engine_version")));  // 0009 (research item 8)
            QVERIFY(raw.exec(QStringLiteral("DROP TABLE prompt_history")));
            QVERIFY(raw.exec(QStringLiteral("DELETE FROM schema_migrations WHERE version > 7")));
            QVERIFY(raw.exec(QStringLiteral("PRAGMA user_version = 7")));
        }
        auto store = openStore(dbPath(dir));
        auto svc = ws::WorkspaceService::open(*store);
        QVERIFY(svc.ok());
        QCOMPARE(svc.value().snapshot("main").value().revision.envelopeHash, headHash);
        QVERIFY(composer::recordPrompt(svc.value(), "main", brief("after the upgrade"), "plan").ok());
        QCOMPARE(int(composer::listPrompts(svc.value()).value().size()), 1);
    }
};

MG_QTEST_MAIN(test_prompt_history_sqlite, TestPromptHistorySqlite)
#include "test_prompt_history_sqlite.moc"
