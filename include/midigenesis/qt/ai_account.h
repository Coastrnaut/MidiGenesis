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
#include <optional>

#include "midigenesis/ai/privacy_summary.h"
#include "midigenesis/core/result.h"
#include "midigenesis/qt/credentials.h"
#include "midigenesis/qt/providersettings.h"

namespace mg::qt {

struct KeyTestResult {
    bool ok = false;
    QString code;     // e.g. key.valid, key.invalid, key.unreachable, key.missing, key.no_tester
    QString message;  // redacted, one sentence
};
// MG-587 seam: checks a key against the provider (e.g. the models list). Must not store or log the key.
using KeyTester = std::function<KeyTestResult(const QString& key)>;

enum class KeyState { None, Stored, Invalid, Unreadable };  // Invalid: something is stored but fails the shape check
// Unreadable (MG-4855): the store could not say whether a key is stored.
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
    // Reads the stored key and hands it to `tester`; key.missing without a key, key.no_tester without a tester.
    KeyTestResult testKey(const KeyTester& tester) const;
    // Deletes the credential entry and reads it back. Ok(true): deleted; Ok(false): nothing was stored.
    // Error cred.remove_failed: the entry is still readable after the delete.
    Result<bool> removeKey();

    // Local connection: removes the local provider choice (provider -> offline when it was local), the endpoint, model and
    // context, and deletes the endpoint's optional token (compatibleTokenTarget). Returns the new settings.
    // MG-4824: with StillStored only the provider choice is removed. The address stays, because the token is found by it, so
    // that a second removal can delete it.
    ProviderSettings removeLocalConnection(ProviderSettings s, TokenRemoval* token = nullptr);
    // Endpoint must be loopback (validateLoopbackUrl) and the model id valid; context 0 or > output limit.
    // Errors: local.endpoint, model.*, local.context, local.timeout.
    Result<ProviderSettings> updateLocalConnection(ProviderSettings s, const QString& endpoint, const QString& model, int contextTokens) const;

    const QString& target() const { return target_; }

private:
    std::shared_ptr<CredentialStore> store_;
    QString target_;
};

// The summary input for the provider selected in `s` under `policy` (destination host:port only, never a key).
mg::ai::PrivacySummaryInput privacyInputFor(const ProviderSettings& s, const mg::ai::PrivacyPolicy& policy, bool transcriptsStored = false);

}  // namespace mg::qt
