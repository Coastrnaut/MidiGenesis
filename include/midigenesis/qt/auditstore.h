#pragma once
// Session audit files (MG-180). Plain files carry a SHA-256 integrity line; encrypted files hold the JSON protected
// with the Windows data protection API for the current user (CryptProtectData: same user and, normally, the same
// computer can decrypt; its built-in MAC rejects tampered data). Files live in a per-user folder, follow the MG-179
// retention (0 = not saved, 1..365 days, by file age) and can be deleted. Saves are atomic.
#include <QByteArray>
#include <QDateTime>
#include <QString>
#include <QStringList>

#include "midigenesis/ai/audit.h"
#include "midigenesis/core/result.h"

namespace mg::qt {

QString defaultAuditDirectory();  // per-user application data folder + "/audits"

// "MGAUDIT1 plain <sha256>\n<json>" or "MGAUDIT1 dpapi\n<base64>". Errors: audit.encrypt_failed.
Result<QByteArray> encodeAuditFile(const mg::ai::SessionAudit& a, bool encrypt);
// Errors: audit.format, audit.integrity, audit.decrypt_failed, audit.version.
Result<mg::ai::SessionAudit> decodeAuditFile(const QByteArray& bytes);

class AuditStore {
public:
    AuditStore(QString directory, int retentionDays);
    // ok(true): saved as <session>.mgaudit; ok(false): retention off, nothing written.
    // Errors: audit.bad_session, audit.retention, audit.io, audit.encrypt_failed.
    Result<bool> save(const mg::ai::SessionAudit& a, bool encrypt);
    Result<mg::ai::SessionAudit> load(const QString& sessionId) const;
    int purgeExpired(const QDateTime& now);  // files older than the retention (all files when retention is 0)
    bool deleteSession(const QString& sessionId);
    int deleteAll();
    QStringList sessions() const;

private:
    QString dir_;
    int days_;
};

}  // namespace mg::qt
