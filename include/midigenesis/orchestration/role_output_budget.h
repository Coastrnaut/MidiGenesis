#pragma once
// Per-role output budget (MG-2980; contract specs/2980-mg-2980-cap-budget-cost-per-role-output-budget-pcps/contracts/
// role-output-budget.md). Before any send, a plan grants each role, in plan order, an output allowance out of the session
// output limit: the planned allowance when the rest covers it; the rest when it is at least the role's minimum (status
// reduced, reason reduced_to_rest); else nothing (status skipped, reason budget_exhausted). A disabled role is skipped
// (reason disabled) and takes nothing. The plan shows planned and granted per role (mg.role_output_budget/1, card lines).
// RoleOutputBudgetProvider reserves each request's output (maxTokens) against its role's remaining grant before the inner
// provider is called, and refuses with nothing sent otherwise; a reservation is never given back. Separate from the
// SharedBudget and its role shares (MG-3523), which are unchanged. Part of mg_core: no Qt, no network.
// No caller in this version (MG-4362).
#include <cstdint>
#include <map>
#include <mutex>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/ai/provider.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"

namespace mg::orch {

inline constexpr const char* kRoleOutputBudgetSchema = "mg.role_output_budget/1";

struct RoleOutputRequest {
    std::string role;
    std::int64_t planned = 0;               // >= 1
    std::optional<std::int64_t> minimum;    // nullopt = planned (old route); else 1..planned
    bool enabled = true;
};

enum class GrantStatus { Granted, Reduced, Skipped };
// granted | reduced | skipped
const char* grantStatusName(GrantStatus s);

struct RoleGrant {
    std::string role;
    std::int64_t planned = 0;
    std::int64_t minimum = 0;
    std::int64_t granted = 0;
    GrantStatus status = GrantStatus::Granted;
    std::string reason;  // "" (full grant) | reduced_to_rest | budget_exhausted | disabled
};

struct RoleOutputPlan {
    std::int64_t limit = 0;
    std::int64_t totalGranted = 0;
    std::int64_t rest = 0;
    std::vector<RoleGrant> roles;  // plan order
};

// Refusals: orch.output_budget.limit (limit < 1), orch.output_budget.planned (< 1), orch.output_budget.minimum (< 1 or
// above planned), orch.output_budget.role (empty or duplicate role).
Result<RoleOutputPlan> planRoleOutputBudget(std::int64_t limit, const std::vector<RoleOutputRequest>& requests);
// [{role, planned, minimum?, enabled?}] -> requests; orch.output_budget.malformed for a wrong shape.
Result<std::vector<RoleOutputRequest>> roleOutputRequestsFromJson(const Json& roles);
// {schema, limit, total_granted, rest, roles:[{role, planned, minimum, granted, status, reason?}]}.
Json roleOutputPlanJson(const RoleOutputPlan& plan);
// "<role>: planned <p>, granted <g> (<status>)" or "... (<status>: <reason>)", plan order.
std::vector<std::string> roleOutputCard(const RoleOutputPlan& plan);

// Refusal codes of the guard (FailureKind::LimitExceeded; the inner provider is not called).
inline constexpr const char* kRoleOutputBadRequest = "budget.role_output_bad_request";
inline constexpr const char* kRoleOutputUnknownRole = "budget.role_output_unknown_role";
inline constexpr const char* kRoleOutputSkipped = "budget.role_output_skipped";
inline constexpr const char* kRoleOutputOverGrant = "budget.role_output_over_grant";
inline constexpr const char* kRoleOutputExhausted = "budget.role_output_exhausted";

class RoleOutputBudgetProvider final : public mg::ai::ModelProvider {
public:
    RoleOutputBudgetProvider(mg::ai::ModelProvider& inner, const RoleOutputPlan& plan);
    std::string name() const override { return inner_.name(); }
    bool isMock() const override { return inner_.isMock(); }
    mg::ai::ProviderCapabilities capabilities() const override { return inner_.capabilities(); }
    // Thread-safe: the check and the reservation are one step under the mutex; the inner send runs outside it. MG-4314: a
    // request that the privacy step would refuse (a text that is too long) is refused before the reservation.
    mg::ai::StructuredResponse send(const mg::ai::StructuredRequest& req) override;
    std::optional<mg::ai::ProviderFailure> refusalBeforeSend(const mg::ai::StructuredRequest& req) const override {  // MG-4314
        return inner_.refusalBeforeSend(req);
    }
    void cancel() override { inner_.cancel(); }
    void resetCancel() override { inner_.resetCancel(); }
    bool sharesTrackNames() const override { return inner_.sharesTrackNames(); }
    // The role's grant less its reservations; 0 for an unknown or skipped role.
    std::int64_t remaining(const std::string& role) const;
    int sent() const;

private:
    struct Slot {
        std::int64_t granted = 0;
        std::int64_t reserved = 0;
        bool skipped = false;
    };
    mg::ai::ModelProvider& inner_;
    std::map<std::string, Slot> slots_;
    mutable std::mutex mutex_;
    int sent_ = 0;
};

}  // namespace mg::orch
