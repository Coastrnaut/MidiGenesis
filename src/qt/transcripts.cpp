// MG-179 local transcript retention: redacted JSON per session, purge and deletion. No network.
#include "midigenesis/qt/transcripts.h"
#include "midigenesis/ai/redaction_surfaces.h"

#include <QDir>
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
std::vector<TranscriptEntry> readFile(const QString& path, const QString& id) {
    std::vector<TranscriptEntry> out;
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return out;
    const auto doc = QJsonDocument::fromJson(f.readAll());
    for (const auto& v : doc.object()["entries"].toArray()) {
        const auto o = v.toObject();
        out.push_back({id, QDateTime::fromString(o["at"].toString(), Qt::ISODate), o["provider"].toString(), o["model"].toString(),
                       o["request"].toString(), o["response"].toString()});
    }
    return out;
}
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
    auto entries = readFile(path, e.sessionId);
    entries.push_back(red);
    if (!writeFile(path, e.sessionId, entries)) return Result<bool>::fail("transcript.io", "the transcript could not be written");
    return true;
}

int TranscriptStore::purgeExpired(const QDateTime& now) {
    int removed = 0;
    const QDateTime cutoff = now.toUTC().addDays(-days_);
    for (const auto& id : sessions()) {
        const QString path = QDir(dir_).filePath(id + ".json");
        auto entries = readFile(path, id);
        const auto before = entries.size();
        if (days_ > 0) std::erase_if(entries, [&](const TranscriptEntry& t) { return !t.at.isValid() || t.at < cutoff; });
        else entries.clear();  // retention switched off: nothing may stay
        removed += static_cast<int>(before - entries.size());
        if (entries.empty()) QFile::remove(path);
        else if (entries.size() != before) writeFile(path, id, entries);
    }
    return removed;
}

bool TranscriptStore::deleteSession(const QString& sessionId) {
    if (!safeId(sessionId)) return false;
    return QFile::remove(QDir(dir_).filePath(sessionId + ".json"));
}

int TranscriptStore::deleteAll() {
    int n = 0;
    for (const auto& id : sessions()) n += deleteSession(id) ? 1 : 0;
    return n;
}

QStringList TranscriptStore::sessions() const {
    QStringList out;
    for (const auto& f : QDir(dir_).entryList({"*.json"}, QDir::Files, QDir::Name)) {
        const QString id = f.chopped(5);
        if (safeId(id)) out << id;
    }
    return out;
}

std::vector<TranscriptEntry> TranscriptStore::load(const QString& sessionId) const {
    if (!safeId(sessionId)) return {};
    return readFile(QDir(dir_).filePath(sessionId + ".json"), sessionId);
}

}  // namespace mg::qt
