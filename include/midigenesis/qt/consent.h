#pragma once
// Network consent (MG-171). A provider that declares requiresConsent (remote Claude, approved compatible
// HTTPS hosts) is never contacted before the user affirmatively opted in for that exact destination, provider
// and model, either for this session or persistently. Revoking consent cancels the request in flight and every
// queued request. Consent records hold no secrets and no prompt text.
#include <QString>
#include <QStringList>
#include <deque>
#include <functional>
#include <map>
#include <memory>
#include <mutex>

#include "midigenesis/ai/provider.h"
#include "midigenesis/workspace/consent_store.h"
#include "midigenesis/qt/netpolicy.h"

namespace mg::qt {

enum class ConsentScope { None, Session, Persistent };

struct ConsentRequest {
    QString providerName;       // e.g. "claude@api.anthropic.com"
    QString destination;        // scheme://host:port shown to the user
    QStringList dataCategories; // what leaves the machine
    QString model;
    int maxOutputTokensPerRequest = 0;
    int maxRequestsPerSession = 0;  // 0 = no limit
    QString costNote;           // e.g. "Billed by the provider per token to your account; estimate unknown"
    QString localServerLogNote; // local server only: LM Studio may keep its own prompt log (not part of the consent key)
    int textVersion = mg::ws::kConsentTextVersion;  // MG-1196: a persistent grant given under an older text is asked for again
    // MG-2530: "" = the person's own material; else the song's import source (smf-import, song-text-import). A grant
    // covers imported material only when it records the person's rights confirmation (mg::ws::kConsentRightsStatement).
    // Neither field is part of the consent key.
    QString importedOrigin;
    // MG-2528: which parts requests have and which tools they may offer (names, never content), one line each; shown in
    // the dialog, not part of the consent key. consentRequestFor fills what any request under the grant can hold; a job
    // that is known when it asks puts its own line first.
    QStringList outboundFields;
    bool rightsConfirmed = false;  // the person confirmed they may send the imported material (recorded with the grant)
    // MG-2334: the server is another computer on the local network, and (http) the request is not encrypted. Shown in the
    // text; not part of the consent key.
    bool otherComputer = false;
    bool unencrypted = false;
    std::string requestsPlace;  // MG-4735: the page that set maxRequestsPerSession, when it is not the Models panel; only for the refusal
};

// The categories MidiGenesis sends to a model provider (never audio, files, keys or personal data).
QStringList defaultDataCategories();
// MG-1196: the same for a server on this computer, plus the whole plan that `studio critique s5a` sends there.
QStringList localServerDataCategories();
// Stable key: provider|destination|model (consent is per destination and model).
QString consentKey(const ConsentRequest& r);
// Human-readable summary used by the consent dialog and logs (no secrets).
QString describeConsentRequest(const ConsentRequest& r);

// MG-896: a facade over the one per-user consent store shared with the studio CLI (midigenesis/workspace/consent_store.h).
// Session grants stay in this object's memory; persistent grants live in the shared store (consent-store.json beside an
// explicit settings file, else MIDIGENESIS_CONSENT_STORE, else the per-user default). The legacy settings keys consent/...
// of older builds are imported once on construction (an import marker keeps a revoked grant revoked) and are removed
// on revoke. A damaged or busy store is not consent (fail closed).
class ConsentStore {
public:
    explicit ConsentStore(QString settingsFile = {});  // empty: per-user default settings
    ConsentScope grantFor(const ConsentRequest& r) const;
    void grant(const ConsentRequest& r, ConsentScope scope);  // Session: memory only; Persistent: the shared store
    void revoke(const ConsentRequest& r);                      // removes session and persistent grants, notifies listeners
    void revokeAll();
    // MG-1291: the recipient (provider, destination, model) this window used or confirmed last; in memory only. isSwitch is
    // true when `r` is another one: it is shown to the person before anything goes there, also when a grant exists.
    bool isSwitch(const ConsentRequest& r) const { return !lastRecipient_.isEmpty() && lastRecipient_ != consentKey(r); }
    void noteRecipient(const ConsentRequest& r) { lastRecipient_ = consentKey(r); }
    // The song grant (scope mock|replay) that the studio CLI recorded for this song: the same entry point the CLI reads.
    // MG-4218: `songFolder` is the song's folder (its place) and is required: an empty folder gives no grant
    // (lastError ws.consent.place_required), so a copy can never pass for lack of a folder.
    bool songGrant(mg::ws::WorkspaceService& song, const QString& scope, const QString& songFolder);
    // The same for a song held in memory only (no folder on disk; tests and in-memory hosts). Never for a song opened from
    // a folder: such a song has a place, and songGrant must be given it.
    bool songGrantInMemory(mg::ws::WorkspaceService& song, const QString& scope);
    // MG-1290: the person's answer to the rights question about this song's imported material (`origin`), kept in the
    // shared store apart from every grant. nullopt = not answered. A failed write or read is in lastError.
    mg::Status recordRightsAnswer(mg::ws::WorkspaceService& song, const std::string& origin, bool yes);
    std::optional<bool> rightsAnswer(mg::ws::WorkspaceService& song, const std::string& origin);
    QString storePath() const;
    // The last store error ("" when none): a failed persistent write leaves no grant.
    QString lastError() const { return lastError_; }
    int addRevocationListener(std::function<void(const QString& key)> fn);
    void removeRevocationListener(int id);

private:
    QString lastRecipient_;  // MG-1291: consentKey, "" before the first request of this window
    QString settingsFile_;
    std::unique_ptr<mg::ws::ConsentStoreFile> shared_;
    QString lastError_;
    std::map<QString, ConsentScope> session_;
    std::map<QString, bool> sessionRights_;  // MG-2530: the session grant carries the rights confirmation
    std::map<int, std::function<void(const QString&)>> listeners_;
    int nextListener_ = 1;
    void notify(const QString& key);
    void importLegacy();
};

// The consent check to put into ClaudeConfig::consent / LlmEndpointConfig::consent: true only while a session or
// persistent grant exists for this exact request. The store must outlive the provider.
ConsentCheck consentCheckFor(ConsentStore& store, ConsentRequest request);

// Decorator: refuses with consent_required unless a grant exists (only for providers whose capabilities say
// requiresConsent); enforces the consented output-token and per-session request limits; on revocation cancels
// the inner provider. A provider instance that was cancelled by a revocation must be recreated after a new grant.
class ConsentGatedProvider : public mg::ai::ModelProvider {
public:
    // MG-486: alwaysRequire makes the gate check even when the inner capabilities do not say requiresConsent (the
    // factory sets it when the consent policy requires consent, so a substituted adapter cannot weaken the rule).
    ConsentGatedProvider(mg::ai::ModelProvider& inner, ConsentStore& store, ConsentRequest request, bool alwaysRequire = false);
    ~ConsentGatedProvider() override;
    std::string name() const override { return inner_.name(); }
    bool isMock() const override { return inner_.isMock(); }
    mg::ai::ProviderCapabilities capabilities() const override {
        auto c = inner_.capabilities();
        c.requiresConsent = c.requiresConsent || alwaysRequire_;
        return c;
    }
    mg::ai::StructuredResponse send(const mg::ai::StructuredRequest& req) override;
    void cancel() override { inner_.cancel(); }
    void resetCancel() override { inner_.resetCancel(); }  // MG-832
    std::int64_t waitBeforeSendMs() const override { return inner_.waitBeforeSendMs(); }  // MG-4822
    std::int64_t pauseBeforeNextMs() const override { return inner_.pauseBeforeNextMs(); }
    bool revoked() const { return revoked_; }
    int requestsSent() const { return sent_; }
    const ConsentRequest& request() const { return request_; }

private:
    mg::ai::ModelProvider& inner_;
    ConsentStore& store_;
    ConsentRequest request_;
    int listener_ = 0;
    bool alwaysRequire_ = false;
    bool revoked_ = false;
    std::atomic<int> sent_{0};
};

// Sequential queue of provider requests. Each request re-checks consent just before it starts; a revocation
// cancels the request in flight and completes every queued request with consent_required ("consent revoked").
class ProviderWorkQueue {
public:
    explicit ProviderWorkQueue(ConsentGatedProvider& provider);
    using Done = std::function<void(const mg::ai::StructuredResponse&)>;
    void enqueue(mg::ai::StructuredRequest req, Done done);
    int pending() const { return static_cast<int>(queue_.size()); }
    void runAll();  // processes the queue on the calling thread

private:
    ConsentGatedProvider& provider_;
    std::deque<std::pair<mg::ai::StructuredRequest, Done>> queue_;
};

}  // namespace mg::qt
