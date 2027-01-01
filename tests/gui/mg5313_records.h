#pragma once
// MG-5313: a made-up song whose list of entries can be read only up to a point. Shared by the tests of the windows, of the plans and of the
// rules. The song file is changed by a second connection, as another program would do it; no code of the program is changed.
#include <QDir>
#include <QFile>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QStringList>
#include <QtTest>

#include <string>

#include "midigenesis/workspace/private_present.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

namespace mg5313 {

namespace ws = mg::ws;

inline const QString kCode = QStringLiteral("ws.store.part_read");

inline QString database(const QString& song) { return QDir(song).filePath(QString::fromUtf8(ws::kDatabaseFileName)); }

// The song file as another program sees it: the first column of each row, up to where it can be read.
inline QStringList firstColumn(const QString& song, const QString& statement, bool* worked = nullptr) {
    QStringList out;
    bool ok = false;
    {
        auto db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), QStringLiteral("mg5313"));
        db.setDatabaseName(database(song));
        db.setConnectOptions(QStringLiteral("QSQLITE_BUSY_TIMEOUT=10000"));
        if (db.open()) {
            QSqlQuery q(db);
            (void)q.exec(QStringLiteral("PRAGMA secure_delete = ON"));  // a row that moves leaves nothing on its old page
            q.setForwardOnly(true);
            ok = q.exec(statement);
            while (ok && q.next()) out << q.value(0).toString();
        }
    }
    QSqlDatabase::removeDatabase(QStringLiteral("mg5313"));
    if (worked) *worked = ok;
    return out;
}

// The first column of the first row, if there is one.
inline QVariant sql(const QString& song, const QString& statement, bool* worked = nullptr) {
    bool ok = false;
    const QStringList all = firstColumn(song, statement, &ok);
    if (!ok) qWarning() << "failed:" << statement;
    if (worked) *worked = ok;
    return all.isEmpty() ? QVariant() : QVariant(all.first());
}

// `n` entries about `subject` that no part of the program reads. MG-4303: the program doesn't know their kind, so it closes a song with them,
// or one whose own list breaks off, to every AI until the person opens it. That is private.events.* and private.copies.history_cut; here the
// person has opened the song, so that these tests reach what they are about. With another `kind` nothing is opened.
inline void addNotes(const QString& song, const std::string& subject, int n, const char* kind = "test.note") {
    auto store = ws::SqliteWorkspaceStore::open(database(song).toStdString(), ws::SqliteOptions{});
    QVERIFY(store.ok());
    auto tx = store.value()->write();
    QVERIFY2(tx.ok(), tx.ok() ? "" : tx.error().message.c_str());
    for (int i = 0; i < n; ++i) {
        auto id = ws::processIdGenerator().next<ws::IdKind::Event>();
        QVERIFY(id.ok());
        QVERIFY(tx.value()->appendEvent(ws::EventRecord{id.value(), kind, subject, "{\"text\":\"" + std::string(300, 'x') + "\"}", ws::UtcTime{1'766'826'000'000 + i}}).ok());
    }
    if (std::string(kind) == "test.note") QVERIFY(tx.value()->putViewPreference(ws::kDamagedOpenScope, ws::kDamagedOpenKey, "2026-12-31T00:00:00.000Z", ws::utcNow()).ok());
    QVERIFY(tx.value()->commit().ok());
}

// The newest entry of `kind`, moved with all later ones behind `notes` notes about the same subject, so that a page of its own holds it and
// the list can be read up to there. Its id.
inline void setApart(const QString& song, const QString& kind, QString* id, int notes = 40, const char* noteKind = "test.note") {
    const QString newest = QStringLiteral(" FROM events WHERE kind = '%1' ORDER BY seq DESC LIMIT 1").arg(kind);
    *id = sql(song, "SELECT id" + newest).toString();
    QVERIFY(!id->isEmpty());
    const auto subject = sql(song, "SELECT subject" + newest).toString().toStdString();
    const qint64 from = sql(song, "SELECT seq" + newest).toLongLong(), last = sql(song, QStringLiteral("SELECT max(seq) FROM events")).toLongLong();
    addNotes(song, subject, notes, noteKind);
    if (QTest::currentTestFailed()) return;
    bool ok = false;
    sql(song, QStringLiteral("UPDATE events SET seq = seq + 100000 WHERE seq BETWEEN %1 AND %2").arg(from).arg(last), &ok);
    QVERIFY(ok);
    addNotes(song, subject, notes, noteKind);
}

