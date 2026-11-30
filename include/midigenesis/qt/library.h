#pragma once
// Local SQLite project library and batch export queue (MG-105, MG-118 base).
#include <QDateTime>
#include <QString>
#include <QStringList>
#include <atomic>
#include <functional>
#include <vector>

#include "midigenesis/export/package.h"

namespace mg::qt {

struct LibraryEntry {
    QString id;            // unique; duplicates are resolved with a numeric suffix
    QString title, preset, path, status = "done";
    qint64 seed = 0;
    double score = 0.0;
    QStringList tags;
    bool favorite = false;
    QDateTime created;
};
struct LibraryQuery { QString text; QString preset; QString tag; double minScore = -1; bool favoritesOnly = false; QString sortBy = "created"; bool descending = true; int limit = 500; };

class LibraryDb {
public:
    ~LibraryDb();
    Status open(const QString& path);       // creates or migrates the schema
    void close();
    int schemaVersion() const;
    Result<QString> add(LibraryEntry e);     // returns the final (possibly de-duplicated) id
    // Updates the entry that already indexes e.path (title, preset, status, seed, score; id, tags, favorite and
    // creation time are kept) or adds a new one. Returns the entry id.
    Result<QString> upsertByPath(LibraryEntry e);
    Result<std::vector<LibraryEntry>> search(const LibraryQuery& q) const;
    Status setFavorite(const QString& id, bool fav);
    Status addTag(const QString& id, const QString& tag);
    Status setStatus(const QString& id, const QString& status);
    Status remove(const QString& id, bool confirmed);   // deletes require explicit confirmation
    int count() const;
    int markInterruptedJobs();               // crash recovery: "running" -> "interrupted"
    Status addMany(const std::vector<LibraryEntry>& entries);  // single transaction

private:
    QString conn_;
    bool open_ = false;
};

struct BatchItem { QString name; gen::ComposeRequest request; };
struct BatchOutcome { QString name; QString id; bool ok = false; QString error; QString directory; };
// Composes and exports each item into outputRoot/<safe name> with bounded concurrency; cancellable; records
// every item in the library ("running" -> "done"/"failed"/"cancelled").
std::vector<BatchOutcome> runBatchExport(const std::vector<BatchItem>& items, const QString& outputRoot, LibraryDb& db, int maxConcurrent,
                                         const std::atomic<bool>* cancel = nullptr, const exporter::BundleOptions& opt = {});
// Resolves a user-supplied name to a path that stays inside root (path traversal refused).
Result<QString> pathInside(const QString& root, const QString& name);

}  // namespace mg::qt
