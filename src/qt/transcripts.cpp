// MG-179 local transcript retention: redacted JSON per session, purge and deletion. No network.
// MG-4173: expiry with a report; only files proven to be studio transcripts are rewritten or deleted.
#include "midigenesis/qt/transcripts.h"
#include "midigenesis/ai/redaction_surfaces.h"

#include <QDir>
#include <QFileInfo>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QSaveFile>
#include <QStandardPaths>

namespace mg::qt {

namespace {
bool safeId(const QString& id) {
    static const QRegularExpression re("^[A-Za-z0-9_-]{1,64}$");
    return re.match(id).hasMatch();
}
QJsonObject toJson(const TranscriptEntry& e) {
    return {{"at", e.at.toUTC().toString(Qt::ISODate)}, {"provider", e.provider}, {"model", e.model}, {"request", e.request}, {"response", e.response}};
}
// MG-4173: what a "<name>.json" in the folder is. Only Transcript files are ever rewritten or deleted.
enum class FileKind { Transcript, Foreign, Unreadable };
struct ReadFile {
    FileKind kind = FileKind::Foreign;
    std::vector<TranscriptEntry> entries;
};
ReadFile classify(const QString& path, const QString& id) {
    ReadFile out;
    if (!safeId(id)) return out;  // not a name the studio writes
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) {
        out.kind = FileKind::Unreadable;
        return out;
    }
    QJsonParseError err;
    const auto doc = QJsonDocument::fromJson(f.readAll(), &err);
    if (err.error != QJsonParseError::NoError || !doc.isObject()) return out;
    const auto root = doc.object();
    if (!root["version"].isDouble() || root["version"].toInt() != 1 || root["session"].toString() != id || !root["entries"].isArray())
        return out;
    out.kind = FileKind::Transcript;
    for (const auto& v : root["entries"].toArray()) {
        const auto o = v.toObject();
        out.entries.push_back({id, QDateTime::fromString(o["at"].toString(), Qt::ISODate), o["provider"].toString(), o["model"].toString(),
                               o["request"].toString(), o["response"].toString()});
    }
    return out;
}
std::vector<TranscriptEntry> readFile(const QString& path, const QString& id) {
    auto r = classify(path, id);
    return r.kind == FileKind::Transcript ? std::move(r.entries) : std::vector<TranscriptEntry>{};
}
// Regular, non-link *.json files directly in the folder, by name.
QStringList jsonFiles(const QString& dir) { return QDir(dir).entryList({"*.json"}, QDir::Files | QDir::NoSymLinks, QDir::Name); }
QString plural(int n, const char* one, const char* many) { return QString::number(n) + " " + (n == 1 ? one : many); }
bool writeFile(const QString& path, const QString& id, const std::vector<TranscriptEntry>& entries) {
    QJsonArray arr;
    for (const auto& e : entries) arr.append(toJson(e));
    QSaveFile f(path);
    if (!f.open(QIODevice::WriteOnly)) return false;
    f.write(QJsonDocument(QJsonObject{{"version", 1}, {"session", id}, {"entries", arr}}).toJson(QJsonDocument::Indented));
    return f.commit();
}
}  // namespace

QString defaultTranscriptDirectory() { return QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation) + "/transcripts"; }

bool retentionDaysValid(int days) { return days >= 0 && days <= 365; }

TranscriptStore::TranscriptStore(QString directory, int retentionDays, mg::ai::PrivacyPolicy policy)
    : dir_(std::move(directory)), days_(retentionDays), policy_(std::move(policy)) {}

Result<bool> TranscriptStore::append(const TranscriptEntry& e) {
    if (!retentionDaysValid(days_)) return Result<bool>::fail("transcript.retention", "retention must be 0 (off) to 365 days");
    if (!safeId(e.sessionId)) return Result<bool>::fail("transcript.bad_session", "session ids are 1-64 letters, digits, '-' or '_'");
    if (days_ == 0) return false;  // off by default: nothing is written
    if (!QDir().mkpath(dir_)) return Result<bool>::fail("transcript.io", "the transcript folder cannot be created");
    TranscriptEntry red = e;
    // MG-3474: the desktop transcript's free text is the one shared surface redaction.
    red.request = QString::fromStdString(mg::ai::redactSurfaceText(e.request.toStdString(), policy_));
    red.response = QString::fromStdString(mg::ai::redactSurfaceText(e.response.toStdString(), policy_));
    red.provider = QString::fromStdString(mg::ai::redactSurfaceText(e.provider.toStdString(), policy_));
    const QString path = QDir(dir_).filePath(e.sessionId + ".json");
    std::vector<TranscriptEntry> entries;
    if (QFileInfo::exists(path) || QFileInfo(path).isSymLink()) {
        auto existing = classify(path, e.sessionId);
        if (existing.kind != FileKind::Transcript || QFileInfo(path).isSymLink())
            return Result<bool>::fail("transcript.io", "a file with this name is not a studio transcript; it was left in place");
        entries = std::move(existing.entries);
    }
    entries.push_back(red);
    if (!writeFile(path, e.sessionId, entries)) return Result<bool>::fail("transcript.io", "the transcript could not be written");
    return true;
}

