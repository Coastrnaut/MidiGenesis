#pragma once
// MG-4303: one history record of a song whose number can't be read, as after a disk fault. Real SQLite file; the song may be open meanwhile.
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QString>
#include <QVariant>

namespace private_canary {

inline constexpr const char* kDamagedWords = "history record of this song is damaged";  // of the sentence the person reads

// Runs one statement and gives the first value it returns; a null QVariant when it fails.
inline QVariant onSongFile(const std::string& database, const QString& statement, bool* ok = nullptr) {
    static int number = 0;
    const QString name = QStringLiteral("damaged_history_%1").arg(++number);
    QVariant out;
    {
        auto db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), name);
        db.setDatabaseName(QString::fromStdString(database));
        bool done = false;
        if (db.open()) {
            QSqlQuery q(db);
            done = q.exec(statement);
            if (done && q.next()) out = q.value(0);
        }
        if (ok) *ok = done;
    }
    QSqlDatabase::removeDatabase(name);
    return out;
}

inline const QString kDamagedRecord = QStringLiteral("(SELECT min(seq) FROM events WHERE subject = (SELECT uuid FROM workspace))");  // the song's id is in the column uuid

inline bool damageHistory(const std::string& database) {
    bool ok = false;
    onSongFile(database, QStringLiteral("UPDATE events SET id = 'evt_%1' WHERE seq = ").arg(QString(36, QLatin1Char('!'))) + kDamagedRecord, &ok);
    return ok;
}
// The whole damaged record as one text, to see that nobody changed it.
inline QString damagedRecord(const std::string& database) {
    return onSongFile(database, QStringLiteral("SELECT id || kind || payload || created_at FROM events WHERE seq = ") + kDamagedRecord).toString();
}

}  // namespace private_canary
