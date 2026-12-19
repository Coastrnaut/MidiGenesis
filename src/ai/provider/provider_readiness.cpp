// Provider readiness (MG-1300): connection, plan check and generation consent kept apart.
#include "midigenesis/ai/provider_readiness.h"

namespace mg::ai {

std::string planCheckStateName(PlanCheckState s) {
    switch (s) {
        case PlanCheckState::NotChecked: return "not_checked";
        case PlanCheckState::Valid: return "valid";
        case PlanCheckState::Invalid: return "invalid";
    }
    return "not_checked";
}

ProviderReadiness readinessFromListing(const ValidationOutcome& v) {
    ProviderReadiness r;
    const bool usable = v.ok || v.error.kind == ConnectErrorKind::NoOpus;
    if (!usable || !v.selection.found) return r;
    r.listed = true;
    const auto& sel = v.selection.model;
    r.model = sel.id;
    const auto line = modelLineOf(sel);
    for (const auto& m : v.models) {
        if (m.id == sel.id || m.lifecycle == "retired") continue;
        if (m.lifecycle == sel.lifecycle && m.createdEpoch == sel.createdEpoch && modelLineOf(m) == line)
            r.tiedModels.push_back(m.id);
    }
    r.ambiguous = !r.tiedModels.empty();
    return r;
}

void recordPlanCheck(ProviderReadiness& r, bool ok, std::string firstReasonCode) {
    r.plan = ok ? PlanCheckState::Valid : PlanCheckState::Invalid;
    r.planReason = ok ? std::string() : std::move(firstReasonCode);
}

std::string connectionStatusLine(const ProviderReadiness& r) {
    if (!r.listed) return "Connection: not connected";
    std::string s = "Connection: connected, " + r.model;
    if (r.ambiguous) {
        s += "; ambiguous: tied with ";
        for (std::size_t i = 0; i < r.tiedModels.size(); ++i) s += (i ? ", " : "") + r.tiedModels[i];
        s += "; the provider's list order decided";
    }
    return s;
}

std::string planStatusLine(const ProviderReadiness& r) {
    switch (r.plan) {
        case PlanCheckState::NotChecked: return "Plan check: not checked";
        case PlanCheckState::Valid: return "Plan check: valid";
        case PlanCheckState::Invalid: return "Plan check: invalid (" + (r.planReason.empty() ? std::string("no reason code") : r.planReason) + ")";
    }
    return "Plan check: not checked";
}

Status mayStartTestGeneration(const ProviderReadiness& r) {
    if (!r.listed) return Status::fail("connect.not_listed", "Connect first: no model was listed.");
    if (r.plan == PlanCheckState::Invalid)
        return Status::fail("connect.plan_invalid", "The model's plan was invalid; a test generation does not start on an invalid plan.");
    if (!r.generationConsent)
        return Status::fail("connect.generation_consent", "A test generation needs its own consent; connecting did not give it.");
    return okStatus();
}

}  // namespace mg::ai
