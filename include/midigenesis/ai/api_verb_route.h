// MG-3655: the Claude API route for the AI verbs (Create first), beside the MG-3588 Claude Code CLI route.
//
// One route session wraps one model provider (the studio's Claude API chain) and one pinned key. Before each send, in
// this order: the stop state, the busy state, the person's consent for this song (model, cap, key label, text and account), a
// worst-case reservation in an MG-1079 budget journal, and an open (uncertain) call record. Then exactly one provider
// call with one user turn and no tools, the journal settlement and the closing line of the record. A spend refusal
// stops the session; nothing is ever resent, and nothing switches to another key, provider, the CLI or offline.
// Records hold hashes, counts and labels only (no key, no request or reply text). Qt-free, never throws.
#pragma once

#include <atomic>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/ai/budget.h"
#include "midigenesis/ai/keyfile.h"
#include "midigenesis/ai/private_gate.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"

namespace mg::ai::apiroute {

inline constexpr const char* kCallSchema = "mg.studio_api_call/1";
inline constexpr const char* kConsentSchema = "mg.studio_api_consent/1";
inline constexpr const char* kDefaultSheet = "create-v1";  // until MG-3654 builds the versioned prompt sheet
inline constexpr const char* kPot = "create";

// MG-4337: the only way by which a key reaches the provider of a route. A send puts in the key of the account whose consent it has
// just compared, and takes it out again; at every other time there is none.
class SendKey {
public:
    bool hold(const std::string& key);  // false: another send holds one
    void clear();
    std::optional<std::string> key() const;
    ~SendKey() { clear(); }

private:
    mutable std::mutex m_;
    std::string key_;
};

struct Options {
    std::string model;                  // sent and recorded
    std::string keyLabel;               // the pinned key's label, never the key
    std::int64_t capMicros = 0;         // USD micros; 0: route.api.no_cap
    int maxOutputTokens = 8192;         // the answer limit (part of the worst case)
    PriceTable prices;                  // worst case and charge
    std::filesystem::path folder;       // the `claude-api` data folder
    std::string sheet = kDefaultSheet;  // prompt sheet id
    std::vector<std::string> chainLayers;  // the provider chain's layer names; a `key_ring` layer is refused
    // MG-4365: the shared consent file whose record of withdrawals this route obeys; empty: consent-store.json beside `folder`.
    std::filesystem::path consentStore;
    // MG-4337: the account that would pay now, asked anew for each send (from any thread; an empty key: there is none that can be
    // used). Empty function: a stand-in that needs no key. With an account, `sendKey` feeds the provider.
    std::function<PayingAccount()> account;
    std::shared_ptr<SendKey> sendKey;
};

// MG-4337: the account of one send; nothing: a stand-in without a key.
using Payer = std::optional<PayingAccount>;

// `<route>/<sheet>/<model>`, e.g. api/create-v1/<model id>.
std::string armLabel(const std::string& route, const std::string& sheet, const std::string& model);
// gen.arms_mixed when the records carry more than one arm label (a record without `arm` takes its `route`; an
// `mg.studio_cli*` schema reads as `cli`). Empty or one label: ok.
Status checkArmsNotPooled(const std::vector<Json>& records);

// The 16-hex folder name of a project id (the id itself is not written as a path).
std::string projectKey(const std::string& projectId);

struct Preview {
    std::string model;
    std::string keyLabel;
    std::string armLabel;
    std::int64_t worstMicros = 0;
    std::int64_t capMicros = 0;
    std::string accountName;  // MG-4337: for the question only, never stored; empty: keyLabel stands in its place
};

// The question that asks for the consent of one song. The studio shows exactly this text, and a yes counts only for it (MG-4437).
std::string consentText(const Preview& p, const std::string& song);

// MG-4365: the songs' stored consents below `folder`, for one model or (empty) for all. count: those that count today, or nothing
// when the folder can't be read. remove: tidies them away after a withdrawal; the first failure's reason, which names no path.
std::optional<int> countConsents(const std::filesystem::path& folder, const std::filesystem::path& consentStore, const std::string& model = {});
Status removeConsents(const std::filesystem::path& folder, const std::string& model = {});

struct SendOutcome {
    bool ok = false;
    bool cancelled = false;
    // MG-4260: also text that came with a failure or before a cancel: shown, never applied. The route never stores it.
    std::string reply;
    std::string outcome;      // ok | failed | cancelled | spend_refused | refused (nothing sent)
    std::string failureCode;  // the route's refusal code or the provider's failure code
    std::string failureText;
    std::string callRecordId;  // api-call-<n>; empty when refused before a record was opened
    TokenUsage usage;
    std::optional<std::int64_t> costMicros;
    bool providerCalled = false;
    // MG-4207, MG-4260: the row of this call in the song's record, when the provider's chain stored one.
    std::optional<std::int64_t> recordedExchange;
};

struct OpenCall {
    std::string id;
    std::int64_t call = 0;
    std::string project;
    std::string model;
    std::string keyLabel;
    std::int64_t at = 0;
};
// Open lines without a closing line under folder/projects/*/calls.jsonl, oldest first. These are uncertain calls; the
// route never resends them.
std::vector<OpenCall> openCalls(const std::filesystem::path& folder);

class ApiVerbRoute {
public:
    // route.api.key_ring (a multi-key ring can roll over), route.api.no_cap, route.api.no_model, route.api.no_provider.
    static Result<std::shared_ptr<ApiVerbRoute>> create(std::shared_ptr<ModelProvider> provider, Options options);

