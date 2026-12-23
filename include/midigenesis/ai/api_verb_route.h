// MG-3655: the Claude API route for the AI verbs (Create first), beside the MG-3588 Claude Code CLI route.
//
// One route session wraps one model provider (the studio's Claude API chain) and one pinned key. Before each send, in
// this order: the stop state, the busy state, the person's consent for this song (model, cap and key label), a
// worst-case reservation in an MG-1079 budget journal, and an open (uncertain) call record. Then exactly one provider
// call with one user turn and no tools, the journal settlement and the closing line of the record. A spend refusal
// stops the session; nothing is ever resent, and nothing switches to another key, provider, the CLI or offline.
// Records hold hashes, counts and labels only (no key, no request or reply text). Qt-free, never throws.
#pragma once

#include <atomic>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/ai/budget.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"

namespace mg::ai::apiroute {

inline constexpr const char* kCallSchema = "mg.studio_api_call/1";
inline constexpr const char* kConsentSchema = "mg.studio_api_consent/1";
inline constexpr const char* kDefaultSheet = "create-v1";  // until MG-3654 builds the versioned prompt sheet
inline constexpr const char* kPot = "create";

struct Options {
    std::string model;                  // sent and recorded
    std::string keyLabel;               // the pinned key's label, never the key
    std::int64_t capMicros = 0;         // USD micros; 0: route.api.no_cap
    int maxOutputTokens = 8192;         // the answer limit (part of the worst case)
    PriceTable prices;                  // worst case and charge
    std::filesystem::path folder;       // the `claude-api` data folder
    std::string sheet = kDefaultSheet;  // prompt sheet id
    std::vector<std::string> chainLayers;  // the provider chain's layer names; a `key_ring` layer is refused
};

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
};

struct SendOutcome {
    bool ok = false;
    bool cancelled = false;
    std::string reply;  // also set when the call failed but text arrived
    // MG-3939, MG-4260 FR-010: this route stores no text, so both stay empty; the window keeps the reply and the person saves it.
    std::string replyFile;
    bool replyFileComplete = false;
    std::string outcome;      // ok | failed | cancelled | spend_refused | refused (nothing sent)
    std::string failureCode;  // the route's refusal code or the provider's failure code
    std::string failureText;
    std::string callRecordId;  // api-call-<n>; empty when refused before a record was opened
    TokenUsage usage;
    std::optional<std::int64_t> costMicros;
    bool providerCalled = false;
    // MG-4260: `reply` also holds text that came with a failure or before a cancel; it is only shown, never applied. The
    // two sides of the call, for the song's audit row and encrypted transcript; the route itself never stores the text.
    StructuredRequest request;
    StructuredResponse response;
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
    const ModelProvider& provider() const { return *provider_; }  // MG-4260: named in the audit row
    std::string armLabel() const;

    // route.api.unpriced when the model has no complete price.
    Result<Preview> preview(const std::string& text) const;

    // Per-song consent: covers a send only when model, cap and key label all match.
    bool consentCovers(const std::string& projectId) const;
    Status grantConsent(const std::string& projectId);

    // One attempt; blocking; may run off the GUI thread. Every refusal sends nothing (providerCalled false).
    SendOutcome send(const std::string& projectId, const std::string& text);
    void cancel();
    // MG-4105: the studio dropped this route session (its network settings changed). A running send is cancelled and every
    // later send is refused route.api.retired with nothing sent; final for this object.
    void retire();
    bool retired() const;

    bool stopped() const;
    std::string stopReason() const;

    // Test switch only: the next closing line fails to be written (FR-016).
    void failNextCloseForTest() { failNextClose_ = true; }

private:
    ApiVerbRoute(std::shared_ptr<ModelProvider> p, Options o) : provider_(std::move(p)), o_(std::move(o)) {}
    std::filesystem::path projectDir(const std::string& projectId) const;
    std::int64_t nextCallNumber() const;

    std::shared_ptr<ModelProvider> provider_;
    Options o_;
    mutable std::mutex m_;
    bool busy_ = false;
    bool stopped_ = false;
    bool retired_ = false;  // MG-4105
    std::string stopReason_;
    std::atomic<bool> cancelled_{false};
    bool failNextClose_ = false;
};

}  // namespace mg::ai::apiroute
