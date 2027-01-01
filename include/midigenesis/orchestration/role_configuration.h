#pragma once
// Per-role configuration (MG-479). Contract: specs/479-mg-479-per-role-configuration/contracts/role-configuration.md.
// For one song, the person chooses per role (one of the 20 role profiles) the provider profile it uses (offline or an
// MG-483 profile: one exact provider and model, no secret), the budget of one of its tasks (provider requests, output
// tokens per request) and its optional settings (whether its curated MCP tools are offered, MG-361). Role capability
// is validated (roles that never consult a provider are offline only; the profile must be configured on this computer;
// tools need a curated set and a profile with tool use), consent is decided by the MG-486 rule and must be confirmed
// by the person before a configuration that needs it is stored, and the preview states that only this role changes:
// the per-user default and routing, the other roles and every existing task stay as they are. Configurations are
// append-only, versioned role.config events in the song workspace (profile references only). Applying a configuration
// to a session is a separate, explicit step through the existing person-only provider handoff (MG-461: preview of every
// task, consent recheck for a provider target, MG-485 session budget check, MG-494 reassignment). Nothing here contacts
// a provider. Part of mg_core: no Qt, no network.
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <map>
#include <vector>

#include "midigenesis/ai/consent_policy.h"
#include "midigenesis/ai/provider_profile.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/orchestration/coordinator.h"
#include "midigenesis/orchestration/role.h"
#include "midigenesis/orchestration/session_service.h"
#include "midigenesis/workspace/service.h"

namespace mg::orch {

inline constexpr const char* kRoleConfigEvent = "role.config";
inline constexpr const char* kRoleConfigAppliedEvent = "role.config.applied";
inline constexpr const char* kRoleConfigSchema = "mg.role.config/1";
inline constexpr const char* kRoleConfigAppliedSchema = "mg.role.config.applied/1";
inline constexpr int kMaxRoleTaskRequests = 20;
inline constexpr int kMinRoleOutputTokens = 256;
inline constexpr int kMaxRoleOutputTokens = 32768;
inline constexpr int kMaxLoopInputMultiple = 64;  // MG-1375

struct RoleTaskBudget {
    int maxRequests = 0;      // provider requests per task, 0..20 (0 for offline)
    int maxOutputTokens = 0;  // per request: 0 = role default, else 256..32768
    // MG-1375: how many times the input of its first request a tool loop of the role may use in all: 0 = no limit, else 1..64;
    // 0 for offline. JSON budget.maxLoopInputMultiple, written only when it isn't 0.
    int maxLoopInputMultiple = 0;
    bool operator==(const RoleTaskBudget&) const = default;
};
struct RoleSettings {
    bool toolsEnabled = false;  // the role's curated MCP tools are offered (propose-only)
    bool operator==(const RoleSettings&) const = default;
};
struct RoleConfiguration {
    std::string role;
    std::string providerProfile = "offline";  // "offline" or "pp_" + 16 hex
    std::string model;                        // the profile's model ("" offline)
    RoleTaskBudget budget;
    RoleSettings settings;
    bool operator==(const RoleConfiguration&) const = default;
};
// The configuration a role has without any stored record: offline, no requests, tools off.
RoleConfiguration defaultRoleConfiguration(std::string_view role);

struct RoleConsentRecord {
    bool required = false;
    bool confirmed = false;
    bool operator==(const RoleConsentRecord&) const = default;
};
struct StoredRoleConfiguration {
    RoleConfiguration config;
    std::uint32_t version = 0;
    std::string actor;   // "user"
    std::string reason;
    RoleConsentRecord consent;
    ws::UtcTime at;
};

struct RoleConfigProblem {
    std::string code;  // orch.roleconfig.*
    std::string message;
};
struct RoleConfigPreview {
    std::vector<RoleConfigProblem> problems;
    bool consentRequired = false;
    std::string consentStatement;         // what would leave the computer (empty when no consent is needed)
    std::vector<std::string> statements;  // what changes and what stays
    bool unchanged = false;               // equal to the current configuration
    bool ok() const { return problems.empty(); }
    std::string text() const;
};
RoleConfigPreview previewRoleConfiguration(const RoleConfiguration& config, const std::optional<StoredRoleConfiguration>& current,
                                           const ai::ProviderProfileRegistry& registry, const ai::ConsentPolicy& policy);

// {"role","providerProfile","model","budget":{"maxRequests","maxOutputTokens"},"settings":{"toolsEnabled"}}
Json roleConfigurationToJson(const RoleConfiguration& c);
// orch.roleconfig.json (shape, or a key that looks like a secret)
Result<RoleConfiguration> roleConfigurationFromJson(const Json& j);
// The per-task provider budget a run reads through runLimitsFor (maxCalls = maxRequests; maxOutputTokens when set).
ProviderBudget roleProviderBudget(const RoleConfiguration& c);
// MG-1375: role id -> input-growth multiple, for the roles that have one (RoleToolPolicy::inputMultiples).
std::map<std::string, int> roleInputMultiples(const std::vector<StoredRoleConfiguration>& saved);

// MG-1313: the saved settings of the roles as a run with the AI `connection` (its provider profile id; "" = unknown) applies them.
// A role is offline when it is saved as offline, with 0 requests, or with another AI. Nothing is ever sent to that other AI.
// `model`: the name of the run's model ("" = unknown); it only makes the reason clearer.
RoleRunLimits runLimitsFor(const std::vector<StoredRoleConfiguration>& stored, std::string_view connection, std::string_view model = {});
// MG-1313: adds the roles of the session `session` that the person handed to offline and that no later handoff gave an AI again.
Status addHandedOffline(ws::WorkspaceStore& store, const ws::SessionId& session, RoleRunLimits& limits);
// The stricter of both for each role: what held at the start of a run, and what the person has saved since.
RoleRunLimits stricterLimits(RoleRunLimits a, const RoleRunLimits& b);
// "set to offline" and so on, for the reason of an offline role.
std::string roleOfflineText(const RoleRunLimit& limit);
// "Lead composer (set to offline)", one per offline role among `roles`, in their order; empty when none is.
std::string offlineRolesText(const RoleRunLimits& limits, const std::vector<std::string>& roles);

class RoleConfigService {
public:
    using Clock = std::function<ws::UtcTime()>;
    explicit RoleConfigService(ws::WorkspaceStore& store, ws::IdGenerator& ids = ws::processIdGenerator(), Clock clock = {});

