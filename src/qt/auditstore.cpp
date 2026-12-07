// MG-180 session audit files: plain (SHA-256 integrity line) or DPAPI-encrypted for the current Windows user;
// atomic saves, retention and deletion. No network.
#include "midigenesis/qt/auditstore.h"

#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>
#include <QSaveFile>
#include <QStandardPaths>

#include "midigenesis/qt/transcripts.h"

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <dpapi.h>
#endif

namespace mg::qt {

namespace {
const QByteArray kPlain = "MGAUDIT1 plain ";
const QByteArray kDpapi = "MGAUDIT1 dpapi\n";
constexpr qint64 kMaxAuditFileBytes = 64 * 1024 * 1024;

bool safeId(const QString& id) {
    static const QRegularExpression re("^[A-Za-z0-9_-]{1,64}$");
    return re.match(id).hasMatch();
}

#ifdef _WIN32
std::optional<QByteArray> protect(const QByteArray& in) {
    DATA_BLOB input{static_cast<DWORD>(in.size()), reinterpret_cast<BYTE*>(const_cast<char*>(in.constData()))};
    DATA_BLOB output{};
    if (!CryptProtectData(&input, L"MidiGenesis session audit", nullptr, nullptr, nullptr, CRYPTPROTECT_UI_FORBIDDEN, &output)) return std::nullopt;
    QByteArray out(reinterpret_cast<const char*>(output.pbData), static_cast<qsizetype>(output.cbData));
    SecureZeroMemory(output.pbData, output.cbData);
    LocalFree(output.pbData);
    return out;
}
std::optional<QByteArray> unprotect(const QByteArray& in) {
    DATA_BLOB input{static_cast<DWORD>(in.size()), reinterpret_cast<BYTE*>(const_cast<char*>(in.constData()))};
    DATA_BLOB output{};
    if (!CryptUnprotectData(&input, nullptr, nullptr, nullptr, nullptr, CRYPTPROTECT_UI_FORBIDDEN, &output)) return std::nullopt;
    QByteArray out(reinterpret_cast<const char*>(output.pbData), static_cast<qsizetype>(output.cbData));
    SecureZeroMemory(output.pbData, output.cbData);
    LocalFree(output.pbData);
    return out;
}
#else
std::optional<QByteArray> protect(const QByteArray&) { return std::nullopt; }
std::optional<QByteArray> unprotect(const QByteArray&) { return std::nullopt; }
#endif

Result<mg::ai::SessionAudit> parseJson(const QByteArray& json) {
    auto j = Json::parse(json.toStdString());
    if (!j.ok()) return Result<mg::ai::SessionAudit>::fail("audit.format", "the audit body is not valid JSON");
    return mg::ai::auditFromJson(j.value());
}
}  // namespace

QString defaultAuditDirectory() { return QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation) + "/audits"; }

Result<QByteArray> encodeAuditFile(const mg::ai::SessionAudit& a, bool encrypt) {
    const QByteArray json = QByteArray::fromStdString(mg::ai::auditToJson(a).dump(2));
    if (!encrypt) return kPlain + QCryptographicHash::hash(json, QCryptographicHash::Sha256).toHex() + "\n" + json;
    auto blob = protect(json);
#ifdef _WIN32
    if (!blob) return Result<QByteArray>::fail("audit.encrypt_failed", "the audit could not be encrypted for this Windows user");
#else
    // MG-989: no Windows data protection here; refuse instead of writing the audit in plain text.
    if (!blob)
        return Result<QByteArray>::fail("audit.encrypt_failed",
                                        "encrypted audits need Windows data protection, which this platform does not have; save the audit without encryption");
#endif
    return kDpapi + blob->toBase64() + "\n";
}

