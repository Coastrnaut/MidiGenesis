// MG-4748 backlog.mg_4748.older_song: `midigenesis_ws studio reproduce` on a song in the previous storage format says how to
// upgrade a copy, and changes nothing. The steps are then followed on a copy: the backup command upgrades it, the replay gives
// its report, and the original keeps its bytes. A synthetic song in a temporary folder. Offline.
#include "mg_test_main.h"
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QTemporaryDir>
#include <QtTest>

#include <sstream>

#include "midigenesis/core/json.h"
#include "midigenesis/workspace/schema.h"
#include "ws_cli.h"

namespace {

struct Out {
    int code = -1;
    std::string out, err;
    mg::Json env() const {
        auto j = mg::Json::parse(out);
        return j.ok() ? j.value() : mg::Json();
    }
};

Out ws(std::vector<std::string> args) {
    std::ostringstream o, e;
    std::istringstream in;
    Out r;
    r.code = mg::wscli::run(args, o, e, in);
    r.out = o.str();
    r.err = e.str();
    return r;
}

// Takes the last step of the storage format back, so that the song looks as the previous format wrote it.
QString toPreviousFormat(const QString& database) {
    QString problem;
    {
        QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), QStringLiteral("mg4748"));
        db.setDatabaseName(database);
        if (!db.open()) problem = QStringLiteral("cannot open");
        for (const char* sql : {"ALTER TABLE provider_budgets DROP COLUMN max_call_cost_micros", "ALTER TABLE provider_budgets DROP COLUMN breaker_threshold",
                                "ALTER TABLE provider_attempts DROP COLUMN retained_context_tokens", "DELETE FROM schema_migrations WHERE version = 12",
                                "PRAGMA user_version = 11"}) {
            QSqlQuery q(db);
            if (problem.isEmpty() && !q.exec(QString::fromLatin1(sql))) problem = QString::fromLatin1(sql);
        }
        db.close();
    }
    QSqlDatabase::removeDatabase(QStringLiteral("mg4748"));
    return problem;
}

QByteArray hashOf(const QString& path) {
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? QCryptographicHash::hash(f.readAll(), QCryptographicHash::Sha256) : QByteArray();
}

}  // namespace

class TestMg4748OlderSong : public QObject {
    Q_OBJECT

private slots:
    void theRefusalCanBeFollowed() {
        // A new storage format needs its own step back in toPreviousFormat.
        QCOMPARE(mg::ws::kSchemaVersion, 12);
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString song = tmp.filePath(QStringLiteral("song")), copy = tmp.filePath(QStringLiteral("copy"));
        const QString database = song + QStringLiteral("/workspace.sqlite");
        const std::string plan = std::string(MG_R6_SONGS_DIR) + "/main-02.mgl";
        const Out made = ws({"import", plan, "--into", song.toStdString(), "--seed", "20261203", "--json"});
        QVERIFY2(made.code == 0, (made.out + made.err).c_str());
        const QString problem = toPreviousFormat(database);
        QVERIFY2(problem.isEmpty(), qPrintable(problem));
        const QByteArray before = hashOf(database);
        QVERIFY(!before.isEmpty());

        const Out refused = ws({"studio", "reproduce", "--project", song.toStdString(), "--seeds", "1", "--json"});
        QVERIFY(refused.code != 0);
        QCOMPARE(refused.env()["error"]["code"].asString(), std::string("ws.store.read_only"));
        const std::string words = refused.env()["error"]["message"].asString();
        for (const char* step : {"copy its folder", "midigenesis_ws backup", "on the copy", "the original stays as it is"})
            QVERIFY2(words.find(step) != std::string::npos, words.c_str());
        QVERIFY2(words.find(tmp.path().toStdString()) == std::string::npos, words.c_str());
        QCOMPARE(hashOf(database), before);

        QVERIFY(QDir().mkpath(copy));
        for (const QString& name : QDir(song).entryList(QDir::Files))
            QVERIFY(QFile::copy(song + QLatin1Char('/') + name, copy + QLatin1Char('/') + name));
        const Out upgraded = ws({"backup", copy.toStdString(), "--json"});
        QVERIFY2(upgraded.code == 0, (upgraded.out + upgraded.err).c_str());
        const Out replayed = ws({"studio", "reproduce", "--project", copy.toStdString(), "--seeds", "1", "--json"});
        QVERIFY2(replayed.code == 0, replayed.out.c_str());
        QCOMPARE(replayed.env()["result"]["outcome"].asString(), std::string("reproduced"));
        QCOMPARE(hashOf(database), before);
        QCOMPARE(ws({"studio", "reproduce", "--project", song.toStdString(), "--seeds", "1", "--json"}).code, refused.code);
    }
};

MG_QTEST_GUILESS_MAIN(mg4748_older_song, TestMg4748OlderSong)
#include "test_mg4748_older_song.moc"