bool TranscriptExpiry::changedNothing() const {
    return entriesRemoved == 0 && filesDeleted == 0 && filesShortened == 0 && failed.isEmpty() && undated.isEmpty() && foreign.isEmpty();
}

QString TranscriptExpiry::text() const {
    if (changedNothing()) return {};
    QStringList parts;
    if (entriesRemoved > 0 || filesDeleted > 0 || filesShortened > 0)
        parts << plural(entriesRemoved, "expired transcript entry", "expired transcript entries") + " removed (" +
                     plural(filesDeleted, "file", "files") + " deleted, " + QString::number(filesShortened) + " shortened).";
    if (!failed.isEmpty()) parts << "Could not be read, deleted or shortened: " + failed.join(", ") + ".";
    if (!undated.isEmpty()) parts << "Kept, date not readable: " + undated.join(", ") + ".";
    if (!foreign.isEmpty()) parts << "Not studio transcripts, left in place: " + foreign.join(", ") + ".";
    return parts.join(" ");
}

TranscriptExpiry TranscriptStore::run(const QDateTime& now, const QDateTime& keepUpTo, bool apply) const {
    TranscriptExpiry out;
    const QDateTime cutoff = now.toUTC().addDays(-days_);
    for (const auto& name : jsonFiles(dir_)) {
        const QString path = QDir(dir_).filePath(name);
        auto file = classify(path, name.chopped(5));
        if (file.kind == FileKind::Foreign) {
            out.foreign << name;
            continue;
        }
        if (file.kind == FileKind::Unreadable) {
            out.failed << name;
            continue;
        }
        auto& entries = file.entries;
        const auto before = entries.size();
        bool undated = false;
        QDateTime oldest, newest;  // of this file's removed entries
        int held = 0;
        auto goes = [&](const TranscriptEntry& t) {
            if (days_ <= 0) return true;  // retention switched off: nothing written by the studio may stay
            if (!t.at.isValid()) {
                undated = true;  // no readable end date: it stays
                return false;
            }
            return t.at < cutoff;
        };
        std::erase_if(entries, [&](const TranscriptEntry& t) {
            if (!goes(t)) return false;
            // The person said no to deleting it. Under "off" the question named every entry (also an undated or a
            // future-dated one), so every entry is held; otherwise only those before the cut-off it named.
            if (keepUpTo.isValid() && (days_ <= 0 || t.at < keepUpTo)) {
                held += 1;
                return false;
            }
            if (t.at.isValid()) {
                if (!oldest.isValid() || t.at < oldest) oldest = t.at;
                if (!newest.isValid() || t.at > newest) newest = t.at;
            }
            return true;
        });
        if (undated) out.undated << name;
        if (held > 0) {
            out.entriesHeld += held;
            out.held << name;
        }
        const int removed = static_cast<int>(before - entries.size());
        auto count = [&] {
            out.entriesRemoved += removed;
            if (oldest.isValid() && (!out.oldestRemoved.isValid() || oldest < out.oldestRemoved)) out.oldestRemoved = oldest;
            if (newest.isValid() && (!out.newestRemoved.isValid() || newest > out.newestRemoved)) out.newestRemoved = newest;
        };
        if (entries.empty()) {
            if (apply && !QFile::remove(path)) {
                out.failed << name;
                continue;
            }
            out.filesDeleted += 1;
            count();
        } else if (removed > 0) {
            if (apply && !writeFile(path, name.chopped(5), entries)) {
                out.failed << name;  // QSaveFile: the old file stays whole
                continue;
            }
            out.filesShortened += 1;
            count();
        }
    }
    return out;
}

TranscriptExpiry TranscriptStore::expire(const QDateTime& now, const QDateTime& keepUpTo) { return run(now, keepUpTo, true); }

TranscriptExpiry TranscriptStore::planExpiry(const QDateTime& now, const QDateTime& keepUpTo) const { return run(now, keepUpTo, false); }

bool TranscriptStore::deleteSession(const QString& sessionId) {
    if (!safeId(sessionId)) return false;
    const QString path = QDir(dir_).filePath(sessionId + ".json");
    const QFileInfo info(path);
    if (!info.isFile() || info.isSymLink() || classify(path, sessionId).kind != FileKind::Transcript) return false;  // MG-4173
    return QFile::remove(path);
}

int TranscriptStore::deleteAll() {
    int n = 0;
    for (const auto& id : sessions()) n += deleteSession(id) ? 1 : 0;
    return n;
}

QStringList TranscriptStore::sessions() const {
    QStringList out;
    for (const auto& f : jsonFiles(dir_)) {
        const QString id = f.chopped(5);
        if (safeId(id) && classify(QDir(dir_).filePath(f), id).kind == FileKind::Transcript) out << id;  // MG-4173
    }
    return out;
}

std::vector<TranscriptEntry> TranscriptStore::load(const QString& sessionId) const {
    if (!safeId(sessionId)) return {};
    return readFile(QDir(dir_).filePath(sessionId + ".json"), sessionId);
}

}  // namespace mg::qt
