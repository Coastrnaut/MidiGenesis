#pragma once
// Local transcript retention (MG-179). Off by default (0 days): nothing is written. When the user enables it
// (1..365 days), each session is one JSON file holding only redacted request/response text; entries older than the
// retention are purged, and sessions can be deleted one by one or all at once. Session ids are restricted to
// [A-Za-z0-9_-]{1,64} so a file name can never leave the transcript directory. Encryption is added by MG-180.
// MG-4173: the provider studio runs expire() when it is created, when its folder changes, after every write and every
// 60 minutes. Expiry and deletion touch only regular, non-link "<id>.json" files directly in the folder that hold a
// studio transcript (version 1, session equal to the file name, an entries array); every other file stays and is named.
// An entry without a readable date stays while retention is above 0. Nothing is sent anywhere.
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

// MG-4173: what an expiry removed (or, from planExpiry, would remove), and the files it named. File names only.
struct TranscriptExpiry {
    int entriesRemoved = 0;
    int filesDeleted = 0;    // no entry left
    int filesShortened = 0;  // rewritten with fewer entries
    QStringList failed;      // could not be read, deleted or rewritten; their entries stay and are not counted
    QStringList undated;     // kept (whole or in part) because an entry date cannot be read
    QStringList foreign;     // .json files that are not studio transcripts; left in place, byte-identical
    QDateTime oldestRemoved;  // MG-4173: the dates of the removed entries that have one (invalid when none)
    QDateTime newestRemoved;
    int entriesHeld = 0;      // MG-4173: expired entries kept because the person said no to deleting them (keepUpTo)
    QStringList held;         // the files that hold them
    bool changedNothing() const;
    QString text() const;    // person-facing summary; empty when changedNothing()
};

class TranscriptStore {
public:
    TranscriptStore(QString directory, int retentionDays, mg::ai::PrivacyPolicy policy);
    // ok(true): written; ok(false): retention off, nothing written; errors transcript.bad_session, transcript.retention, transcript.io.
    // MG-4173: also transcript.io when "<id>.json" exists and is not a studio transcript (it is left in place).
    Result<bool> append(const TranscriptEntry& e);
    // MG-4173: entries older than now - retention days go (retention 0: every entry); a file left empty is deleted.
    // keepUpTo (MG-4173): after the person's no, an expired entry dated before it stays and is counted in entriesHeld;
    // with retention 0 every entry stays (undated and future-dated ones too). Invalid = none held; newer entries
    // expire as the retention says.
    TranscriptExpiry expire(const QDateTime& now, const QDateTime& keepUpTo = {});
    TranscriptExpiry planExpiry(const QDateTime& now, const QDateTime& keepUpTo = {}) const;  // the same counts; deletes and writes nothing
    int purgeExpired(const QDateTime& now) { return expire(now).entriesRemoved; }  // MG-179 callers
    bool deleteSession(const QString& sessionId);  // only a studio transcript file
    int deleteAll();                         // studio transcript files deleted; other files stay
    QStringList sessions() const;            // sorted session ids
    std::vector<TranscriptEntry> load(const QString& sessionId) const;
    int retentionDays() const { return days_; }
    const QString& directory() const { return dir_; }

private:
    TranscriptExpiry run(const QDateTime& now, const QDateTime& keepUpTo, bool apply) const;
    QString dir_;
    int days_;
    mg::ai::PrivacyPolicy policy_;
};

}  // namespace mg::qt
