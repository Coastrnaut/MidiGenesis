#pragma once
// MG-871: the secret half of the multi-key Claude key ring. One Windows generic credential per key label under
// kKeyRingCredentialPrefix (the MG-169 secure credential store, never the workspace, settings, logs or the ledger).
// The Qt-free policy (mg::ai::KeyRingSession) reaches it through mg::ai::KeyVault. Tests pass an isolated prefix
// ("MidiGenesis/test/<uuid>/ring/") and fake keys only.
#include <QString>
#include <functional>
#include <memory>
#include <optional>

#include "midigenesis/ai/key_ring.h"
#include "midigenesis/qt/claude.h"
#include "midigenesis/qt/credentials.h"

namespace mg::qt {

inline constexpr const char* kKeyRingCredentialPrefix = "MidiGenesis/claude-api-key/ring/";

class CredentialKeyVault : public mg::ai::KeyVault {
public:
    explicit CredentialKeyVault(std::shared_ptr<CredentialStore> store, QString prefix = QString::fromLatin1(kKeyRingCredentialPrefix));
    // Validates the label (keyring.bad_label) and the key shape (cred.* codes) first; messages never hold key text.
    mg::Status put(const std::string& label, const std::string& secret) override;
    mg::Result<bool> remove(const std::string& label) override;
    bool has(const std::string& label) const override;
    mg::Result<bool> stored(const std::string& label) const override;  // MG-4683
    bool holdsSecret(const std::string& label, const std::string& secret) const override;  // chore C34
    std::optional<bool> holdsMarked(const std::string& label, const std::string& mark) const override;  // MG-4683
    // The stored key of a label (validated shape) or nothing. Registered as a session secret for redaction.
    std::optional<QString> read(const std::string& label) const;
    QString targetFor(const std::string& label) const { return prefix_ + QString::fromStdString(label); }

private:
    std::shared_ptr<CredentialStore> store_;
    QString prefix_;
};

// Credential source for the Claude adapter under a key ring: reads the session's active label on every send. A key that is not
// the one the entry was made for (MG-4882) is never handed out.
CredentialSource makeKeyRingCredentialSource(std::shared_ptr<CredentialKeyVault> vault, std::shared_ptr<mg::ai::KeyRingSession> session);

// MG-1329: the key of a connect. With a key-ring label in the settings the source reads that label from the vault on every
// send and `oldRoute` (key file, Credential Manager) is never called; without one it is what `oldRoute` returns. Codes:
// connect.ring_label_invalid and connect.ring_key_missing (mg::ai::connectKeyPlan), before any request.
mg::Result<CredentialSource> connectCredentialSource(const QString& keyRingLabel, std::shared_ptr<CredentialKeyVault> vault,
                                                     const std::function<CredentialSource()>& oldRoute);

// <AppLocalData>/keyring-ledger.json: outside every workspace and portable archive. Empty with MG_NO_LIVE_CALLS=1 (MG-4741):
// a window in a test shows an empty ring and saves nothing.
QString defaultKeyRingLedgerPath();

}  // namespace mg::qt
