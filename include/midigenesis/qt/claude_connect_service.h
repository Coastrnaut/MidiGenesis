#pragma once
// One-step Claude connect, service layer (MG-587). Implements the two ports of mg::ai::ClaudeConnector:
//  - HttpClaudeModelsPort: one page of GET <base>/v1/models?limit=1000[&after_id=...] through the single guarded transport
//    (MG-139/170 policy first, TLS 1.2+ with peer verification, no redirects, 1 MiB and 30 s bounds, cancellable) with the
//    pinned anthropic-version and a bearer authorization header that is cleared right after the call. The request uses a
//    request-scoped network setting that admits only the official Claude origin (loopback only for protocol tests). A
//    transport function can be injected; tests pass a scripted MOCK transport and the port then reports isMock().
//  - StudioConnectCommitPort: the key only into the Windows Credential Manager (MG-169 CredentialStore), a persistent
//    consent grant (MG-171) for the official destination and the selected model, the provider settings (provider claude,
//    model, official endpoint), the network allowlist (approved-remote + the official origin, nothing removed) and the
//    provider profile registry (MG-483), with the parameters derived from the model (MG-588). Every step is snapshotted
//    first; rollback() restores the previous key, consent and settings exactly, or names what it could not restore. No secret is ever written to settings,
//    consent records, profiles or logs.
#include <QString>
#include <QStringList>
#include <QVariant>
#include <atomic>
#include <functional>
#include <map>
#include <memory>
#include <optional>

#include "midigenesis/ai/claude_connect.h"
#include "midigenesis/qt/claude.h"
#include "midigenesis/qt/consent.h"
#include "midigenesis/qt/credentials.h"
#include "midigenesis/qt/llm.h"
#include "midigenesis/qt/netpolicy.h"

class QSettings;

namespace mg::qt {

inline constexpr int kConnectModelsTimeoutMs = 30000;
inline constexpr qint64 kConnectModelsMaxBytes = 1024 * 1024;

using ModelsTransport = std::function<GuardedHttpResult(const GuardedHttpRequest&, const std::atomic<bool>&)>;

struct ClaudeModelsHttpConfig {
    QString baseUrl = kAnthropicApiBase;
    QString apiVersion = kAnthropicApiVersion;
    int timeoutMs = kConnectModelsTimeoutMs;
    HostResolver resolver;        // empty -> system resolver (only for names the policy admitted)
    ModelsTransport transport;    // empty -> guardedPostJson (the real guarded transport)
    bool transportIsMock = false; // set by tests that inject a scripted transport
    // MG-4227: Offline stops the check before or while it runs. Empty: offlineStopsSource over the per-user settings for
    // the official origin; a loopback base URL (protocol tests) gets none.
    NetworkSettingsSource liveNetwork;
};

// The request-scoped policy for the connect check: approved-remote with exactly the official Claude origin
// (api.anthropic.com:443) when baseUrl is the official origin; local-only for a loopback base URL (protocol tests);
// otherwise approved-remote with an empty allowlist, so the policy refuses (only the official origin is ever admitted).
NetworkSettings connectCheckNetwork(const QString& baseUrl);

class HttpClaudeModelsPort : public mg::ai::ClaudeModelsPort {
public:
    explicit HttpClaudeModelsPort(ClaudeModelsHttpConfig cfg = {});
    mg::ai::ModelsPageResponse fetchPage(const std::string& key, const std::string& afterId, const std::atomic<bool>& cancel) override;
    bool isMock() const override;
    const ClaudeModelsHttpConfig& config() const { return cfg_; }

private:
    ClaudeModelsHttpConfig cfg_;
};

class StudioConnectCommitPort : public mg::ai::ClaudeConnectCommitPort {
public:
    // settingsFile empty -> the per-user default QSettings (as the studio uses); otherwise an INI file (tests).
    StudioConnectCommitPort(std::shared_ptr<CredentialStore> store, std::shared_ptr<ConsentStore> consent, QString settingsFile = {},
                            QString credentialTarget = kClaudeCredentialTarget);
    ~StudioConnectCommitPort() override;
    Status storeKey(const std::string& key) override;
    Status recordConsent(const mg::ai::ListedClaudeModel& model) override;
    Status applyProfile(const mg::ai::ListedClaudeModel& model) override;
    Status rollback() override;  // MG-4855: names what could not be put back
    std::vector<std::string> notices() const override;
    // MG-2576: applyProfile writes this list with the settings (providers/claude/keptModelList) for the reopen check.
    void keepModelList(const std::vector<mg::ai::ListedClaudeModel>& models) override;
    void noteYes() override;                                              // MG-5303
    Status yesStands(const mg::ai::ListedClaudeModel& model) override;
    // MG-1302: beginSessionOnly writes the record "for this session only" before the permission and the settings, so that a stop in
    // between never lets a stored key be used without a yes. keepForSession puts the key into the store's SessionOnlyKey. Without one
    // (command line) both refuse.
    bool keyStoreRefused() const override { return keyStoreRefused_ && store_ && store_->sessionKey(); }
    Status beginSessionOnly() override;
    Status keepForSession(const std::string& key) override;
    Status storedKeyEntered() override;
    std::string pinnedModel() const override;  // providers/claude/pinnedModel of the settings file (empty = newest Opus)
    QString settingsFile() const { return settingsFile_; }
    // MG-588: notices from the last applyProfile (saved overrides that did not fit the new model and were reset).
    QStringList lastNotices() const { return lastNotices_; }

private:
    std::unique_ptr<QSettings> open() const;
    Status beginAttempt();        // forgets the snapshot of the previous attempt; the settings are kept by keepSettings
    void keepSettings();
    ConsentRequest requestFor(const mg::ai::ListedClaudeModel& model) const;
    std::shared_ptr<CredentialStore> store_;
    std::shared_ptr<ConsentStore> consent_;
    QString settingsFile_;
    QString target_;
    std::optional<Result<mg::ws::YesMoment>> yes_;  // MG-5303: the last press; none: the moment of the saving counts
    // Snapshot of the current attempt (taken by storeKey).
    bool snapshotTaken_ = false;
    std::optional<QString> previousKey_;
    bool keyStoreRefused_ = false;  // MG-1302: the last storeKey failed at the key store
    bool keyWritten_ = false;  // this attempt asked the store to take its key
    bool keyTaken_ = false;    // and the store said that it did
    std::string keyMark_;      // MG-4855: ai::makeKeyMark of that key: undoing changes the entry only while it holds this key
    std::optional<ConsentRequest> grantedConsent_;  // a grant this attempt added (revoked on rollback)
    QStringList previousRecord_;                     // MG-4379: usersettings.h, storedRecord
    std::map<QString, QVariant> previousSettings_;   // providers/, network/, providerProfiles/ keys
    bool settingsWritten_ = false;
    bool sessionNoted_ = false;  // MG-1302: this attempt wrote the record "for this session only"
    QStringList lastNotices_;
    std::optional<std::vector<mg::ai::ListedClaudeModel>> keptModels_;  // MG-2576: the list of this connect
};

// The settings keys a connect may change (prefixes); used for the snapshot and by tests.
bool isConnectSettingsKey(const QString& key);

}  // namespace mg::qt