Result<mg::ai::SessionAudit> decodeAuditFile(const QByteArray& bytes) {
    using R = Result<mg::ai::SessionAudit>;
    if (bytes.startsWith(kPlain)) {
        const qsizetype nl = bytes.indexOf('\n');
        if (nl < 0) return R::fail("audit.format", "the audit header is incomplete");
        const QByteArray expected = bytes.mid(kPlain.size(), nl - kPlain.size()).trimmed();
        const QByteArray json = bytes.mid(nl + 1);
        if (QCryptographicHash::hash(json, QCryptographicHash::Sha256).toHex() != expected)
            return R::fail("audit.integrity", "the audit file was modified after it was saved");
        return parseJson(json);
    }
    if (bytes.startsWith(kDpapi)) {
        const QByteArray blob = QByteArray::fromBase64(bytes.mid(kDpapi.size()).trimmed());
        auto json = unprotect(blob);
        if (!json) return R::fail("audit.decrypt_failed", "the audit cannot be decrypted (other user or computer, or the file was modified)");
        return parseJson(*json);
    }
    return R::fail("audit.format", "not a MidiGenesis session audit file");
}

AuditStore::AuditStore(QString directory, int retentionDays) : dir_(std::move(directory)), days_(retentionDays) {}

Result<bool> AuditStore::save(const mg::ai::SessionAudit& a, bool encrypt) {
    if (!retentionDaysValid(days_)) return Result<bool>::fail("audit.retention", "retention must be 0 (off) to 365 days");
    if (!safeId(QString::fromStdString(a.sessionId)))
        return Result<bool>::fail("audit.bad_session", "session ids are 1-64 letters, digits, '-' or '_'");
    if (days_ == 0) return false;
    auto bytes = encodeAuditFile(a, encrypt);
    if (!bytes.ok()) return bytes.error();
    if (!QDir().mkpath(dir_)) return Result<bool>::fail("audit.io", "the audit folder cannot be created");
    QSaveFile f(QDir(dir_).filePath(QString::fromStdString(a.sessionId) + ".mgaudit"));
    if (!f.open(QIODevice::WriteOnly) || f.write(bytes.value()) != bytes.value().size() || !f.commit())
        return Result<bool>::fail("audit.io", "the audit could not be written");
    return true;
}

Result<mg::ai::SessionAudit> AuditStore::load(const QString& sessionId) const {
    if (!safeId(sessionId)) return Result<mg::ai::SessionAudit>::fail("audit.bad_session", "invalid session id");
    QFile f(QDir(dir_).filePath(sessionId + ".mgaudit"));
    if (!f.open(QIODevice::ReadOnly)) return Result<mg::ai::SessionAudit>::fail("audit.io", "the audit file cannot be read");
    if (f.size() > kMaxAuditFileBytes) return Result<mg::ai::SessionAudit>::fail("audit.format", "the audit file is too large");
    return decodeAuditFile(f.readAll());
}

int AuditStore::purgeExpired(const QDateTime& now) {
    int removed = 0;
    const QDateTime cutoff = now.toUTC().addDays(-days_);
    for (const auto& id : sessions()) {
        const QString path = QDir(dir_).filePath(id + ".mgaudit");
        if (days_ == 0 || QFileInfo(path).lastModified().toUTC() < cutoff) removed += QFile::remove(path) ? 1 : 0;
    }
    return removed;
}

bool AuditStore::deleteSession(const QString& sessionId) {
    if (!safeId(sessionId)) return false;
    return QFile::remove(QDir(dir_).filePath(sessionId + ".mgaudit"));
}

int AuditStore::deleteAll() {
    int n = 0;
    for (const auto& id : sessions()) n += deleteSession(id) ? 1 : 0;
    return n;
}

QStringList AuditStore::sessions() const {
    QStringList out;
    for (const auto& f : QDir(dir_).entryList({"*.mgaudit"}, QDir::Files, QDir::Name)) {
        const QString id = f.chopped(8);
        if (safeId(id)) out << id;
    }
    return out;
}

}  // namespace mg::qt
