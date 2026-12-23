// Role routing (MG-484): see include/midigenesis/orchestration/routing.h. No Qt, no network.
#include "midigenesis/orchestration/routing.h"

#include <cctype>
#include <optional>

#include "midigenesis/ai/privacy.h"
#include "midigenesis/orchestration/role.h"

namespace mg::orch {

namespace {

Error err(std::string code, std::string message) { return Error{std::move(code), std::move(message)}; }

bool validProfileId(std::string_view id) {
    if (id.size() != 19 || id.substr(0, 3) != "pp_") return false;
    for (char c : id.substr(3))
        if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'))) return false;
    return true;
}
bool validTaskId(std::string_view id) {
    if (id.empty() || id.size() > kMaxTaskIdLength) return false;
    for (char c : id)
        if (!(std::isalnum(static_cast<unsigned char>(c)) || c == '.' || c == '_' || c == ':' || c == '-')) return false;
    return true;
}
std::optional<Error> checkTarget(const RouteTarget& t) {
    if (!t.offline && !validProfileId(t.profileId)) return err("routing.profile_id", "a route names offline or a provider profile id (pp_ + 16 hex)");
    return std::nullopt;
}

Json targetToJson(const RouteTarget& t) {
    Json j = Json::object();
    if (t.offline) j["offline"] = true;
    else j["profile"] = t.profileId;
    return j;
}
Result<RouteTarget> targetFromJson(const Json& j) {
    if (!j.isObject()) return err("routing.json", "a route must be a JSON object");
    if (j["offline"].asBool(false) && !j.contains("profile")) return RouteTarget::off();
    if (j["profile"].isString()) return RouteTarget::profile(j["profile"].asString());
    return err("routing.json", "a route is {\"offline\":true} or {\"profile\":\"pp_...\"}");
}

ai::StructuredResponse failure(ai::FailureKind kind, const std::string& code, const std::string& message) {
    ai::StructuredResponse r;
    r.ok = false;
    r.failure = ai::makeFailure(kind, code, message);
    r.failure.retryable = false;
    return r;
}

}  // namespace

std::string routeSourceName(RouteSource s) {
    switch (s) {
        case RouteSource::Default: return "default";
        case RouteSource::Role: return "role";
        case RouteSource::Task: return "task";
    }
    return "default";
}

// ---------------- table ----------------
Result<bool> RoutingTable::setDefault(RouteTarget t) {
    if (auto e = checkTarget(t)) return *e;
    default_ = std::move(t);
    return true;
}

Result<bool> RoutingTable::setRole(std::string_view roleId, RouteTarget t) {
    const RoleProfile* role = findRoleProfile(roleId);
    if (!role) return err("routing.unknown_role", "unknown composer role '" + std::string(roleId) + "'");
    if (auto e = checkTarget(t)) return *e;
    if (!t.offline && !role->mayUseProvider)
        return err("routing.role_offline_only", "the role '" + role->id + "' never consults a model provider; it can only run offline");
    roles_[std::string(roleId)] = std::move(t);
    return true;
}
void RoutingTable::clearRole(std::string_view roleId) {
    if (auto it = roles_.find(roleId); it != roles_.end()) roles_.erase(it);
}

Result<bool> RoutingTable::setTask(std::string_view taskId, RouteTarget t) {
    if (!validTaskId(taskId)) return err("routing.task_id", "task ids are 1-128 characters of letters, digits and . _ : -");
    if (auto e = checkTarget(t)) return *e;
    if (tasks_.find(taskId) == tasks_.end() && tasks_.size() >= kMaxTaskOverrides)
        return err("routing.too_many", "at most 1024 task overrides are kept");
    tasks_[std::string(taskId)] = std::move(t);
    return true;
}
void RoutingTable::clearTask(std::string_view taskId) {
    if (auto it = tasks_.find(taskId); it != tasks_.end()) tasks_.erase(it);
}

Result<RoutingTable::Selection> RoutingTable::select(std::string_view roleId, std::string_view taskId) const {
    const RoleProfile* role = findRoleProfile(roleId);
    if (!role) return err("routing.unknown_role", "unknown composer role '" + std::string(roleId) + "'");
    Selection s;
    if (auto t = tasks_.find(taskId); !taskId.empty() && t != tasks_.end()) {
        s.target = t->second;
        s.source = RouteSource::Task;
    } else if (auto r = roles_.find(roleId); r != roles_.end()) {
        s.target = r->second;
        s.source = RouteSource::Role;
    } else {
        s.target = default_;
        s.source = RouteSource::Default;
    }
    if (!role->mayUseProvider) s.target = RouteTarget::off();  // offline-only roles never route to a provider
    return s;
}

Json RoutingTable::toJson() const {
    Json roles = Json::object(), tasks = Json::object();
    for (const auto& [k, v] : roles_) roles[k] = targetToJson(v);
    for (const auto& [k, v] : tasks_) tasks[k] = targetToJson(v);
    Json j = Json::object();
    j["version"] = kRoutingFormatVersion;
    j["default"] = targetToJson(default_);
    j["roles"] = roles;
    j["tasks"] = tasks;
    return j;
}

Result<RoutingTable> RoutingTable::fromJson(const Json& j) {
    if (!j.isObject() || j["version"].asInt(-1) != kRoutingFormatVersion) return err("routing.json", "unsupported routing table format");
    RoutingTable t;
    if (j.contains("default")) {
        auto d = targetFromJson(j["default"]);
        if (!d) return d.error();
        if (auto s = t.setDefault(d.value()); !s) return s.error();
    }
    for (const char* section : {"roles", "tasks"}) {
        const Json& m = j[section];
        if (m.isNull()) continue;
        if (!m.isObject()) return err("routing.json", std::string("'") + section + "' must be an object");
        if (m.size() > kMaxTaskOverrides) return err("routing.too_many", "too many routes");
        for (const auto& [k, v] : m.asObject()) {
            auto target = targetFromJson(v);
            if (!target) return target.error();
            auto s = std::string(section) == "roles" ? t.setRole(k, target.value()) : t.setTask(k, target.value());
            if (!s) return s.error();
        }
    }
    return t;
}

// ---------------- dispatch ----------------
Json dispatchRecordToJson(const DispatchRecord& r) {
    Json j = Json::object();
    j["role"] = r.role;
    j["task"] = r.task;
    j["source"] = routeSourceName(r.source);
    j["offline"] = r.offline;
    j["profileId"] = r.profileId;
    j["origin"] = r.origin;  // MG-2579
    j["kind"] = ai::providerKindName(r.kind);
    j["requestedModel"] = r.requestedModel;
    j["responseModel"] = r.responseModel;
    j["provider"] = r.providerName;
    j["mock"] = r.mock;
    j["sent"] = r.sent;
    j["ok"] = r.ok;
    j["failureCode"] = r.failureCode;
    j["message"] = r.message;
    return j;
}

RoutedDispatcher::RoutedDispatcher(const RoutingTable& table, const ai::ProviderProfileRegistry& registry, AvailabilityCheck availability,
                                   ProviderLookup lookup)
    : table_(table), registry_(registry), availability_(std::move(availability)), lookup_(std::move(lookup)) {}

DispatchResult RoutedDispatcher::dispatch(std::string_view roleId, std::string_view taskId, ai::StructuredRequest req) {
    DispatchResult out;
    DispatchRecord& rec = out.record;
    rec.role = std::string(roleId);
    rec.task = std::string(taskId);
    auto finish = [&](ai::FailureKind kind, const std::string& code, const std::string& message) {
        out.response = failure(kind, code, message);
        rec.failureCode = code;
        rec.message = message;
        records_.push_back(rec);
        return out;
    };
    auto sel = table_.select(roleId, taskId);
    if (!sel) return finish(ai::FailureKind::Unsupported, sel.error().code, sel.error().message);
    rec.source = sel.value().source;
    const RouteTarget& target = sel.value().target;
    if (target.offline) {
        rec.offline = true;
        return finish(ai::FailureKind::Offline, "routing.offline", "routed offline: run the native algorithms; nothing was sent");
    }
    rec.offline = false;
    rec.profileId = target.profileId;
    const ai::ProviderProfile* profile = registry_.find(target.profileId);
    if (!profile) {
        const std::string msg = "Provider profile " + target.profileId +
                                " is not configured on this computer. Configure its provider and model in the Provider studio, or assign "
                                "this role to another provider or to offline; nothing was sent and no other provider was used.";
        return finish(ai::FailureKind::Unsupported, "routing.profile_missing", msg);
    }
    rec.origin = profile->origin;  // MG-2579: which server receives the brief
    rec.kind = profile->kind;
    rec.requestedModel = profile->model;
    const ProfileAvailability avail = availability_ ? availability_(*profile) : ProfileAvailability{false, "no availability check was supplied"};
    if (!avail.available)
        return finish(ai::FailureKind::Unsupported, "routing.profile_unavailable",
                      "the chosen provider profile " + profile->id + " (" + ai::providerKindName(profile->kind) + ", model " + profile->model +
                          ") is unavailable: " + (avail.reason.empty() ? std::string("not available") : avail.reason) +
                          "; nothing was sent and no other provider was used");
    ai::ModelProvider* provider = lookup_ ? lookup_(*profile) : nullptr;
    if (!provider)
        return finish(ai::FailureKind::Unsupported, "routing.provider_missing",
                      "no provider is available for profile " + profile->id + "; nothing was sent and no other provider was used");
    rec.providerName = provider->name();
    rec.mock = provider->isMock();
    req.model = profile->model;  // the profile's model is the user's choice
    rec.sent = true;
    out.response = provider->send(req);
    rec.ok = out.response.ok;
    if (!rec.ok && out.response.failure.code == ai::kPrivacyTextTooLong) rec.sent = false;  // MG-4314: refused before the send
    rec.responseModel = out.response.model;
    if (!out.response.ok) {
        rec.failureCode = out.response.failure.code;
        rec.message = out.response.failure.message;
    }
    records_.push_back(rec);
    return out;
}

}  // namespace mg::orch
