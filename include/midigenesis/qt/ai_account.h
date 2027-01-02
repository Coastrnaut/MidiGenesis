#pragma once
// AI key and account management (MG-591). Contract: specs/591-mg-591-key-and-account-management/contracts/ai-account.md.
// One service behind the AI settings page: replace, test and remove the Claude API key (Windows Credential Manager,
// MG-169), the local connection (endpoint, model, context; MG-178/MG-589) and its optional token, and the privacy
// summary generated from the actual payload policy (mg::ai::describeWhatIsSent). Removing the key deletes the credential
// entry and verifies it is gone. The key is never returned, shown, logged or written anywhere but the credential store;
// every message passes redactSecrets() with the key. No network: testing a key goes through an injected KeyTester
// (MG-587 seam, run off the window's thread by the caller).
#include <QSettings>
#include <QString>
#include <functional>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/ai/privacy_summary.h"
#include "midigenesis/core/result.h"
#include "midigenesis/qt/credentials.h"
#include "midigenesis/qt/providersettings.h"

namespace mg::qt {

struct KeyTestResult {
    bool ok = false;
    QString code;     // e.g. key.valid, key.invalid, key.unreachable, key.missing, key.no_tester
    QString message;  // redacted, one sentence
    int httpStatus = 0;  // the provider's HTTP status when it is known; 0 = unknown, or nothing was sent (MG-1367)
};
// MG-587 seam: checks a key against the provider (e.g. the models list). Must not store or log the key.
using KeyTester = std::function<KeyTestResult(const QString& key)>;

// MG-4613: what a save of the local connection did with its token.
struct LocalConnectionSave {
    ProviderSettings settings;
    bool tokenStored = false;     // a token was given and written
    QString tokenRemovedFor;      // the old server's target when the address moved to another server and its token went
    QString tokenLeftFor;         // the server's target when an old token of it could not be deleted
    std::string tokenRefusal;     // cred.token_invalid | cred.token_needs_tls | a store code: the typed token was not stored
    bool oldConnectionKept = false;  // with a tokenRefusal at another address: `settings` are the old ones, nothing was changed
};

// MG-1367 AC-3: what is kept of one key check. Never the key, and never the message.
struct KeyCheckEntry {
    QString utc;           // ISO 8601, milliseconds
    QString providerKind;  // "claude"
    QString code;          // the KeyTestResult code
    int httpStatus = 0;
    bool saved = false;    // true: also written by the audit store given to setKeyCheckAudit
};
inline constexpr std::size_t kMaxKeyCheckEntries = 100;  // the newest are kept

class AuditStore;

enum class KeyState { None, Stored, Invalid, Unreadable, SessionOnly, NotConfirmed };  // Invalid: something is stored but fails the shape check
// Unreadable (MG-4855): the store could not say whether a key is stored.
// MG-1302: SessionOnly: a key is kept until the studio closes. NotConfirmed: after such a key a stored one waits for the person's yes.
QString keyStateText(KeyState s);  // never the key

// MG-4824: StillStored also when the store could not say whether a token is left (a locked store, a failed delete).
enum class TokenRemoval { None, Deleted, StillStored };

class AiAccountService {
public:
    AiAccountService(std::shared_ptr<CredentialStore> store, QString target = QString::fromLatin1(kClaudeCredentialTarget));

    KeyState keyState() const;
    QString backendName() const;
    // writeClaudeKey (MG-4060): the full shape check first, then the credential store; the old key stays on a refusal.
    // The key is registered as a session secret so every later redaction removes it. Errors: cred.*.
    Result<bool> replaceKey(const QString& key);
    bool forgetSessionKey();          // MG-1302: true when a session-only key was held; a stored key stays as it is
    Result<bool> confirmStoredKey();  // MG-1302: the person says that the stored key may be used
    // Reads the stored key and hands it to `tester`; key.missing without a key, key.no_tester without a tester.
    // Every call leaves one KeyCheckEntry, also when nothing was sent (MG-1367).
    KeyTestResult testKey(const KeyTester& tester) const;
    // The key checks of this service, oldest first; kept in memory. Safe to call from another thread than testKey.
    std::vector<KeyCheckEntry> keyCheckEntries() const;
    // Also saves each later entry as a session audit of its own ("key-check-<time>") in `store`. With retention 0 the
    // store writes nothing and the entry says saved = false. Without a store (the default) nothing is written.
    void setKeyCheckAudit(std::shared_ptr<AuditStore> store, bool encrypt);
    // Deletes the credential entry and reads it back. Ok(true): deleted; Ok(false): nothing was stored.
    // Error cred.remove_failed: the entry is still readable after the delete.
    Result<bool> removeKey();

    // Local connection: removes the local provider choice (provider -> offline when it was local), the endpoint, model and
    // context, and deletes the endpoint's optional token under each of its names (compatibleTokenTargets). Returns the new settings.
    // MG-4824: with StillStored only the provider choice is removed. The address stays, because the token is found by it, so
    // that a second removal can delete it.
    ProviderSettings removeLocalConnection(ProviderSettings s, TokenRemoval* token = nullptr);
    // Endpoint must be loopback (validateLoopbackUrl) and the model id valid; context 0 or > output limit.
    // Errors: local.endpoint, model.*, local.context, local.timeout.
    Result<ProviderSettings> updateLocalConnection(ProviderSettings s, const QString& endpoint, const QString& model, int contextTokens) const;
    // MG-4613: the same, with the server's token. A non-empty token is stored first, through writeCompatibleToken; an empty
    // or absent one keeps the stored token. Only then an old token is deleted: the old server's when the address moved to
    // another server (localhost, 127.0.0.1 and [::1] on one port are one server), and after a new one was stored the same
    // server's under another spelling. A token that
    // cannot be stored (tokenRefusal) deletes nothing: at the same address the other fields are saved, at another one the
    // old connection stays whole (oldConnectionKept).
    // Errors as above (the address is checked before the token is looked at; nothing is stored then).
    Result<LocalConnectionSave> updateLocalConnection(ProviderSettings s, const QString& endpoint, const QString& model, int contextTokens,
                                                      std::optional<QString> token);
    // MG-4613: whether a token is stored for the saved local address (never the token).
    bool hasLocalToken(const ProviderSettings& s) const;

    const QString& target() const { return target_; }

private:
    TokenRemoval removeTokens(const QStringList& targets);
    KeyTestResult checkStoredKey(const KeyTester& tester) const;
    void recordKeyCheck(const KeyTestResult& result) const;

    std::shared_ptr<CredentialStore> store_;
    QString target_;
    mutable std::mutex checksMutex_;  // guards the three below: the window tests a key on a worker thread
    mutable std::vector<KeyCheckEntry> checks_;
    std::shared_ptr<AuditStore> checkAudit_;
    bool encryptCheckAudit_ = true;
};

// The summary input for the provider selected in `s` under `policy` (destination host:port only, never a key).
mg::ai::PrivacySummaryInput privacyInputFor(const ProviderSettings& s, const mg::ai::PrivacyPolicy& policy, bool transcriptsStored = false);

}  // namespace mg::qt
