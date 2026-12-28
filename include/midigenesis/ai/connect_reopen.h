#pragma once
// MG-2576 (extends MG-587): one-step Claude connect, the residual decisions. Contract:
// specs/2576-mg-2576-extends-mg-587-one-step-claude-connect-privacy-provider-cons/contracts/connect-reopen.md.
// (1) On reopen, a saved model that the model list kept with the settings marks retired is announced, nothing is sent, and
// the newest Opus of that kept list (MG-587's order) is offered; the person's answer updates the setting and decides the
// next AI step's model. A missing kept list takes the old route. (2) The connect flow is the same from File > Connect AI and
// from the settings AI section: the consent statement first, a running LM Studio offered only on a loopback host, then the
// connect. Part of mg_core: no Qt, no network, no key or account text.
#include "midigenesis/ai/claude_connect.h"
#include "midigenesis/core/json.h"

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace mg::ai {

struct SavedConnection {
    std::string model;                         // saved model id; empty = none
    bool pinned = false;                       // the person pinned it
    bool hasKeptList = false;                  // false for settings from before MG-2576 (the old route)
    std::vector<ListedClaudeModel> keptModels;  // the model list kept with the settings at the last connect
};

enum class ReopenState { OldRoute, Current, RetiredOffer, RetiredNoOffer };
std::string reopenStateName(ReopenState s);  // old_route | current | retired_offer | retired_no_offer

struct ReopenCheck {
    ReopenState state = ReopenState::OldRoute;
    std::string announcement;  // empty unless retired
    int requestsSent = 0;      // always 0: the check never sends
    std::string offeredModel;  // newest non-retired Opus of the kept list; empty when none
};

// Never sends. Old route when there is no kept list, no saved model, or the kept list does not name the saved model.
// A model counts as retired when the kept list says so, or when its retirement date there is before today (UTC, from
// `nowEpoch` in seconds). A missing or unreadable date counts as not stated. A model whose date has passed is never offered.
ReopenCheck checkSavedModelOnReopen(const SavedConnection& saved, std::int64_t nowEpoch);
// accept with an offer: the saved model becomes the offer (the pin flag is kept as it was). Otherwise unchanged.
SavedConnection applyReopenAnswer(SavedConnection saved, const ReopenCheck& check, bool accept);

inline constexpr const char* kSavedModelRetired = "connect.saved_model_retired";
struct NextStepModel {
    bool allowed = false;
    std::string model;
    std::string reason;  // kSavedModelRetired when held
    // When held, for the studio to show instead of sending (T011): "The saved Claude model <id> is retired. Nothing was sent.
    // Connect again to choose a model."; with a passed date "... was due to retire on <date>, so it isn't used. Nothing was sent. ..."
    std::string message;
};
// Held while the kept list marks the saved model retired; otherwise the saved model (the old route included).
NextStepModel nextStepModel(const SavedConnection& saved, std::int64_t nowEpoch);

enum class ConnectEntry { FileConnectAi, SettingsAiSection };
std::string connectEntryName(ConnectEntry e);  // file_connect_ai | settings_ai_section
struct DetectedLocal {
    std::string host;   // the detected server's host
    std::string model;  // the loaded model id
};
struct ConnectFlow {
    ConnectEntry entry = ConnectEntry::FileConnectAi;
    std::vector<std::string> steps;          // consent_statement, [local_offer], connect
    std::optional<DetectedLocal> localOffer;  // only for a loopback host
};
// The same steps for both entries; the consent statement first; a local offer only when isLoopbackHost(host).
ConnectFlow connectFlowSteps(ConnectEntry entry, const std::optional<DetectedLocal>& detected);

// T012: the model list kept with the saved settings (providers/claude/keptModelList). Only the fields the reopen check and
// selectNewestOpus read: id, display_name, created_epoch, lifecycle, retires_at (as given), line, line_known, list_index. Entries without a usable
// id are skipped; a value that is not an array gives an empty list.
Json keptModelsToJson(const std::vector<ListedClaudeModel>& models);
std::vector<ListedClaudeModel> keptModelsFromJson(const Json& j);

Json reopenCheckToJson(const ReopenCheck& c);   // state, announcement, requests_sent, offered_model
Json connectFlowToJson(const ConnectFlow& f);   // entry, steps, local_offer (null or {host, model})

}  // namespace mg::ai
