// MG-486 consent policy: one Qt-free rule for every provider path. See include/midigenesis/ai/consent_policy.h.
#include "midigenesis/ai/consent_policy.h"

namespace mg::ai {

std::string loopbackConsentName(LoopbackConsent l) { return l == LoopbackConsent::Exempt ? "exempt" : "require"; }

LoopbackConsent parseLoopbackConsent(std::string_view v) { return v == "exempt" ? LoopbackConsent::Exempt : LoopbackConsent::Require; }

std::string providerActionName(ProviderAction a) {
    switch (a) {
        case ProviderAction::Generate: return "generate";
        case ProviderAction::StatusCheck: return "status_check";
        case ProviderAction::ModelList: return "model_list";
    }
    return "generate";
}

bool consentRequired(ProviderKind kind, bool remote, const ConsentPolicy& p, ProviderAction /*action: never exempts*/) {
    switch (kind) {
        case ProviderKind::Claude: return true;
        case ProviderKind::LocalCompatible: return remote || p.loopback == LoopbackConsent::Require;
        case ProviderKind::Offline:
        case ProviderKind::Mock: return false;
    }
    return true;  // unknown kind: fail closed (MG-1078 core.consent_policy_table checks every kind, action and policy)
}

bool consentRequired(ProviderKind kind, bool remote, const ConsentPolicy& p, const BindObservation& obs, ProviderAction action) {
    // MG-660: the profile's remote flag is not trusted alone; a non-loopback, wildcard or unknown address needs consent.
    if (kind == ProviderKind::LocalCompatible && !localBindWarnings(obs).empty()) return true;
    return consentRequired(kind, remote, p, action);
}

ProviderCapabilities applyConsentPolicy(ProviderCapabilities c, const ConsentPolicy& p) {
    c.requiresConsent = c.requiresConsent || consentRequired(c.kind, c.remote, p);
    return c;
}

}  // namespace mg::ai
