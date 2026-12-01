#pragma once
// Consent policy (MG-486). Pure C++20 in the composition core (no Qt, no network): the single rule that decides whether
// a provider needs the user's affirmative consent before it is contacted. Every path uses it: the provider factory,
// both adapters, the capability flags and model listing. Claude always needs consent; an OpenAI-compatible endpoint
// on another computer always does; a loopback endpoint (this computer) needs none by default (the MG-171 exemption) and
// needs consent under LoopbackConsent::Require, the explicit user setting for local servers that may forward data.
// The action never exempts: a status check or a model listing contacts the destination like a request does.
#include <string>
#include <string_view>

#include "midigenesis/ai/provider.h"

namespace mg::ai {

enum class LoopbackConsent { Exempt, Require };
std::string loopbackConsentName(LoopbackConsent l);  // "exempt" | "require"
// "exempt" -> Exempt; anything else (including empty, other case, damaged values) -> Require (fail closed). A missing
// setting is the caller's default (Exempt, MG-171) and never reaches this function.
LoopbackConsent parseLoopbackConsent(std::string_view v);

struct ConsentPolicy {
    LoopbackConsent loopback = LoopbackConsent::Exempt;
};

enum class ProviderAction { Generate, StatusCheck, ModelList };
std::string providerActionName(ProviderAction a);  // generate | status_check | model_list

// Claude: always. LocalCompatible: remote, or loopback under Require. Offline and Mock: never (nothing leaves the
// process). `action` is accepted so callers state what they do; it never changes the answer.
bool consentRequired(ProviderKind kind, bool remote, const ConsentPolicy& p, ProviderAction action = ProviderAction::Generate);
// Capabilities with requiresConsent set when the rule requires consent; never clears an existing requirement.
ProviderCapabilities applyConsentPolicy(ProviderCapabilities c, const ConsentPolicy& p);

}  // namespace mg::ai
