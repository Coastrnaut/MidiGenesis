#pragma once
// Local transcript retention (MG-179). Off by default (0 days): nothing is written. When the user enables it
// (1..365 days), each session is one JSON file holding only redacted request/response text; entries older than the
// retention are purged, and sessions can be deleted one by one or all at once. Session ids are restricted to
// [A-Za-z0-9_-]{1,64} so a file name can never leave the transcript directory. Encryption is added by MG-180.
#include <QDateTime>
#include <QString>
#include <QStringList>
#include <vector>

#include "midigenesis/ai/privacy.h"
#include "midigenesis/core/result.h"

namespace mg::qt {

QString defaultTranscriptDirectory();  // per-user application data folder + "/transcripts"
bool retentionDaysValid(int days);     // 0 (off) .. 365

struct TranscriptEntry {
    QString sessionId;
    QDateTime at;      // UTC
    QString provider;
    QString model;
    QString request;   // redacted on write
    QString response;  // redacted on write
};

class TranscriptStore {
public:
    TranscriptStore(QString directory, int retentionDays, mg::ai::PrivacyPolicy policy);
    // ok(true): written; ok(false): retention off, nothing written; errors transcript.bad_session, transcript.retention, transcript.io.
    Result<bool> append(const TranscriptEntry& e);
    int purgeExpired(const QDateTime& now);  // entries removed; files left empty are deleted
    bool deleteSession(const QString& sessionId);
    int deleteAll();                         // transcript files deleted
    QStringList sessions() const;            // sorted session ids
    std::vector<TranscriptEntry> load(const QString& sessionId) const;
    int retentionDays() const { return days_; }
    const QString& directory() const { return dir_; }

private:
    QString dir_;
    int days_;
    mg::ai::PrivacyPolicy policy_;
};

}  // namespace mg::qt
