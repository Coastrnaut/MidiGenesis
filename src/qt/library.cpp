// MG-105 SQLite project library and batch export queue.
#include "midigenesis/qt/library.h"

#include <QDir>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QThreadPool>
#include <QVariant>
#include <QtConcurrent/QtConcurrent>
#include <set>

#include "midigenesis/core/fs.h"

namespace mg::qt {

LibraryDb::~LibraryDb() { close(); }

void LibraryDb::close() {
    if (!open_) return;
    { QSqlDatabase db = QSqlDatabase::database(conn_); db.close(); }
    QSqlDatabase::removeDatabase(conn_);
    open_ = false;
}

Status LibraryDb::open(const QString& path) {
    close();
    conn_ = QString("mg_library_%1").arg(reinterpret_cast<quintptr>(this), 0, 16);
    QSqlDatabase db = QSqlDatabase::addDatabase("QSQLITE", conn_);
    db.setDatabaseName(path);
    if (!db.open()) { QString e = db.lastError().text(); QSqlDatabase::removeDatabase(conn_); return Status::fail("library.open", e.toStdString()); }
    open_ = true;
    QSqlQuery q(db);
    q.exec("CREATE TABLE IF NOT EXISTS schema_version(v INTEGER)");
    int v = 0;
    if (q.exec("SELECT v FROM schema_version LIMIT 1") && q.next()) v = q.value(0).toInt();
    else q.exec("INSERT INTO schema_version VALUES(0)");
    if (v < 1) {
        if (!q.exec("CREATE TABLE IF NOT EXISTS compositions(id TEXT PRIMARY KEY, title TEXT, preset TEXT, path TEXT, status TEXT, seed INTEGER, score REAL, created TEXT)"))
            return Status::fail("library.migrate", q.lastError().text().toStdString());
        q.exec("UPDATE schema_version SET v = 1");
        v = 1;
    }
    if (v < 2) {
        if (!q.exec("ALTER TABLE compositions ADD COLUMN tags TEXT DEFAULT ','") || !q.exec("ALTER TABLE compositions ADD COLUMN favorite INTEGER DEFAULT 0"))
            return Status::fail("library.migrate", q.lastError().text().toStdString());
        q.exec("CREATE INDEX IF NOT EXISTS idx_preset ON compositions(preset)");
        q.exec("CREATE INDEX IF NOT EXISTS idx_score ON compositions(score)");
        q.exec("UPDATE schema_version SET v = 2");
    }
    return okStatus();
}

int LibraryDb::schemaVersion() const {
    QSqlQuery q(QSqlDatabase::database(conn_));
    return q.exec("SELECT v FROM schema_version LIMIT 1") && q.next() ? q.value(0).toInt() : 0;
}

namespace {
bool exists(const QString& conn, const QString& id) {
    QSqlQuery q(QSqlDatabase::database(conn));
    q.prepare("SELECT 1 FROM compositions WHERE id = ?");
    q.addBindValue(id);
    return q.exec() && q.next();
}
}  // namespace

Result<QString> LibraryDb::add(LibraryEntry e) {
    if (!open_) return Result<QString>::fail("library.closed", "library not open");
    QString base = e.id.isEmpty() ? QString::fromStdString(exporter::safeFileName(e.title.toStdString())) : e.id;
    QString id = base;
    for (int n = 2; exists(conn_, id); ++n) id = base + "-" + QString::number(n);
    QSqlQuery q(QSqlDatabase::database(conn_));
    q.prepare("INSERT INTO compositions(id,title,preset,path,status,seed,score,created,tags,favorite) VALUES(?,?,?,?,?,?,?,?,?,?)");
    for (const QVariant& v : {QVariant(id), QVariant(e.title), QVariant(e.preset), QVariant(e.path), QVariant(e.status), QVariant(e.seed), QVariant(e.score),
                              QVariant((e.created.isValid() ? e.created : QDateTime::currentDateTimeUtc()).toString(Qt::ISODate)), QVariant("," + e.tags.join(",") + (e.tags.isEmpty() ? "" : ",")),
                              QVariant(e.favorite ? 1 : 0)})
        q.addBindValue(v);
    if (!q.exec()) return Result<QString>::fail("library.insert", q.lastError().text().toStdString());
    return id;
}

Result<QString> LibraryDb::upsertByPath(LibraryEntry e) {
    if (!open_) return Result<QString>::fail("library.closed", "library not open");
    if (e.path.isEmpty()) return Result<QString>::fail("library.no_path", "entry has no path");
    QSqlQuery find(QSqlDatabase::database(conn_));
    find.prepare("SELECT id FROM compositions WHERE path = ? ORDER BY created ASC LIMIT 1");
    find.addBindValue(e.path);
    if (!find.exec()) return Result<QString>::fail("library.query", find.lastError().text().toStdString());
    if (!find.next()) return add(std::move(e));
    QString id = find.value(0).toString();
    QSqlQuery q(QSqlDatabase::database(conn_));
    q.prepare("UPDATE compositions SET title = ?, preset = ?, status = ?, seed = ?, score = ? WHERE id = ?");
    for (const QVariant& v : {QVariant(e.title), QVariant(e.preset), QVariant(e.status), QVariant(e.seed), QVariant(e.score), QVariant(id)}) q.addBindValue(v);
    if (!q.exec()) return Result<QString>::fail("library.update", q.lastError().text().toStdString());
    return id;
}

Status LibraryDb::addMany(const std::vector<LibraryEntry>& entries) {
    QSqlDatabase db = QSqlDatabase::database(conn_);
    db.transaction();
    for (const auto& e : entries) {
        auto r = add(e);
        if (!r) { db.rollback(); return r.error(); }
    }
    db.commit();
    return okStatus();
}

Result<std::vector<LibraryEntry>> LibraryDb::search(const LibraryQuery& qy) const {
    using R = Result<std::vector<LibraryEntry>>;
    QString sql = "SELECT id,title,preset,path,status,seed,score,created,tags,favorite FROM compositions WHERE 1=1";
    QVariantList binds;
    if (!qy.text.isEmpty()) { sql += " AND (title LIKE ? OR id LIKE ?)"; binds << "%" + qy.text + "%" << "%" + qy.text + "%"; }
    if (!qy.preset.isEmpty()) { sql += " AND preset = ?"; binds << qy.preset; }
    if (!qy.tag.isEmpty()) { sql += " AND tags LIKE ?"; binds << "%," + qy.tag + ",%"; }
    if (qy.minScore >= 0) { sql += " AND score >= ?"; binds << qy.minScore; }
    if (qy.favoritesOnly) sql += " AND favorite = 1";
    static const std::set<QString> sortable = {"created", "score", "title", "preset"};
    sql += " ORDER BY " + (sortable.count(qy.sortBy) ? qy.sortBy : QString("created")) + (qy.descending ? " DESC" : " ASC") + ", id ASC LIMIT ?";
    binds << std::max(1, qy.limit);
    QSqlQuery q(QSqlDatabase::database(conn_));
    q.prepare(sql);
    for (const auto& b : binds) q.addBindValue(b);
    if (!q.exec()) return R::fail("library.query", q.lastError().text().toStdString());
    std::vector<LibraryEntry> out;
    while (q.next()) {
        LibraryEntry e;
        e.id = q.value(0).toString(); e.title = q.value(1).toString(); e.preset = q.value(2).toString(); e.path = q.value(3).toString();
        e.status = q.value(4).toString(); e.seed = q.value(5).toLongLong(); e.score = q.value(6).toDouble();
        e.created = QDateTime::fromString(q.value(7).toString(), Qt::ISODate);
        e.tags = q.value(8).toString().split(',', Qt::SkipEmptyParts);
        e.favorite = q.value(9).toInt() != 0;
        out.push_back(e);
    }
    return out;
}

namespace {
Status updateOne(const QString& conn, const QString& sql, const QVariantList& binds) {
    QSqlQuery q(QSqlDatabase::database(conn));
    q.prepare(sql);
    for (const auto& b : binds) q.addBindValue(b);
    if (!q.exec()) return Status::fail("library.update", q.lastError().text().toStdString());
    if (q.numRowsAffected() == 0) return Status::fail("library.not_found", "no such composition");
    return okStatus();
}
}  // namespace

Status LibraryDb::setFavorite(const QString& id, bool fav) { return updateOne(conn_, "UPDATE compositions SET favorite = ? WHERE id = ?", {fav ? 1 : 0, id}); }
Status LibraryDb::addTag(const QString& id, const QString& tag) {
    if (tag.contains(',') || tag.isEmpty()) return Status::fail("library.bad_tag", "tags must be non-empty and contain no commas");
    return updateOne(conn_, "UPDATE compositions SET tags = tags || ? WHERE id = ? AND tags NOT LIKE ?", {tag + ",", id, "%," + tag + ",%"});
}
Status LibraryDb::setStatus(const QString& id, const QString& status) { return updateOne(conn_, "UPDATE compositions SET status = ? WHERE id = ?", {status, id}); }
Status LibraryDb::remove(const QString& id, bool confirmed) {
    if (!confirmed) return Status::fail("library.confirm", "deleting a composition requires explicit confirmation");
    return updateOne(conn_, "DELETE FROM compositions WHERE id = ?", {id});
}
int LibraryDb::count() const {
    QSqlQuery q(QSqlDatabase::database(conn_));
    return q.exec("SELECT COUNT(*) FROM compositions") && q.next() ? q.value(0).toInt() : 0;
}
int LibraryDb::markInterruptedJobs() {
    QSqlQuery q(QSqlDatabase::database(conn_));
    if (!q.exec("UPDATE compositions SET status = 'interrupted' WHERE status = 'running'")) return 0;
    return q.numRowsAffected();
}

Result<QString> pathInside(const QString& root, const QString& name) {
    QString safe = QString::fromStdString(exporter::safeFileName(name.toStdString()));
    QString base = QDir::cleanPath(QDir(root).absolutePath());
    QString full = QDir::cleanPath(base + "/" + safe);
    if (!full.startsWith(base + "/")) return Result<QString>::fail("library.traversal", "path escapes the output root");
    return full;
}

std::vector<BatchOutcome> runBatchExport(const std::vector<BatchItem>& items, const QString& outputRoot, LibraryDb& db, int maxConcurrent,
                                         const std::atomic<bool>* cancel, const exporter::BundleOptions& opt) {
    std::vector<BatchOutcome> out(items.size());
    QDir().mkpath(outputRoot);
    std::set<QString> used;
    std::vector<QString> dirs(items.size());
    for (std::size_t i = 0; i < items.size(); ++i) {
        out[i].name = items[i].name;
        out[i].takeIndex = static_cast<int>(i);  // MG-2321
        out[i].originName = items[i].name;
        out[i].originSeed = static_cast<qint64>(items[i].request.seed);
        if (cancel && cancel->load()) { out[i].error = "cancelled"; continue; }
        auto p = pathInside(outputRoot, items[i].name);
        if (!p) { out[i].error = QString::fromStdString(p.error().message); continue; }
        QString d = p.value();
        for (int n = 2; used.count(d) || QDir(d).exists(); ++n) d = p.value() + "-" + QString::number(n);
        used.insert(d);
        dirs[i] = d;
        LibraryEntry e;
        e.title = items[i].name;
        e.preset = QString::fromStdString(items[i].request.preset);
        e.seed = static_cast<qint64>(items[i].request.seed);
        e.path = d;
        e.status = "running";
        e.tags = {QString("take:%1").arg(static_cast<int>(i)), "origin:" + QString(items[i].name).replace(',', '_')};  // MG-2321
        auto id = db.add(e);
        if (!id) { out[i].error = QString::fromStdString(id.error().message); dirs[i].clear(); continue; }
        out[i].id = id.value();
    }
    QThreadPool pool;
    pool.setMaxThreadCount(std::max(1, maxConcurrent));
    std::vector<QFuture<void>> futures;
    for (std::size_t i = 0; i < items.size(); ++i) {
        if (dirs[i].isEmpty()) continue;
        futures.push_back(QtConcurrent::run(&pool, [&, i] {
            if (cancel && cancel->load()) { out[i].error = "cancelled"; return; }
            gen::ComposeReport report;
            auto c = gen::composeSong(items[i].request, &report);
            if (!c) { out[i].error = QString::fromStdString(c.error().message); return; }
            QFileInfo fi(dirs[i]);
            auto b = exporter::exportBundle(c.value(), &items[i].request, fi.absolutePath().toStdString(), fi.fileName().toStdString(), opt);
            if (!b) { out[i].error = QString::fromStdString(b.error().message); return; }
            out[i].ok = true;
            out[i].engineSwaps = gen::engineSwaps(report);
            out[i].directory = QString::fromStdString(b.value().directory);
        }));
    }
    for (auto& f : futures) f.waitForFinished();
    for (auto& o : out)
        if (!o.id.isEmpty()) db.setStatus(o.id, o.ok ? "done" : (o.error == "cancelled" ? "cancelled" : "failed"));
    return out;
}

}  // namespace mg::qt
