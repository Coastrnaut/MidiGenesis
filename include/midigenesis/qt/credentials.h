#pragma once
// Secure API credentials (MG-169). Keys live only in the Windows Credential Manager (generic credential,
// per-user, local machine persistence) - never in projects, QSettings, logs, test fixtures or exports. A
// development-only environment override exists but is off unless the caller explicitly enables it. Every
// text that might carry a key (errors, diagnostics, logs) goes through redactSecrets().
#include <QString>
#include <QStringList>
#include <memory>
#include <optional>

#include "midigenesis/core/result.h"
#include "midigenesis/qt/claude.h"

namespace mg::qt {

inline constexpr const char* kClaudeCredentialTarget = "MidiGenesis/claude-api-key";
inline constexpr const char* kDevKeyEnvironmentVariable = "MIDIGENESIS_DEV_ANTHROPIC_API_KEY";
inline constexpr int kMinApiKeyLength = 20;
inline constexpr int kMaxApiKeyLength = 512;

// Shape check only (never a network call): printable ASCII without spaces or control characters, length
// 20..512. Returns an error code: cred.empty, cred.too_short, cred.too_long, cred.bad_chars.
Result<QString> validateApiKey(const QString& key);

class CredentialStore {
public:
    virtual ~CredentialStore() = default;
    virtual std::optional<QString> read(const QString& target) const = 0;
    virtual Result<bool> write(const QString& target, const QString& secret) = 0;  // validates first
    virtual Result<bool> remove(const QString& target) = 0;                       // true if something was deleted
    virtual QString backendName() const = 0;
};

// Windows Credential Manager (CredReadW/CredWriteW/CredDeleteW, CRED_TYPE_GENERIC, CRED_PERSIST_LOCAL_MACHINE).
class WindowsCredentialStore : public CredentialStore {
public:
    std::optional<QString> read(const QString& target) const override;
    Result<bool> write(const QString& target, const QString& secret) override;
    Result<bool> remove(const QString& target) override;
    QString backendName() const override { return "Windows Credential Manager"; }
};

struct CredentialPolicy {
    QString target = kClaudeCredentialTarget;
    bool allowDevEnvironmentOverride = false;  // development only; never enabled by the studio by default
};

// Where the key came from (for UI/status text; never the key itself).
enum class CredentialOrigin { None, CredentialManager, DevEnvironment };

// Builds the CredentialSource used by ClaudeMessagesProvider: the dev environment override (only when
// allowed and well-formed) wins, otherwise the stored credential. Invalid stored values are treated as missing.
CredentialSource makeCredentialSource(std::shared_ptr<CredentialStore> store, CredentialPolicy policy, CredentialOrigin* origin = nullptr);

// Replaces every occurrence of the given secrets and of key-like tokens (sk-ant-..., Bearer <token>,
// x-api-key: <token>) with a fixed marker. Safe to call on any diagnostic text.
QString redactSecrets(const QString& text, const QStringList& secrets = {});
inline constexpr const char* kRedactionMarker = "[REDACTED]";

}  // namespace mg::qt
