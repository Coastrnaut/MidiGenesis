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
    return true;  // unknown kind: fail closed
}

bool consentRequired(ProviderKind kind, bool remote, const ConsentPolicy& p, const BindObservation& obs, ProviderAction action) {
    (void)obs;  // T002 stub; T011 implements the bind check
    return consentRequired(kind, remote, p, action);
}

ProviderCapabilities applyConsentPolicy(ProviderCapabilities c, const ConsentPolicy& p) {
    c.requiresConsent = c.requiresConsent || consentRequired(c.kind, c.remote, p);
    return c;
}

}  // namespace mg::ai
