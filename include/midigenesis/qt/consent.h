#pragma once
// Network consent (MG-171). A provider that declares requiresConsent (remote Claude, approved compatible
// HTTPS hosts) is never contacted before the user affirmatively opted in for that exact destination, provider
// and model, either for this session or persistently. Revoking consent cancels the request in flight and every
// queued request. Consent records hold no secrets and no prompt text.
#include <QString>
#include <QStringList>
#include <atomic>
#include <cstdint>
#include <deque>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <vector>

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

// MG-4353: what a withdrawal in this window did. `notStored`: it could not be stored, so it holds in this program only (the
// reason names a file, never a full path). `leftover`: the withdrawal is stored, but this file kept an old entry, which an
// older version of the program could still read. `hadConsent`: there was a consent that it took back, or an earlier withdrawal
// that could not be stored. `stopped`: a request that was with the provider was cancelled.
struct WithdrawalResult {
    std::optional<mg::Error> notStored;
    QString leftover;
    bool hadConsent = false;
    bool stopped = false;
};

// MG-896: a facade over the one per-user consent store shared with the studio CLI (midigenesis/workspace/consent_store.h).
// Session grants stay in this object's memory; persistent grants live in the shared store (consent-store.json beside an
// explicit settings file, else MIDIGENESIS_CONSENT_STORE, else the per-user default). The legacy settings keys consent/...
// of older builds are imported once on construction (an import marker keeps a revoked grant revoked) and are removed
// on revoke. A damaged or busy store is not consent (fail closed).
// MG-4365: a consent, also one for this session, counts only while no later withdrawal covers it; the record of withdrawals
// is read at every check, so an open window obeys a withdrawal that another program made.
class ConsentStore {
public:
    explicit ConsentStore(QString settingsFile = {});  // empty: per-user default settings
    ConsentScope grantFor(const ConsentRequest& r) const;
    bool savedGrantCounts(const ConsentRequest& r) const;  // MG-4855: also below a grant for this session, which grantFor names first
    // Session: memory only; Persistent: the shared store. `yes` (MG-5303): when the person said it, if that was earlier; a
    // withdrawal since then stays the later word, and the grant does not count.
    void grant(const ConsentRequest& r, ConsentScope scope, const std::optional<mg::ws::YesMoment>& yes = std::nullopt);
    mg::Result<mg::ws::YesMoment> yesNow() const { return shared_->withdrawals().yesNow(); }  // error: the record can't be read
    mg::ws::ConsentStanding standingSince(const ConsentRequest& r, const mg::ws::YesMoment& yes) const;  // whether that yes still counts
    // Stores the withdrawal, tells the listeners at once, then removes the persistent grants (that can wait for a program that
    // has the shared store in use).
    WithdrawalResult revoke(const ConsentRequest& r);
    WithdrawalResult revokeAll();
    // The undo of this window's last grant() for `r` (connecting failed half-way): no withdrawal by the person, so no entry in the
    // record. It takes only this grant away, also when its saving was reported as failed, puts the grant for this session
    // back that it replaced, and notifies the listeners as revoke does, unless that earlier grant counts again.
    // lastError(): this grant may still be stored.
    void undoGrant(const ConsentRequest& r);
    // A check of its own for a job that outlives this object: true while the consent that counts now was not taken back.
    ConsentCheck standaloneCheck(const ConsentRequest& r) const;
    // Why no consent counts at all: the record of withdrawals can't be read. nullopt: it can.
    std::optional<mg::Error> withdrawalsProblem() const;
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
    // Listeners run on the thread that revokes. `key` (optional): the consent this listener is about; Revoke all then names
    // it also when no stored consent does. An empty key: every consent (Revoke all while the shared store can't be read, so
    // which ones it holds is not known).
    int addRevocationListener(std::function<void(const QString& key)> fn, const QString& key = {});
    // MG-4353: called once, after every other listener has heard of a withdrawal. Here a listener may let go of providers
    // that listen themselves.
    int addWithdrawalOverListener(std::function<void()> fn);
    void removeRevocationListener(int id);  // either kind; a removed listener is not called any more
    // MG-4353: a listener says that it has cancelled a request that was with a provider (WithdrawalResult::stopped).
    void noteStoppedRequest() { stoppedRequest_ = true; }

private:
    QString lastRecipient_;  // MG-1291: consentKey, "" before the first request of this window
    QString settingsFile_;
    std::shared_ptr<mg::ws::ConsentStoreFile> shared_;
    QString lastError_;
    struct SessionGrant {
        bool rights = false;     // MG-2530: carries the rights confirmation
        std::int64_t after = 0;  // MG-4365: the last withdrawal known when it was given
    };
    mutable std::mutex sessionMutex_;  // the checks run in the threads of the jobs
    std::map<QString, SessionGrant> session_;
    struct LastGrant {  // MG-4855: what undoGrant takes back
        std::optional<SessionGrant> replaced;
        std::string recordedAt;    // of a persistent grant
        bool mayBeStored = false;  // false also when its saving failed and the store was seen without it
    };
    std::map<QString, LastGrant> lastGrants_;
    mg::Result<bool> isStored(const ConsentRequest& r, const std::string& recordedAt) const;  // this grant is in the shared store
    struct Listener {
        std::function<void(const QString&)> revoked;
        std::function<void()> over;
        QString key;
    };
    std::recursive_mutex listenersMutex_;  // held during a call: a listener is never gone while it runs
    std::map<int, Listener> listeners_;
    int nextListener_ = 1;
    bool stoppedRequest_ = false;  // of the withdrawal that is being told to the listeners
    std::vector<int> listenerIds() const;  // under listenersMutex_
    void tellRevoked(std::vector<QString> keys);  // the revocation listeners, each key once
    void tellOver();                              // the withdrawal is over
    void importLegacy();
    std::optional<SessionGrant> sessionGrant(const QString& key) const;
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
    bool sharesTrackNames() const override { return inner_.sharesTrackNames(); }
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
    std::atomic<bool> revoked_{false};  // written where the person revokes, read where the request runs
    std::atomic<int> running_{0};       // requests that are with the provider now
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