    const Options& options() const { return o_; }
    bool isMock() const { return provider_->isMock(); }
    std::string armLabel() const;

    // MG-4314: the refusal that send() would give for this text before anything else (a text that is too long), or nothing.
    std::optional<ProviderFailure> refusalBeforeSend(const std::string& text) const;

    // route.api.unpriced when the model has no complete price; a text that is too long gives its refusal.
    Result<Preview> preview(const std::string& text) const;

    // Per-song consent: covers a send only when model, cap, key label and the text of the question all match. The amount of the
    // single request and the song's name differ from send to send and are not compared (MG-4437). MG-4365: and no later
    // withdrawal covers it; the record of withdrawals is read at every call.
    // MG-4337: and it was given for this account and key. Without `payer`: for the account that would pay now.
    bool consentCovers(const std::string& projectId) const;
    bool consentCovers(const std::string& projectId, const Payer& payer) const;
    // Errors: ws.consent.withdrawals_unreadable, ws.consent.withdrawal_not_stored (nothing is stored then), io.*.
    Status grantConsent(const std::string& projectId);
    Status grantConsent(const std::string& projectId, const Payer& payer);  // for the account that the question named
    // MG-4337: who would pay now. An error (claude.credential_missing): no key can be read.
    Result<Payer> payerNow() const;
    // route.api.account_changed when another account than `payer` would pay now, or the reason why none can.
    std::optional<ProviderFailure> payerProblem(const Payer& payer) const;

    // One attempt; blocking; may run off the GUI thread. Every refusal sends nothing (providerCalled false).
    // MG-4338: `content` is what the text holds of a song; a private mark refuses it (private.*) before consent, cost and record.
    // MG-4337: `asked`: the account that the person was asked about or that was checked; another one by now sends nothing.
    SendOutcome send(const std::string& projectId, const std::string& text, const SongContent& content);
    SendOutcome send(const std::string& projectId, const std::string& text, const SongContent& content, const Payer& asked);
    void cancel();
    // MG-4105: the studio may not use this route session any more (Offline, for example). A running send is cancelled and every
    // later send is refused route.api.retired with nothing sent; final for this object.
    // MG-4260 (reader AA 8): `why` names the setting that stopped it (Offline, a network rule); then the running send ends
    // cancelled with code route.api.stopped_by_settings and `why` as its text, so that the panel doesn't call it the person's Cancel.
    void retire(std::string why = {});
    // MG-4260: every later send is refused as after retire(), but a running send goes on: its answer is paid and still wanted
    // (the settings changed, or another song was opened).
    void refuseNewSends();
    bool retired() const;
    bool stopping() const { return cancelled_; }  // cancel() or retire() was called since the last send began

    bool stopped() const;
    std::string stopReason() const;

    // Test switch only: the next closing line fails to be written (FR-016).
    void failNextCloseForTest() { failNextClose_ = true; }

private:
    ApiVerbRoute(std::shared_ptr<ModelProvider> p, Options o) : provider_(std::move(p)), o_(std::move(o)) {}
    SendOutcome sendFor(const std::string& projectId, const std::string& text, const SongContent& content, const Payer* asked);
    std::filesystem::path projectDir(const std::string& projectId) const;
    std::int64_t nextCallNumber() const;

    std::shared_ptr<ModelProvider> provider_;
    Options o_;
    mutable std::mutex m_;
    bool busy_ = false;
    bool stopped_ = false;
    bool retired_ = false;  // MG-4105
    std::string retiredWhy_;  // MG-4260: guarded by m_
    bool retiredStop_ = false;  // retire() was called (not only refuseNewSends()); guarded by m_
    std::string stopReason_;
    std::atomic<bool> cancelled_{false};
    bool failNextClose_ = false;
};

}  // namespace mg::ai::apiroute
