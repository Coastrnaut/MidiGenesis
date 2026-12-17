// MG-3632 (F23): the rebuildable SQLite index over the revision store (see
// include/midigenesis/workspace_qt/revision_index.h).
#include "midigenesis/workspace_qt/revision_index.h"

#include <QFile>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QString>
#include <QVariant>

#include <atomic>
#include <optional>

namespace mg::ws {

namespace {
QString q(const std::string& s) { return QString::fromStdString(s); }
std::string s(const QVariant& v) { return v.toString().toStdString(); }
QString nextConnection() {
    static std::atomic<int> n{0};
    return QStringLiteral("mg-revision-index-%1").arg(++n);
}
Error sqlError(const QString& what, const QSqlError& e) {
    return Error{"revision.index", what.toStdString() + ": " + e.text().toStdString()};
}
}  // namespace

struct RevisionIndex::Impl {
    QString conn;
    ~Impl() {
        { QSqlDatabase::database(conn, false).close(); }
        QSqlDatabase::removeDatabase(conn);
    }
    QSqlDatabase db() const { return QSqlDatabase::database(conn, false); }
};

RevisionIndex::RevisionIndex(std::unique_ptr<Impl> impl) : impl_(std::move(impl)) {}
RevisionIndex::~RevisionIndex() = default;

Result<RevisionIndexCounts> RevisionIndex::rebuild(const rev::RevisionStore& store, const std::string& databasePath) {
    QFile::remove(q(databasePath));
    QFile::remove(q(databasePath + "-wal"));
    QFile::remove(q(databasePath + "-shm"));
    RevisionIndexCounts counts;
    const QString conn = nextConnection();
    std::optional<Error> failure;
    {
        QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), conn);
        db.setDatabaseName(q(databasePath));
        if (!db.open()) {
            failure = sqlError(QStringLiteral("open"), db.lastError());
        } else {
            QSqlQuery query(db);
            // One named literal, so the array holds no concatenated element (AppleClang -Wstring-concatenation).
            static const char kRevisions[] =
                "CREATE TABLE revisions (id TEXT PRIMARY KEY, title TEXT NOT NULL, kind TEXT NOT NULL, parent TEXT, "
                "source_sha256 TEXT NOT NULL, midi_sha256 TEXT NOT NULL, alias TEXT)";
            const char* ddl[] = {
                kRevisions,
                "CREATE TABLE failures (id TEXT PRIMARY KEY, reason TEXT NOT NULL)",
                "CREATE INDEX revisions_parent ON revisions(parent)",
            };
            for (const char* sql : ddl)
                if (!failure && !query.exec(QString::fromUtf8(sql))) failure = sqlError(QStringLiteral("schema"), query.lastError());
            if (!failure && !db.transaction()) failure = sqlError(QStringLiteral("begin"), db.lastError());
            for (const auto& sc : store.scan()) {
                if (failure) break;
                if (sc.verified) {
                    query.prepare(QStringLiteral("INSERT INTO revisions VALUES (?, ?, ?, ?, ?, ?, ?)"));
                    const auto& r = sc.revision;
                    query.addBindValue(q(r.id));
                    query.addBindValue(q(r.title));
                    query.addBindValue(q(r.kind));
                    query.addBindValue(q(r.parent));
                    query.addBindValue(q(r.pair.source));
                    query.addBindValue(q(r.pair.midi));
                    query.addBindValue(q(r.alias));
                    ++counts.verified;
                } else {
                    query.prepare(QStringLiteral("INSERT INTO failures VALUES (?, ?)"));
                    query.addBindValue(q(sc.revision.id));
                    query.addBindValue(q(sc.reason));
                    ++counts.failures;
                }
                if (!query.exec()) failure = sqlError(QStringLiteral("insert"), query.lastError());
            }
            if (!failure && !db.commit()) failure = sqlError(QStringLiteral("commit"), db.lastError());
            query.finish();
            db.close();
        }
    }
    QSqlDatabase::removeDatabase(conn);
    if (failure) return *failure;
    return counts;
}

Result<std::unique_ptr<RevisionIndex>> RevisionIndex::open(const std::string& databasePath) {
    if (!QFile::exists(q(databasePath))) return Error{"revision.index", "no index at " + databasePath};
    auto impl = std::make_unique<Impl>();
    impl->conn = nextConnection();
    {
        QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), impl->conn);
        db.setDatabaseName(q(databasePath));
        db.setConnectOptions(QStringLiteral("QSQLITE_OPEN_READONLY"));
        if (!db.open()) return sqlError(QStringLiteral("open"), db.lastError());
    }
    return std::unique_ptr<RevisionIndex>(new RevisionIndex(std::move(impl)));
}

namespace {
Result<std::vector<std::string>> column(QSqlDatabase db, const QString& sql, const std::vector<std::string>& binds) {
    QSqlQuery query(db);
    query.prepare(sql);
    for (const auto& b : binds) query.addBindValue(q(b));
    if (!query.exec()) return sqlError(QStringLiteral("query"), query.lastError());
    std::vector<std::string> out;
    while (query.next()) out.push_back(s(query.value(0)));
    return out;
}
}  // namespace

Result<std::vector<std::string>> RevisionIndex::active(const std::string& title) {
    return column(impl_->db(), QStringLiteral("SELECT id FROM revisions WHERE title = ? ORDER BY id"), {title});
}

Result<std::vector<std::string>> RevisionIndex::lineage(const std::string& revision) {
    std::vector<std::string> out;
    std::string cur = revision;
    for (int guard = 0; guard < 1000 && !cur.empty(); ++guard) {
        auto parent = column(impl_->db(), QStringLiteral("SELECT parent FROM revisions WHERE id = ?"), {cur});
        if (!parent.ok()) return parent.error();
        if (parent.value().empty()) break;  // not an indexed (verified) revision
        out.push_back(cur);
        cur = parent.value()[0];
    }
    return out;
}

Result<std::vector<std::string>> RevisionIndex::siblings(const std::string& revision) {
    return column(impl_->db(),
                  QStringLiteral("SELECT b.id FROM revisions a JOIN revisions b ON b.parent = a.parent AND b.id <> a.id "
                                 "WHERE a.id = ? AND a.parent <> '' ORDER BY b.id"),
                  {revision});
}

Result<std::vector<std::string>> RevisionIndex::aliases(const std::string& title) {
    return column(impl_->db(),
                  QStringLiteral("SELECT alias || '=' || id FROM revisions WHERE title = ? AND alias <> '' ORDER BY alias, id"),
                  {title});
}

Result<std::vector<IndexedFailure>> RevisionIndex::failures() {
    QSqlQuery query(impl_->db());
    if (!query.exec(QStringLiteral("SELECT id, reason FROM failures ORDER BY id"))) return sqlError(QStringLiteral("query"), query.lastError());
    std::vector<IndexedFailure> out;
    while (query.next()) out.push_back({s(query.value(0)), s(query.value(1))});
    return out;
}

}  // namespace mg::ws