// While it lives, the list of entries that holds the entry `id` can be read only up to a point before it. The song may be open meanwhile.
class Broken {
public:
    // Rows: the page with the entry itself, so the list of all entries breaks off too. Index: a page of the index over what an entry is
    // about, so only the list of that one session, task or song breaks off (more notes are needed, about 200 on each side).
    enum class Page : char { Rows = 13, Index = 10 };
    Broken(QString song, const QString& id, Page page = Page::Rows) : song_(std::move(song)) {
        const QString subject = sql(song_, QStringLiteral("SELECT subject FROM events WHERE id = '%1'").arg(id)).toString();
        damage(page == Page::Rows ? id : subject, char(page), QStringLiteral("SELECT id, payload FROM events WHERE subject = '%1' ORDER BY seq").arg(subject), id);
    }
    // Another list: the page of rows that holds `text`, and the first column of the list where it belongs.
    Broken(QString song, const QString& text, const QString& list) : song_(std::move(song)) { damage(text, char(Page::Rows), list, text); }
    ~Broken() { (void)putBack(); }
    Broken(const Broken&) = delete;
    Broken& operator=(const Broken&) = delete;
    bool works() const { return at_ >= 0 && partly_; }     // the list ends early, after its first rows
    bool failsAtOnce() const { return at_ >= 0 && none_; }  // nothing of the list can be read
    bool putBack() {
        const bool ok = at_ >= 0 && write(kept_);
        at_ = -1;
        return ok;
    }

private:
    void damage(const QString& text, char kind, const QString& list, const QString& lost) {
        if (sql(song_, QStringLiteral("PRAGMA wal_checkpoint(TRUNCATE)")) != QVariant(QStringLiteral("0"))) return;  // from here on the pages are in the file itself
        const auto all = firstColumn(song_, list).size();
        const int size = sql(song_, QStringLiteral("PRAGMA page_size")).toInt();
        QFile f(database(song_));
        if (size <= 0 || all == 0 || !f.open(QIODevice::ReadOnly)) return;
        const QByteArray bytes = f.readAll();
        f.close();
        for (qint64 at = size; at + size <= bytes.size(); at += size) {
            const QByteArray page = bytes.mid(at, size);
            if (page[0] != kind || !page.contains(text.toLatin1())) continue;
            kept_ = page;
            at_ = at;
            if (!write(QByteArray(size, '\xff'))) return;
            const QStringList left = firstColumn(song_, list);
            partly_ = !left.isEmpty() && left.size() < all && !left.contains(lost);
            none_ = left.isEmpty();
            if (partly_ || (none_ && kind == char(Page::Rows))) return;  // an index page at the list's beginning isn't the one that is meant
            if (!putBack()) return;
        }
    }
    // A change by another program makes an open song look at the file again. A row that gets the value it has isn't written, so the title
    // changes and changes back.
    bool write(const QByteArray& page) {
        QFile f(database(song_));
        if (!f.open(QIODevice::ReadWrite) || !f.seek(at_) || f.write(page) != page.size()) return false;
        f.close();
        bool there = false, back = false;
        sql(song_, QStringLiteral("UPDATE workspace SET title = title || 'x'"), &there);
        sql(song_, QStringLiteral("UPDATE workspace SET title = substr(title, 1, length(title) - 1)"), &back);
        return there && back;
    }
    QString song_;
    qint64 at_ = -1;
    bool partly_ = false, none_ = false;
    QByteArray kept_;
};

// What a refused start may not change: requests, plan attempts, sessions, places for answers and the run's record. An index counts them,
// so this can be read in a damaged song too.
inline QStringList kept(const QString& song) {
    QStringList out;
    for (const char* what : {"events WHERE kind >= 'toolloop.' AND kind < 'toolloop/'", "events WHERE kind >= 'plan.llm.' AND kind < 'plan.llm/'", "sessions", "tasks", "attempts",
                             "provider_attempts", "candidates", "revisions"})
        out << QLatin1String(what) + ": " + sql(song, QStringLiteral("SELECT count(*) FROM ") + QLatin1String(what)).toString();
    return out;
}

}  // namespace mg5313