    Result<std::optional<StoredRoleConfiguration>> current(std::string_view role);
    Result<std::vector<StoredRoleConfiguration>> history(std::string_view role);  // version order
    Result<std::vector<StoredRoleConfiguration>> all();                          // current per configured role, profile order
    // expectedVersion = the version the person saw (0 = none yet). Errors: orch.roleconfig.actor, ws.store.read_only,
    // orch.roleconfig.stale, orch.roleconfig.invalid (first preview problem), orch.roleconfig.consent,
    // orch.roleconfig.reason, ws.store.*. Identical configuration: nothing stored, current returned.
    Result<StoredRoleConfiguration> save(const RoleConfiguration& config, std::uint32_t expectedVersion, const TaskActor& actor, bool consentConfirmed,
                                         const ai::ProviderProfileRegistry& registry, const ai::ConsentPolicy& policy, std::string reason = {});

private:
    ws::WorkspaceStore* store_;
    ws::IdGenerator* ids_;
    Clock clock_;
};

struct RoleApplyEntry {
    ws::TaskId task;
    std::string key;
    TaskState state = TaskState::Queued;
    std::string fromProfile, toProfile;
    bool change = false;
    std::string reason;  // why it changes or why it keeps its provider (from the handoff preview)
};
struct RoleApplyPlan {
    std::string role;
    std::uint32_t version = 0;
    std::vector<RoleApplyEntry> entries;  // the role's tasks in queue order
    bool consentRequired = false;         // the handoff's consent gate (any provider target)
    bool budgetSufficient = true;
    std::string budgetText;
    std::size_t changes() const;
    std::string text() const;
};
// The MG-461 handoff preview of moving the role's tasks to the configuration's profile. Errors: orch.handoff.*,
// orch.session.*, ws.*.
Result<RoleApplyPlan> planRoleApply(ws::WorkspaceService& song, SessionService& sessions, const ws::SessionId& session, const RoleConfiguration& config,
                                    const std::string& budgetLabel);

class RoleConfigApplier {
public:
    using Clock = std::function<ws::UtcTime()>;
    RoleConfigApplier(ws::WorkspaceService& song, SessionService& sessions, ws::IdGenerator& ids = ws::processIdGenerator(), Clock clock = {});
    // Errors: orch.roleconfig.actor, ws.store.read_only, orch.roleconfig.none, orch.roleconfig.stale,
    // orch.roleconfig.invalid, then the MG-461 applyHandoff errors (orch.handoff.consent, orch.handoff.budget, ...; tasks
    // already switched stay switched and are named), ws.store.*. A plan with no task to move switches nothing and still
    // records the request budget on the role's unfinished tasks already on that profile.
    Result<RoleApplyPlan> apply(const ws::SessionId& session, std::string_view role, std::uint32_t expectedVersion, const TaskActor& actor,
                                bool consentConfirmed, const ai::ProviderProfileRegistry& registry, const ai::ConsentPolicy& policy,
                                const std::string& budgetLabel);

private:
    ws::WorkspaceService* song_;
    SessionService* sessions_;
    ws::IdGenerator* ids_;
    Clock clock_;
};

}  // namespace mg::orch
