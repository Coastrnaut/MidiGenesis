#pragma once
// MG-2462: the notes of the main branch's head, read straight from the workspace file with SQLite and JSON only. It shares no code
// with the program that stored them (no store, service or envelope reader). Test-only.
#include <QByteArray>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QString>
#include <QVariant>

#include <algorithm>
#include <array>
#include <optional>
#include <vector>

namespace mg::test {

// track id, start, duration, pitch, velocity, note id, locked; a list of rows is sorted by all seven.
using NoteRow = std::array<qint64, 7>;

struct StoredNotes {
    QString head;        // the revision id that main points at
    QByteArray score;    // the stored song, as it lies in the file
    QString scoreHash;   // the name it is stored under
    std::vector<NoteRow> rows;
};

inline NoteRow noteRow(qint64 track, const QJsonArray& stored) {  // stored: [id, start, duration, pitch, velocity, articulation, locked, ...]
    return {track, stored[1].toInteger(-1), stored[2].toInteger(-1), stored[3].toInteger(-1), stored[4].toInteger(-1), stored[0].toInteger(-1),
            stored[6].toBool() ? 1 : 0};
}

// Nothing when the file, the head or the song can't be read.
inline std::optional<StoredNotes> readStoredNotes(const QString& file) {
    const QString name = QStringLiteral("mg2462_reader");
    std::optional<StoredNotes> out;
    {
        QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), name);
        db.setDatabaseName(file);
        db.setConnectOptions(QStringLiteral("QSQLITE_OPEN_READONLY"));
        if (db.open()) {
            QSqlQuery q(db);
            if (q.exec(QStringLiteral("SELECT r.id, r.score_hash, b.data FROM branches h JOIN revisions r ON r.id = h.head_revision "
                                      "JOIN blobs b ON b.hash = r.score_hash WHERE h.name = 'main'")) &&
                q.next())
                out = StoredNotes{q.value(0).toString(), q.value(2).toByteArray(), q.value(1).toString(), {}};
        }
        db.close();
    }
    QSqlDatabase::removeDatabase(name);
    if (!out) return out;
    const QJsonDocument song = QJsonDocument::fromJson(out->score);
    if (!song.isObject() || !song.object().value(QStringLiteral("tracks")).isArray()) return std::nullopt;
    for (const auto& t : song.object().value(QStringLiteral("tracks")).toArray()) {
        const QJsonObject track = t.toObject();
        for (const auto& n : track.value(QStringLiteral("notes")).toArray())
            out->rows.push_back(noteRow(track.value(QStringLiteral("id")).toInteger(-1), n.toArray()));
    }
    std::sort(out->rows.begin(), out->rows.end());
    return out;
}

}  // namespace mg::test
