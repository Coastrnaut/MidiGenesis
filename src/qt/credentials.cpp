// MG-169 secure API credentials: Windows Credential Manager store, dev-only environment override, redaction.
#include "midigenesis/qt/credentials.h"

#include <QRegularExpression>
#include <QtGlobal>

#include "midigenesis/ai/privacy.h"

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <wincred.h>
#endif

namespace mg::qt {

Result<QString> validateApiKey(const QString& raw) {
    const QString key = raw.trimmed();
    if (key.isEmpty()) return Result<QString>::fail("cred.empty", "the API key is empty");
    if (key.size() < kMinApiKeyLength) return Result<QString>::fail("cred.too_short", "the API key is too short to be valid");
    if (key.size() > kMaxApiKeyLength) return Result<QString>::fail("cred.too_long", "the API key is too long to be valid");
    for (QChar c : key)
        if (c.unicode() < 0x21 || c.unicode() > 0x7e) return Result<QString>::fail("cred.bad_chars", "the API key contains spaces or characters that are not allowed");
    return key;
}

#ifdef _WIN32
std::optional<QString> WindowsCredentialStore::read(const QString& target) const {
    PCREDENTIALW cred = nullptr;
    if (!CredReadW(reinterpret_cast<LPCWSTR>(target.utf16()), CRED_TYPE_GENERIC, 0, &cred)) return std::nullopt;
    std::optional<QString> out;
    if (cred->CredentialBlobSize > 0 && cred->CredentialBlob)
        out = QString::fromUtf8(reinterpret_cast<const char*>(cred->CredentialBlob), static_cast<qsizetype>(cred->CredentialBlobSize));
    if (cred->CredentialBlob && cred->CredentialBlobSize) SecureZeroMemory(cred->CredentialBlob, cred->CredentialBlobSize);
    CredFree(cred);
    return out;
}

Result<bool> WindowsCredentialStore::write(const QString& target, const QString& secret) {
    auto v = validateApiKey(secret);
    if (!v) return Result<bool>::fail(v.error().code, v.error().message);
    QByteArray blob = v.value().toUtf8();
    const QString user = QStringLiteral("MidiGenesis");
    CREDENTIALW c{};
    c.Type = CRED_TYPE_GENERIC;
    c.TargetName = const_cast<LPWSTR>(reinterpret_cast<LPCWSTR>(target.utf16()));
    c.CredentialBlobSize = static_cast<DWORD>(blob.size());
    c.CredentialBlob = reinterpret_cast<LPBYTE>(blob.data());
    c.Persist = CRED_PERSIST_LOCAL_MACHINE;
    c.UserName = const_cast<LPWSTR>(reinterpret_cast<LPCWSTR>(user.utf16()));
    const BOOL ok = CredWriteW(&c, 0);
    const DWORD err = ok ? 0 : GetLastError();
    SecureZeroMemory(blob.data(), static_cast<SIZE_T>(blob.size()));
    if (!ok) return Result<bool>::fail("cred.write_failed", "the Windows Credential Manager refused to store the key (error " + std::to_string(err) + ")");
    return true;
}

Result<bool> WindowsCredentialStore::remove(const QString& target) {
    if (CredDeleteW(reinterpret_cast<LPCWSTR>(target.utf16()), CRED_TYPE_GENERIC, 0)) return true;
    const DWORD err = GetLastError();
    if (err == ERROR_NOT_FOUND) return false;
    return Result<bool>::fail("cred.delete_failed", "the Windows Credential Manager could not delete the key (error " + std::to_string(err) + ")");
}
#else
std::optional<QString> WindowsCredentialStore::read(const QString&) const { return std::nullopt; }
Result<bool> WindowsCredentialStore::write(const QString&, const QString&) { return Result<bool>::fail("cred.unsupported", "secure credential storage is only available on Windows"); }
Result<bool> WindowsCredentialStore::remove(const QString&) { return false; }
#endif

// MG-989: the one place that picks the platform's credential store.
std::shared_ptr<CredentialStore> makePlatformCredentialStore() {
#ifdef _WIN32
    return std::make_shared<WindowsCredentialStore>();
#elif defined(__APPLE__)
    return std::make_shared<KeychainCredentialStore>(makeKeychainBackend());
#else
    return std::make_shared<SecretServiceCredentialStore>(makeSecretServiceBackend());
#endif
}

CredentialSource makeCredentialSource(std::shared_ptr<CredentialStore> store, CredentialPolicy policy, CredentialOrigin* origin) {
    if (origin) *origin = CredentialOrigin::None;
    // Resolve the origin eagerly for status text; the key itself is fetched lazily on every use.
    auto fetch = [store, policy](CredentialOrigin* o) -> std::optional<QString> {
        if (policy.allowDevEnvironmentOverride && qEnvironmentVariableIsSet(kDevKeyEnvironmentVariable)) {
            auto v = validateApiKey(qEnvironmentVariable(kDevKeyEnvironmentVariable));
            if (v) { mg::ai::registerSessionSecret(v.value().toStdString()); if (o) *o = CredentialOrigin::DevEnvironment; return v.value(); }
        }
        if (store) {
            if (auto k = store->read(policy.target)) {
                auto v = validateApiKey(*k);
                if (v) { mg::ai::registerSessionSecret(v.value().toStdString()); if (o) *o = CredentialOrigin::CredentialManager; return v.value(); }
            }
        }
        if (o) *o = CredentialOrigin::None;
        return std::nullopt;
    };
    if (origin) (void)fetch(origin);
    return [fetch] { return fetch(nullptr); };
}

QString redactSecrets(const QString& text, const QStringList& secrets) {
    QString out = text;
    for (const auto& s : secrets)
        if (s.trimmed().size() >= 4) out.replace(s.trimmed(), kRedactionMarker);
    // Key-file amendment: every key loaded in this process (key-file accounts, the credential store) is masked too.
    for (const auto& s : mg::ai::sessionSecrets()) out.replace(QString::fromStdString(s), kRedactionMarker);
    static const QRegularExpression keyLike(QStringLiteral(R"(sk-ant-[A-Za-z0-9_\-]{4,})"));
    static const QRegularExpression bearer(QStringLiteral(R"((?i)(bearer\s+)[^\s"',;]+)"));
    static const QRegularExpression apiKeyHeader(QStringLiteral(R"((?i)(x-api-key\s*[:=]\s*)[^\s"',;]+)"));
    out.replace(keyLike, kRedactionMarker);
    out.replace(bearer, QStringLiteral("\\1") + kRedactionMarker);
    out.replace(apiKeyHeader, QStringLiteral("\\1") + kRedactionMarker);
    return out;
}

}  // namespace mg::qt
