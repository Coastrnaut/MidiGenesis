#pragma once
// Role routing (MG-484). Part of mg_core (ADR 0003): no Qt, no transport, no provider construction. The musician picks,
// per composer role (the 20 built-in role profiles), offline (native algorithms) or a provider profile (MG-483: Claude,
// a local Qwen server, ...), with a default for unassigned roles and per-task overrides. Precedence: task > role >
// default. Roles whose contract says they never consult a provider always resolve offline. The dispatcher sends a
// role task only to the provider the caller supplies for exactly the resolved profile (chains from the MG-482 factory),
// with that profile's model, and records what was used. A missing or unavailable choice fails with a reason: nothing is
// sent and no other provider (remote or offline) is substituted.
#include <cstddef>
#include <functional>
#include <map>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/ai/provider.h"
#include "midigenesis/ai/provider_profile.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"

namespace mg::orch {

inline constexpr std::size_t kMaxTaskOverrides = 1024;
inline constexpr std::size_t kMaxTaskIdLength = 128;
inline constexpr int kRoutingFormatVersion = 1;

struct RouteTarget {
    bool offline = true;
    std::string profileId;  // "pp_..." when not offline
    static RouteTarget off() { return RouteTarget{}; }
    static RouteTarget profile(std::string id) { return RouteTarget{false, std::move(id)}; }
};

enum class RouteSource { Default, Role, Task };
std::string routeSourceName(RouteSource s);  // default | role | task

class RoutingTable {
public:
    // Codes: routing.profile_id (not "pp_" + 16 lowercase hex), routing.unknown_role, routing.role_offline_only,
    // routing.task_id ([A-Za-z0-9._:-]{1,128}), routing.too_many (more than 1024 task overrides).
    Result<bool> setDefault(RouteTarget t);
    Result<bool> setRole(std::string_view roleId, RouteTarget t);
    void clearRole(std::string_view roleId);
    Result<bool> setTask(std::string_view taskId, RouteTarget t);
    void clearTask(std::string_view taskId);

    struct Selection {
        RouteTarget target;
        RouteSource source = RouteSource::Default;
    };
    Result<Selection> select(std::string_view roleId, std::string_view taskId) const;  // routing.unknown_role

    const RouteTarget& defaultTarget() const { return default_; }
    const std::map<std::string, RouteTarget, std::less<>>& roles() const { return roles_; }
    const std::map<std::string, RouteTarget, std::less<>>& tasks() const { return tasks_; }

    // {"version":1,"default":{"offline":true}|{"profile":"pp_..."},"roles":{...},"tasks":{...}}; import is all or nothing.
    Json toJson() const;
    static Result<RoutingTable> fromJson(const Json& j);

private:
    RouteTarget default_;
    std::map<std::string, RouteTarget, std::less<>> roles_;
    std::map<std::string, RouteTarget, std::less<>> tasks_;
};

struct ProfileAvailability {
    bool available = false;
    std::string reason;  // why not, e.g. "consent declined", "not configured"
};
// Decided by the caller (configuration, gates, consent); the core never probes a network.
using AvailabilityCheck = std::function<ProfileAvailability(const ai::ProviderProfile&)>;
// The provider for exactly this profile (an MG-482 factory chain) or null when none is supplied.
using ProviderLookup = std::function<ai::ModelProvider*(const ai::ProviderProfile&)>;

struct DispatchRecord {
    std::string role;
    std::string task;
    RouteSource source = RouteSource::Default;
    bool offline = true;
    std::string profileId;
    std::string origin;  // MG-2579: the found profile's canonical origin (the server that received it); "" offline or not found
    ai::ProviderKind kind = ai::ProviderKind::Offline;
    std::string requestedModel;  // the profile's model (sent)
    std::string responseModel;   // as reported by the provider
    std::string providerName;
    bool mock = false;
    bool sent = false;  // handed to a provider
    bool ok = false;
    std::string failureCode;
    std::string message;
};
Json dispatchRecordToJson(const DispatchRecord& r);  // no prompt text, no secrets

struct DispatchResult {
    ai::StructuredResponse response;
    DispatchRecord record;
};

class RoutedDispatcher {
public:
    // The table and registry must outlive the dispatcher. An empty availability check counts as "unavailable".
    RoutedDispatcher(const RoutingTable& table, const ai::ProviderProfileRegistry& registry, AvailabilityCheck availability, ProviderLookup lookup);
    // Codes: routing.offline (kind offline), routing.unknown_role, routing.profile_missing, routing.profile_unavailable,
    // routing.provider_missing; never retryable, never substituted. On success the response is the provider's.
    DispatchResult dispatch(std::string_view roleId, std::string_view taskId, ai::StructuredRequest req);
    const std::vector<DispatchRecord>& records() const { return records_; }

private:
    const RoutingTable& table_;
    const ai::ProviderProfileRegistry& registry_;
    AvailabilityCheck availability_;
    ProviderLookup lookup_;
    std::vector<DispatchRecord> records_;
};

}  // namespace mg::orch
