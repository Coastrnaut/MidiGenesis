#pragma once
// One-step Claude connect (MG-587). Pure C++20 in the composition core: no Qt, no network, no I/O. Owns every decision of
// "paste the API key and you are connected": the local key shape check, parsing of the official List Models pages
// (GET /v1/models; fields as documented on the official API reference, read 2026-12-01, register S1030), selection of
// the newest Opus by the provider's own line, lifecycle, release date and list order (never a built-in model id), the
// typed error mapping (S1031), the commit order (store key -> record consent -> apply profile) with rollback, and key
// redaction of every message. I/O lives behind two ports implemented by the service layer (mg_qtsupport):
// ClaudeModelsPort fetches one page, ClaudeConnectCommitPort writes the Credential Manager, consent and settings.
#include <atomic>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/ai/provider.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"

namespace mg::ai {

inline constexpr int kModelsPageLimit = 1000;  // the documented maximum page size of GET /v1/models
inline constexpr int kMaxModelsPages = 10;     // bound against a server that never stops paginating
inline constexpr std::size_t kMaxListedModelIdLength = 128;
inline constexpr std::size_t kMaxListedModelNameLength = 128;
inline constexpr std::size_t kMinClaudeKeyLength = 20;   // same shape rule as mg::qt::validateApiKey (MG-169)
inline constexpr std::size_t kMaxClaudeKeyLength = 512;
inline constexpr const char* kKeyRedactionMarker = "[REDACTED]";

// MG-1300: why a pasted value is not a Claude key. WrongProvider: a well-known key prefix of another AI provider
// (sk-proj-, sk-svcacct-, sk-or-, AIza, gsk_, xai-, hf_, pplx-). Url: a web address (contains "://", or starts, in any
// letter case, with www., anthropic.com, console.anthropic.com, api.anthropic.com, claude.com, platform.claude.com or
// claude.ai) such as the console page.
enum class KeyShapeIssue { None, Empty, TooShort, TooLong, BadCharacters, WrongProvider, Url };
// The issue of the trimmed value (None for a value of Claude key shape). Sends nothing.
KeyShapeIssue keyShapeIssue(std::string_view key);
std::string keyShapeIssueName(KeyShapeIssue i);  // none | empty | too_short | too_long | bad_characters | wrong_provider | url
// Trims ASCII whitespace; then refuses every KeyShapeIssue, so 20..512 printable ASCII characters without spaces that
// are neither another provider's key nor a web address. Code connect.key_format. The returned error message never
// contains the key.
Result<std::string> validateKeyShape(std::string_view key);
// MG-4060: the same check with the codes of the stores, the key ring and the key file: cred.empty, cred.too_short,
// cred.too_long, cred.bad_chars, cred.wrong_provider, cred.web_address. Every route that writes a Claude key, or reads
// one for a request, uses it. Returns the trimmed key; the message never contains the value.
Result<std::string> validateClaudeKey(std::string_view key);
// Replaces every occurrence of `key` (when non-empty) and of key-like tokens (sk-ant-..., Bearer <token>) with
// [REDACTED]. Safe on any text.
std::string redactKey(std::string text, std::string_view key);

// One entry of the official model list.
struct ListedClaudeModel {
    std::string id;
    std::string displayName;
    std::string createdAt;        // RFC 3339 as given
    std::int64_t createdEpoch = 0;  // UTC seconds; 0 when missing, unparsable or the documented epoch placeholder
    std::string lifecycle = "active";  // active | deprecated | retired
    std::string retiresAt;        // MG-1362: the scheduled retirement as given (RFC 3339), at most 64 characters; empty when null or absent
    std::int64_t retiresEpoch = 0;  // MG-1362: UTC seconds of retiresAt; 0 when empty or unreadable
    std::string line;             // e.g. opus, sonnet, haiku; empty when null or absent
    bool lineKnown = false;       // true when the response carries a "line" key (even null)
    std::int64_t maxInputTokens = 0;  // 0 = not reported
    std::int64_t maxTokens = 0;       // 0 = not reported
    Json capabilities;            // raw capabilities object or null (MG-588 derives parameters from it)
    int listIndex = 0;            // position across all pages in the provider's order (newest first)
};

struct ClaudeModelsPage {
    std::vector<ListedClaudeModel> models;
    bool hasMore = false;
    std::string lastId;
};
// Parses one page; entries without a usable id (empty, longer than 128 chars or with control characters) are skipped.
// Code connect.malformed when the body is not a JSON object with a "data" array, or has_more without last_id.
Result<ClaudeModelsPage> parseModelsPage(std::string_view body, int indexBase);
// "limit=1000" plus "&after_id=<percent-encoded id>" when afterId is non-empty.
std::string modelsPageQuery(std::string_view afterId);
// RFC 3339 (YYYY-MM-DDTHH:MM:SS[.frac](Z|+HH:MM|-HH:MM)) -> UTC seconds since 1970; 0 when unparsable.
std::int64_t parseRfc3339(std::string_view text);

enum class ModelLine { Opus, Sonnet, Haiku, Other, None };
// The provider's "line" when the key is present (null -> None); otherwise (older API versions) the display name.
ModelLine modelLineOf(const ListedClaudeModel& m);
std::string modelLineName(ModelLine l);  // opus | sonnet | haiku | other | none

struct ModelSelection {
    bool found = false;
    ListedClaudeModel model;
    bool isOpus = false;
    bool pinned = false;  // the person's pinned model id was selected (no newest-Opus selection)
    std::string reason;   // human sentence (no secret)
};
// Newest Opus: retired excluded, active before deprecated, newest createdEpoch, then the provider's list order.
ModelSelection selectNewestOpus(const std::vector<ListedClaudeModel>& models);
// Best available: line rank Opus > Sonnet > Haiku > other/none, then the same order as above.
ModelSelection selectBestAvailable(const std::vector<ListedClaudeModel>& models);
// Pinned model (fix 2026-12-03): the listed, non-retired model whose id equals `id` (trimmed), whatever its line. Not
// found -> found=false; the caller never falls back to another model silently.
ModelSelection selectPinnedModel(const std::vector<ListedClaudeModel>& models, std::string_view id);

// MG-657 (R6-044): runs are tied to a model version. Why the run's model was chosen: the person's pin, the newest-Opus
// default, the offered best available model (no Opus), or no Claude selection at all (local, offline, mock runs).
enum class SelectionReason { None, Pinned, Newest, BestAvailable };
// The only capability-probe result: MidiGenesis never sends a probe request (capabilityProbeResult in model_parameters.h).
inline constexpr const char* kCapabilityProbeNotProbed = "not_probed";
std::string selectionReasonName(SelectionReason r);  // none | pinned | newest | best_available
std::optional<SelectionReason> selectionReasonFromName(std::string_view name);
// The exact announcement made before the first call of an unpinned run: "model not pinned; using <id>".
std::string unpinnedAnnouncement(std::string_view modelId);
// One per run: the run-record fragment (studio CLI and experiment runners embed it under "model_selection") and the
// session audit's top-level "model_selection". capabilityProbe is always "not_probed": MidiGenesis sends no probe
// request; capabilities are declared (see provider.h and model_parameters.h).
struct ModelSelectionRecord {
    SelectionReason selection = SelectionReason::None;
    std::string model;         // selected model id; empty for None
    std::string pinnedModel;   // the pinned id; empty unless selection == Pinned
    std::string reason;        // human sentence (no secret)
    std::string announcement;  // unpinnedAnnouncement(model) for Newest / BestAvailable; empty otherwise
    std::string capabilityProbe = kCapabilityProbeNotProbed;
};
// The record of a selection; bestAvailableAccepted marks an accepted NoOpus offer.
ModelSelectionRecord selectionRecordOf(const ModelSelection& s, bool bestAvailableAccepted);
// Exactly the keys selection, model, pinned_model, reason, announcement, capability_probe.
Json selectionRecordToJson(const ModelSelectionRecord& r);
// Code audit.format when not an object, a field has the wrong type or selection is unknown; missing keys read as defaults.
Result<ModelSelectionRecord> selectionRecordFromJson(const Json& j);

enum class ConnectErrorKind {
    None, KeyFormat, ConsentMissing, InvalidKey, NoAccess, Network, RateLimited, ProviderError, Malformed, NoOpus,
    NoModels, StoreFailed, Cancelled, PinnedUnavailable
};
std::string connectErrorName(ConnectErrorKind k);  // snake_case, e.g. invalid_key
struct ConnectError {
    ConnectErrorKind kind = ConnectErrorKind::None;
    std::string code;     // connect.<name>
    std::string message;  // user-facing, redacted
    int httpStatus = 0;
    std::string reason;   // MG-1300: keyShapeIssueName for a KeyFormat error; MG-4855: "not_put_back" for a StoreFailed one; else empty
};
// The fixed user-facing sentence of a kind (what happened and what to do).
std::string connectErrorMessage(ConnectErrorKind k);
ConnectError makeConnectError(ConnectErrorKind k, std::string detail = {}, int httpStatus = 0);
// Maps a provider failure of the model list request to a connect error kind (401 invalid key, 403 no access, 429/529
// rate limited, transport failures network, ...).
ConnectErrorKind classifyModelsFailure(const ProviderFailure& f);

// MG-1300: what the studio offers when a connect fails because the key cannot be kept in the secure store (keyring
// unavailable or locked): exactly work offline and use a local model, never saving the key anywhere else. Empty for
// every other error.
enum class RecoveryOffer { WorkOffline, LocalModel };
std::string recoveryOfferName(RecoveryOffer o);  // work_offline | local_model
std::vector<RecoveryOffer> connectRecoveryOffers(const ConnectError& e);
// MG-1302: what is said wherever the state of a key is shown that is kept for this session only.
inline constexpr const char* kSessionOnlyKeyText = "This Claude key is kept until the studio closes. Other windows and the command line can't use it.";
enum class KeyCustody { Stored, SessionOnly };  // the key store of the computer, or the memory of the running studio

// --- Ports ---------------------------------------------------------------------------------------------------------

struct ModelsPageResponse {
    ProviderFailure failure;  // kind None -> body holds the page
    std::string body;
};
// Fetches one page of GET /v1/models with the key; never logs, stores or echoes the key. May run on a worker thread.
class ClaudeModelsPort {
public:
    virtual ~ClaudeModelsPort() = default;
    virtual ModelsPageResponse fetchPage(const std::string& key, const std::string& afterId, const std::atomic<bool>& cancel) = 0;
    virtual bool isMock() const = 0;  // a scripted/mock transport is never a real connection
};
// MG-5303: the code of a commit step that found a withdrawal since the person's yes. The connector then reports Cancelled.
inline constexpr const char* kConnectConsentWithdrawn = "connect.consent_withdrawn";
// Persists a successful connect. Called on the owning (window) thread in the order storeKey, recordConsent,
// applyProfile; rollback() undoes every step since the last storeKey (previous key, consent and settings restored).
class ClaudeConnectCommitPort {
public:
    virtual ~ClaudeConnectCommitPort() = default;
    virtual Status storeKey(const std::string& key) = 0;
    virtual Status recordConsent(const ListedClaudeModel& model) = 0;
    virtual Status applyProfile(const ListedClaudeModel& model) = 0;
    // MG-4855: a fault names, for the person, what could not be put back; the connector then never says "Nothing was changed".
    virtual Status rollback() = 0;
    // MG-588: notices from the last successful applyProfile (e.g. saved parameter overrides reset for the new model).
    virtual std::vector<std::string> notices() const { return {}; }
    // Fix 2026-12-03: the model id the person pinned in the settings (empty = the newest-Opus default). Read on the
    // owning thread before validate() and handed to ClaudeConnector::setPinnedModel.
    virtual std::string pinnedModel() const { return {}; }
    // MG-2576 (T012): the provider's model list of this connect, handed over before storeKey so that applyProfile keeps it
    // with the saved settings (the reopen check reads it). Default: not kept (the old route).
    virtual void keepModelList(const std::vector<ListedClaudeModel>& models) { (void)models; }
    // MG-5303: the person says yes now (Connect, or "Use <model>"). Called on the owning thread before validate(); connect()
    // does it itself. A withdrawal after it wins.
    virtual void noteYes() {}
    // Whether that yes still holds for `model`; asked before storeKey. kConnectConsentWithdrawn: it was withdrawn; any other
    // fault: it can't be known.
    virtual Status yesStands(const ListedClaudeModel& model) { return (void)model, okStatus(); }
    // MG-1302. Whether the last storeKey failed because the key store did not take the key (no other reason counts).
    virtual bool keyStoreRefused() const { return false; }
    // In place of storeKey when the person keeps the key for this session only: the state for rollback(), and the note
    // that the last key was for one session only.
    virtual Status beginSessionOnly() { return Status::fail("connect.session_unsupported", "a key can't be kept for one session here"); }
    // The last step then: the key goes into the memory of the running studio.
    virtual Status keepForSession(const std::string& key) { return (void)key, Status::fail("connect.session_unsupported", "a key can't be kept for one session here"); }
    // The last step of a stored key: the person entered it, so it may be used, also after an earlier session-only key.
    virtual Status storedKeyEntered() { return okStatus(); }
};

struct ValidationOutcome {
    bool ok = false;                 // true: selection holds the newest Opus
    ConnectError error;              // NoOpus: selection holds the offered best available model
    std::vector<ListedClaudeModel> models;
    int pages = 0;
    int requests = 0;                // page requests sent (0 for a key-format or consent refusal)
    ModelSelection selection;
    bool mockTransport = false;
};
struct ConnectResult {
    bool connected = false;
    ConnectError error;
    ListedClaudeModel model;
    bool isOpus = false;
    bool pinned = false;     // the connected model is the person's pinned model id
    std::string statusText;  // "Connected: <display name>" or the error message
    bool mockTransport = false;
    std::vector<std::string> notices;  // MG-588: from the commit port after a successful connect (MG-657: the
                                       // not-pinned announcement first, when there is one)
    ModelSelectionRecord selection;    // MG-657: why this model; selection None when not connected
    std::string announcement;          // MG-657: "model not pinned; using <id>" for an unpinned connect, else empty
    bool sessionOnly = false;          // MG-1302: connected with a key that is kept for this session only
    bool offersSession = false;        // MG-1302: only the key store failed and all is as before: commit() again with SessionOnly
};

class ClaudeConnector {
public:
    ClaudeConnector(ClaudeModelsPort& models, ClaudeConnectCommitPort& commit) : models_(models), commit_(commit) {}
    // Network phase (thread-safe with respect to the commit port: it is not touched). Refuses before any request when the
    // key shape is invalid, consent was not accepted or cancel is already set.
    ValidationOutcome validate(std::string_view key, bool consentAccepted, const std::atomic<bool>& cancel) const;
    // Commit phase. acceptAlternative: commit the offered model of a NoOpus outcome (the person confirmed the offer).
    // custody SessionOnly (MG-1302): the person chose it after a result with offersSession; the key store is not touched and
    // nothing is sent.
    ConnectResult commit(std::string_view key, const ValidationOutcome& v, bool acceptAlternative = false, KeyCustody custody = KeyCustody::Stored);
    ConnectResult connect(std::string_view key, bool consentAccepted, const std::atomic<bool>& cancel, bool acceptAlternative = false);

    // Fix 2026-12-03 (pinned versions): a non-empty pin replaces the newest-Opus default. validate() then selects
    // exactly that listed, non-retired model (any line) or fails with connect.pinned_unavailable; it never falls back.
    void setPinnedModel(std::string id);
    const std::string& pinnedModel() const { return pinned_; }

private:
    ClaudeModelsPort& models_;
    ClaudeConnectCommitPort& commit_;
    std::string pinned_;
};

}  // namespace mg::ai
