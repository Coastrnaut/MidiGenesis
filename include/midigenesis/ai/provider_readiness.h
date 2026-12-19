#pragma once
// Provider readiness (MG-1300). Contract: specs/1300-mg-1300-privacy-provider-provider-keys-and-connection-musician-
// guard/contracts/guards.md. A successful model listing says only that the key works and which model was chosen; it
// says nothing about whether that model returns a valid plan. The studio therefore keeps three separate facts and
// shows them apart: the connection (listed, selected model, and whether the choice was ambiguous), the plan check
// (not checked, valid, or invalid with the checker's first reason code) and the person's consent to a test generation,
// which is separate from the consent given to connect. Part of mg_core: no Qt, no network, no key, plan or reply text.
#include "midigenesis/ai/claude_connect.h"
#include "midigenesis/core/result.h"

#include <string>
#include <vector>

namespace mg::ai {

enum class PlanCheckState { NotChecked, Valid, Invalid };
std::string planCheckStateName(PlanCheckState s);  // not_checked | valid | invalid

struct ProviderReadiness {
    bool listed = false;                 // the model list succeeded and a model was selected
    std::string model;                   // the selected model id
    bool ambiguous = false;              // another listed model ties with the selected one
    std::vector<std::string> tiedModels;  // ids of the tied models (the selected one excluded), list order
    PlanCheckState plan = PlanCheckState::NotChecked;
    std::string planReason;              // first reason code of an invalid plan (e.g. plan.mgl); empty otherwise
    bool generationConsent = false;      // separate consent to a test generation (never the connect consent)
};

// From a validation outcome: listed when the outcome is ok (or a NoOpus offer) and a model was selected. A tie is
// another listed, non-retired model with the same lifecycle, release date (createdEpoch) and line as the selected one,
// so only the provider's list order decided. The plan check starts not checked and generation consent false.
ProviderReadiness readinessFromListing(const ValidationOutcome& v);
// Records the plan check result; only the first reason code is kept (no plan or reply text).
void recordPlanCheck(ProviderReadiness& r, bool ok, std::string firstReasonCode);
// "Connection: connected, <model>" (+ "; ambiguous: tied with <ids>; the provider's list order decided") or
// "Connection: not connected". Never mentions the plan.
std::string connectionStatusLine(const ProviderReadiness& r);
// "Plan check: not checked" | "Plan check: valid" | "Plan check: invalid (<code>)". Never mentions the connection.
std::string planStatusLine(const ProviderReadiness& r);
// A test generation may start only when listed (connect.not_listed), the plan check is not invalid
// (connect.plan_invalid) and the person gave the separate generation consent (connect.generation_consent).
Status mayStartTestGeneration(const ProviderReadiness& r);

}  // namespace mg::ai
