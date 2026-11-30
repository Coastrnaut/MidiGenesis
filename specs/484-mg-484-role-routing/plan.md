# Implementation Plan: MG-484 Role routing

**Branch**: worktree branch (spec dir `484-mg-484-role-routing`) | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

**Dependency divergence**: The predecessor MG-483 is done in this branch. MG-481 is pending. All three are moved forward as P0 provider-pipeline prerequisites. The task DAG (MG-357+) is not present yet; the dispatcher is the contract it will call.

## Summary

Qt-free contracts in `include/midigenesis/orchestration/routing.h` and `src/orchestration/routing.cpp` (mg_core, which ADR 0003 keeps free of transport and Qt):

- `RouteTarget`
- `RoutingTable`: default, role and task levels, validated against `builtinRoleProfiles()` and `mayUseProvider`
- `resolveRoute`: precedence, plus the profile lookup in the MG-483 registry
- `RoutedDispatcher`: availability check, a caller-supplied provider lookup per profile, model substitution, `DispatchRecord`
- JSON round trip

The Qt layer persists the table in QSettings `routing/json` (version 1) in `src/qt/provider_profiles.cpp`, the same adapter as MG-483. `MainWindow` loads it and exposes `routingTable()` and `providerProfiles()`.

## Technical Context

**Language/Version**: C++20 MSVC /W4 /WX
**Dependencies**: mg_core (orchestration role profiles, ai provider contract and MG-483 profiles); Qt Core only in the adapter
**Testing**: `tests/unit/test_role_routing.cpp` (mock `ScriptedModelProvider` per profile), `tests/core_standalone/provider_routing_check.cpp` (Qt-free), `tests/qt/test_provider_profiles_store.cpp` (routing persistence), `tests/gui/test_provider_entrypoints.cpp` (MainWindow exposes the loaded table)
**Constraints**: no network, no provider construction in core (FR-008); no silent fallback

## Constitution Check

- II/III: core-only routing; no transport; no hidden fallback. Pass.
- Studio 2.0 "Provider is selected per role, common consent/security/budget pipeline": providers come from MG-482 chains supplied by the caller. Pass.
- V: tests first with a red-phase log. Planned.

## Design

```cpp
namespace mg::orch {
struct RouteTarget { bool offline = true; std::string profileId; static RouteTarget off(); static RouteTarget profile(std::string id); };
enum class RouteSource { Default, Role, Task };
class RoutingTable {
  Result<bool> setDefault(RouteTarget);
  Result<bool> setRole(std::string_view roleId, RouteTarget);   // routing.unknown_role, routing.role_offline_only, routing.profile_id
  void clearRole(std::string_view roleId);
  Result<bool> setTask(std::string_view taskId, RouteTarget);   // routing.task_id, routing.too_many
  void clearTask(std::string_view taskId);
  struct Selection { RouteTarget target; RouteSource source; };
  Result<Selection> select(std::string_view roleId, std::string_view taskId) const;  // routing.unknown_role
  Json toJson() const; static Result<RoutingTable> fromJson(const Json&);
};
struct ProfileAvailability { bool available = false; std::string reason; };
using AvailabilityCheck = std::function<ProfileAvailability(const ai::ProviderProfile&)>;
using ProviderLookup = std::function<ai::ModelProvider*(const ai::ProviderProfile&)>;
struct DispatchRecord { std::string role, task; RouteSource source; bool offline; std::string profileId; ai::ProviderKind kind;
                        std::string requestedModel, responseModel, providerName; bool mock = false; bool sent = false; bool ok = false;
                        std::string failureCode, message; };
Json dispatchRecordToJson(const DispatchRecord&);
struct DispatchResult { ai::StructuredResponse response; DispatchRecord record; };
class RoutedDispatcher {
  RoutedDispatcher(const RoutingTable&, const ai::ProviderProfileRegistry&, AvailabilityCheck, ProviderLookup);
  DispatchResult dispatch(std::string_view roleId, std::string_view taskId, ai::StructuredRequest req);
  const std::vector<DispatchRecord>& records() const;
};
}
```

### Failure codes
- `routing.offline` (kind Offline: nothing sent; the caller runs algorithms)
- `routing.profile_missing` (message from `describeMissingProfile`)
- `routing.profile_unavailable` (the reason from availability; also used when there is no availability check)
- `routing.provider_missing` (the lookup returned null)
- `routing.unknown_role`

Failures use `FailureKind::Offline` or `Unsupported`, never retryable. They are never substituted.

Offline-only roles (`mayUseProvider == false`: revision_specialist, reviewer, coordinator) resolve offline whatever the default says. Explicit provider targets on them are refused.

## Project Structure

```text
include/midigenesis/orchestration/routing.h, src/orchestration/routing.cpp
include/midigenesis/qt/provider_profiles.h, src/qt/provider_profiles.cpp (load/saveRoutingTable)
src/gui/mainwindow.{h,cpp}  (load on construction; routingTable(), providerProfiles())
tests/unit/test_role_routing.cpp, tests/core_standalone/provider_routing_check.cpp, tests/qt/test_provider_profiles_store.cpp
```

## Complexity Tracking

None.
