#pragma once
// Changed role model before sending (MG-2515, extends MG-455). Contract:
// specs/2515-mg-2515-extends-mg-455-proposal-detail-privacy-provider-consent-or-s/contracts/role-model-change.md.
// Compares what made a stored proposal (the MG-455 detail: role, provider profile, model label, scripted-mock flag) with
// what a request will use (an MG-505 revision request, or the MG-483 configuration of the role) and words the
// difference, so a switch to another provider or model is shown before anything is sent, never silently. These
// functions only describe: they send, switch and resend nothing, and no line holds request text, keys or replies.
// Part of mg_core: no Qt, no network.
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/orchestration/proposal_detail.h"
#include "midigenesis/orchestration/revision_request.h"
#include "midigenesis/orchestration/role_configuration.h"

namespace mg::orch {

struct ModelSide {
    std::string profile;  // MG-483 profile id or "offline"
    std::string model;    // label as recorded ("" = no model recorded)
    bool mock = false;    // a scripted mock
    bool operator==(const ModelSide&) const = default;
};
// "<profile> (<model>)", "<profile> (no model recorded)", "... , scripted mock)"; "offline" for an offline side; the
// full-song placeholder pair profile "provider", model "provider" reads "a provider whose profile and model were not
// recorded".
std::string modelSideText(const ModelSide& s);
// Equal sides: both offline and not a scripted mock (whatever model label each carries: the product records offline
// proposals with model "native", an offline configuration with none), else exactly equal labels and mock flag.
bool sameModelSide(const ModelSide& a, const ModelSide& b);

struct RoleModelChange {
    std::string role;
    ModelSide from, to;
    std::string text;  // the preview line
};
// A change when profile, model or mock differ (labels compared exactly); nullopt when all three are the same.
std::optional<RoleModelChange> roleModelChange(std::string_view role, const ModelSide& madeBy, const ModelSide& goesTo);

// The revision send preview: offline route -> "Offline revision: nothing is sent."; provider route -> the change line
// (when the request's profile, model or mock differ from the proposal's), then
// "Sends <size> bytes to <side> for role <role>; payload sha256 <hash>. <scope>".
std::string revisionSendPreviewText(const ProposalDetail& proposal, const RevisionRequestSpec& spec, const RevisionPayload& payload);

// One line per role of `roles` (in that order) whose configured profile or model differs from that role's latest
// proposal (greatest createdAt, then greatest candidate hash). Roles with no proposal or no configuration give none.
std::vector<RoleModelChange> announceRoleModelChanges(const std::vector<std::string>& roles, const std::vector<ProposalDetail>& proposals,
                                                      const std::vector<RoleConfiguration>& configured);

}  // namespace mg::orch
