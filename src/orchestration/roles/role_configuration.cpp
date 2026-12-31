// Per-role configuration (MG-479). Contract: specs/479-mg-479-per-role-configuration/contracts/role-configuration.md.
#include "midigenesis/orchestration/role_configuration.h"

#include <algorithm>
#include <cctype>
#include <utility>

#include "midigenesis/orchestration/role_tools.h"
#include "midigenesis/orchestration/provider_handoff.h"
#include "midigenesis/orchestration/task_assignment.h"

namespace mg::orch {

namespace {

Error fail(const char* code, std::string message) { return Error{code, std::move(message)}; }

// Role configurations are song-level records: subject = the workspace id (events.subject holds 40-character ids).
Result<std::string> songSubject(ws::StoreReader& r) {
    auto w = r.workspace();
    if (!w.ok()) return w.error();
    if (!w.value()) return Error{"orch.roleconfig.corrupt", "the workspace record is missing"};
    return w.value()->id.str();
}

std::string titleOf(std::string_view role) {
    const auto* p = findRoleProfile(role);
    return p ? p->title : std::string(role);
}

bool secretLike(std::string_view key) {
    std::string k(key);
    std::transform(k.begin(), k.end(), k.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    for (const char* w : {"secret", "password", "authorization", "credential"})
        if (k.find(w) != std::string::npos) return true;
    auto endsWith = [&](std::string_view suffix) { return k.size() >= suffix.size() && k.compare(k.size() - suffix.size(), suffix.size(), suffix) == 0; };
    return endsWith("key") || endsWith("token");  // apiKey, api_key, accessToken; not maxOutputTokens
}

bool keysOk(const Json& j, std::initializer_list<const char*> allowed) {
    if (!j.isObject()) return false;
    for (const auto& [k, v] : j.asObject()) {
        (void)v;
        if (secretLike(k)) return false;
        if (std::find_if(allowed.begin(), allowed.end(), [&](const char* a) { return k == a; }) == allowed.end()) return false;
    }
    return true;
}

std::string profileWords(const ai::ProviderProfile& p) {
    const std::string name = p.label.empty() ? ai::providerKindName(p.kind) : p.label;
    return name + " (" + ai::providerKindName(p.kind) + (p.origin.empty() ? std::string() : " at " + p.origin) + ", model " + p.model + ")";
}

Result<StoredRoleConfiguration> storedFrom(const ws::EventRecord& e) {
    auto j = Json::parse(e.payload);
    if (!j.ok() || j.value()["schema"].asString() != kRoleConfigSchema) return fail("orch.roleconfig.corrupt", "unreadable role configuration record");
    const Json& p = j.value();
    auto c = roleConfigurationFromJson(p["config"]);
    if (!c.ok()) return fail("orch.roleconfig.corrupt", c.error().message);
    StoredRoleConfiguration s;
    s.config = c.value();
    s.version = static_cast<std::uint32_t>(p["version"].asInt());
    s.actor = p["actor"].asString();
    s.reason = p["reason"].asString();
    s.consent.required = p["consent"]["required"].asBool();
    s.consent.confirmed = p["consent"]["confirmed"].asBool();
    s.at = e.createdAt;
    return s;
}

Result<std::vector<StoredRoleConfiguration>> historyFrom(ws::StoreReader& r, std::string_view role) {
    auto subject = songSubject(r);
    if (!subject.ok()) return subject.error();
    auto evs = r.eventsFor(subject.value());
    if (!evs.ok()) return evs.error();
    std::vector<StoredRoleConfiguration> out;
    for (const auto& e : evs.value()) {
        if (e.kind != kRoleConfigEvent) continue;
        auto s = storedFrom(e);
        if (!s.ok()) return s.error();
        if (s.value().config.role != role) continue;
        out.push_back(std::move(s).take());
    }
    std::stable_sort(out.begin(), out.end(), [](const auto& a, const auto& b) { return a.version < b.version; });
    return out;
}

bool reassignable(TaskState s) {
    return s == TaskState::Queued || s == TaskState::Ready || s == TaskState::Failed || s == TaskState::Interrupted;
}

[[maybe_unused]] std::string stateWords(TaskState s) {
    switch (s) {
        case TaskState::WaitingApproval: return "waiting for approval";
        case TaskState::Uncertain: return "uncertain (a request may have been sent)";
        default: return std::string(taskStateName(s));
    }
}

}  // namespace

RoleConfiguration defaultRoleConfiguration(std::string_view role) {
    RoleConfiguration c;
    c.role = std::string(role);
    return c;
}

std::string RoleConfigPreview::text() const {
    std::string s;
    for (const auto& p : problems) s += "Problem: " + p.message + " (" + p.code + ")\n";
    if (unchanged) s += "This is the current configuration; saving stores nothing.\n";
    if (consentRequired) s += "Consent needed: " + consentStatement + "\n";
    for (const auto& st : statements) s += st + "\n";
    return s;
}

RoleConfigPreview previewRoleConfiguration(const RoleConfiguration& c, const std::optional<StoredRoleConfiguration>& current,
                                           const ai::ProviderProfileRegistry& registry, const ai::ConsentPolicy& policy) {
    RoleConfigPreview pv;
    auto problem = [&](const char* code, std::string msg) { pv.problems.push_back({code, std::move(msg)}); };
    const RoleProfile* role = findRoleProfile(c.role);
    const bool offline = c.providerProfile == kOfflineProfile;
    const ai::ProviderProfile* profile = offline ? nullptr : registry.find(c.providerProfile);
    if (!role) problem("orch.roleconfig.role", "'" + c.role + "' is not one of the 20 role profiles");
    if (!offline && role && !role->mayUseProvider)
        problem("orch.roleconfig.offline_only", role->title + " never consults a provider; it can only use the native algorithms (offline)");
    if (!offline && !profile)
        problem("orch.roleconfig.profile_missing", "provider profile '" + c.providerProfile + "' is not configured on this computer; nothing is substituted");
    if (profile && c.model != profile->model)
        problem("orch.roleconfig.model", "the model must be the profile's model '" + profile->model + "'; choose another profile for another model");
    if (offline && !c.model.empty()) problem("orch.roleconfig.model", "the native algorithms have no model");
    if (c.budget.maxRequests < 0 || c.budget.maxRequests > kMaxRoleTaskRequests)
        problem("orch.roleconfig.budget", "provider requests per task must be 0.." + std::to_string(kMaxRoleTaskRequests));
    if (c.budget.maxOutputTokens != 0 && (c.budget.maxOutputTokens < kMinRoleOutputTokens || c.budget.maxOutputTokens > kMaxRoleOutputTokens))
        problem("orch.roleconfig.budget", "output tokens per request must be 0 (role default) or " + std::to_string(kMinRoleOutputTokens) + ".." +
                                              std::to_string(kMaxRoleOutputTokens));
    if (c.budget.maxLoopInputMultiple < 0 || c.budget.maxLoopInputMultiple > kMaxLoopInputMultiple)  // MG-1375
        problem("orch.roleconfig.budget", "the input limit of the role's tool loop must be 0 (no limit) or 1.." + std::to_string(kMaxLoopInputMultiple) +
                                              " times its first request");
    if (offline && (c.budget.maxRequests != 0 || c.budget.maxOutputTokens != 0 || c.budget.maxLoopInputMultiple != 0))
        problem("orch.roleconfig.budget", "the native algorithms use no provider requests; the budget must be 0");
    if (c.settings.toolsEnabled) {
        if (offline) problem("orch.roleconfig.tools", "tools are offered only to a provider; the native algorithms do not use them");
        else if (role && roleToolNames(c.role).empty()) problem("orch.roleconfig.tools", role->title + " has no curated musical tools");
        else if (profile && !profile->caps.toolUse) problem("orch.roleconfig.tools", "this provider profile is not configured for tool use");
    }
    if (profile) {
        pv.consentRequired = ai::consentRequired(profile->kind, profile->caps.remote, policy, ai::ProviderAction::Generate);
        if (pv.consentRequired)
            pv.consentStatement = "Tasks of " + titleOf(c.role) + " would send their minimized musical context (the task's bars, tracks and constraints" +
                                  std::string(c.settings.toolsEnabled ? ", plus the curated tool definitions and tool results" : "") + ") to " +
                                  profileWords(*profile) + ". Confirm that you agree before this is saved.";
    }
    pv.unchanged = current && current->config == c;
    const std::string title = titleOf(c.role);
    pv.statements.push_back("Only " + title + " changes, in this song only.");
    pv.statements.push_back("The default provider, the per-user routing and the other roles are not changed.");
    pv.statements.push_back("Existing tasks keep their provider until you apply this configuration to a session; nothing is sent by saving.");
    pv.statements.push_back(offline ? title + " will use the native algorithms (offline)."
                                    : title + " will use " + (profile ? profileWords(*profile) : c.providerProfile) + ", at most " +
                                          std::to_string(c.budget.maxRequests) + " provider request(s) per task" +
                                          (c.budget.maxLoopInputMultiple > 0  // MG-1375
                                               ? ", and in all at most " + std::to_string(c.budget.maxLoopInputMultiple) + " times the input of the first one"
                                               : std::string()) +
                                          (c.settings.toolsEnabled ? ", with its curated tools offered (propose only)." : ", without tools."));
    return pv;
}

Json roleConfigurationToJson(const RoleConfiguration& c) {
    Json j = Json::object();
    j["role"] = Json(c.role);
    j["providerProfile"] = Json(c.providerProfile);
    j["model"] = Json(c.model);
    Json b = Json::object();
    b["maxRequests"] = Json(c.budget.maxRequests);
    b["maxOutputTokens"] = Json(c.budget.maxOutputTokens);
    if (c.budget.maxLoopInputMultiple != 0) b["maxLoopInputMultiple"] = Json(c.budget.maxLoopInputMultiple);  // MG-1375
    j["budget"] = b;
    Json s = Json::object();
    s["toolsEnabled"] = Json(c.settings.toolsEnabled);
    j["settings"] = s;
    return j;
}

Result<RoleConfiguration> roleConfigurationFromJson(const Json& j) {
    if (!keysOk(j, {"role", "providerProfile", "model", "budget", "settings"}) || !keysOk(j["budget"], {"maxRequests", "maxOutputTokens", "maxLoopInputMultiple"}) ||
        !keysOk(j["settings"], {"toolsEnabled"}))
        return fail("orch.roleconfig.json", "not a role configuration (unknown or secret-looking keys)");
    if (!j["role"].isString() || !j["providerProfile"].isString() || !j["model"].isString() || !j["budget"]["maxRequests"].isInt() ||
        !j["budget"]["maxOutputTokens"].isInt() || !j["settings"]["toolsEnabled"].isBool() ||
        (j["budget"].contains("maxLoopInputMultiple") && !j["budget"]["maxLoopInputMultiple"].isInt()))
        return fail("orch.roleconfig.json", "role configuration fields have the wrong type");
    RoleConfiguration c;
    c.role = j["role"].asString();
    c.providerProfile = j["providerProfile"].asString();
    c.model = j["model"].asString();
    c.budget.maxRequests = static_cast<int>(j["budget"]["maxRequests"].asInt());
    c.budget.maxOutputTokens = static_cast<int>(j["budget"]["maxOutputTokens"].asInt());
    if (j["budget"].contains("maxLoopInputMultiple")) {  // MG-1375: a value outside the limits is no limit that could be kept
        const auto n = j["budget"]["maxLoopInputMultiple"].asInt();
        if (n < 0 || n > kMaxLoopInputMultiple) return fail("orch.roleconfig.json", "the input limit of the role's tool loop is out of range");
        c.budget.maxLoopInputMultiple = static_cast<int>(n);
    }
    c.settings.toolsEnabled = j["settings"]["toolsEnabled"].asBool();
    return c;
}

ProviderBudget roleProviderBudget(const RoleConfiguration& c) {
    ProviderBudget b;
    b.maxCalls = c.budget.maxRequests;
    if (c.budget.maxOutputTokens > 0) b.maxOutputTokens = c.budget.maxOutputTokens;
    b.maxLoopInputMultiple = c.budget.maxLoopInputMultiple;
    return b;
}

RoleRunLimits runLimitsFor(const std::vector<StoredRoleConfiguration>& stored, std::string_view connection, std::string_view model) {
    RoleRunLimits out;
    for (const auto& s : stored) {
        const RoleConfiguration& c = s.config;
        RoleRunLimit l;
        const ProviderBudget b = roleProviderBudget(c);
        l.maxRequests = b.maxCalls;
        l.maxOutputTokens = c.budget.maxOutputTokens > 0 ? b.maxOutputTokens : 0;
        if (c.providerProfile == kOfflineProfile) l.reason = kRoleOfflineSet;
        else if (l.maxRequests <= 0) l.reason = kRoleOfflineNoRequests;
        else if (c.providerProfile != connection) {
            l.reason = kRoleOfflineOtherAi;
            if (!c.model.empty() && !model.empty() && c.model != model) {  // FR-009
                l.reason = kRoleOfflineOtherModel;
                l.savedModel = c.model;
                l.runModel = model;
            }
        }
        l.offline = !l.reason.empty();
        out[c.role] = std::move(l);
    }
    return out;
}

Status addHandedOffline(ws::WorkspaceStore& store, const ws::SessionId& session, RoleRunLimits& limits) {
    auto approvals = handoffApprovals(store, session);
    if (!approvals.ok()) return approvals.error();
    if (approvals.value().empty()) return okStatus();
    auto view = SessionService(store).load(session);
    if (!view.ok()) return view.error();
    std::map<std::string, bool> moved;  // task -> its last handoff was to offline
    for (const auto& a : approvals.value())
        for (const auto& t : a.moved) moved[t.task.str()] = a.targetProfile == kOfflineProfile;
    for (const auto& t : view.value().tasks) {
        const auto it = moved.find(t.record.id.str());
        if (it == moved.end() || !it->second || t.state == TaskState::Succeeded || t.assignment.providerProfile != kOfflineProfile) continue;
        RoleRunLimit& l = limits[t.record.role];
        if (!l.offline) l.reason = kRoleOfflineHandedOver;
        l.offline = true;
    }
    return okStatus();
}

RoleRunLimits stricterLimits(RoleRunLimits a, const RoleRunLimits& b) {
    for (const auto& [role, y] : b) {
        const auto [it, added] = a.try_emplace(role, y);
        if (added) continue;
        RoleRunLimit& x = it->second;
        if (!x.offline && y.offline) {
            x.reason = y.reason;
            x.savedModel = y.savedModel;
            x.runModel = y.runModel;
        }
        x.offline = x.offline || y.offline;
        if (y.maxRequests >= 0) x.maxRequests = x.maxRequests >= 0 ? std::min(x.maxRequests, y.maxRequests) : y.maxRequests;
        if (y.maxOutputTokens > 0) x.maxOutputTokens = x.maxOutputTokens > 0 ? std::min(x.maxOutputTokens, y.maxOutputTokens) : y.maxOutputTokens;
    }
    return a;
}

std::string roleOfflineText(const RoleRunLimit& limit) {
    const std::string& why = limit.reason;
    if (why == kRoleOfflineOtherModel)  // research, 2026-12-25
        return "saved for " + limit.savedModel + "; this run uses " + limit.runModel + ". Choose the AI again in Role settings to use it";
    return why == kRoleOfflineNoRequests   ? "0 requests saved"
           : why == kRoleOfflineOtherAi    ? "saved with another AI"
           : why == kRoleOfflineHandedOver ? "its tasks were handed to offline"
                                           : "set to offline";
}

std::string offlineRolesText(const RoleRunLimits& limits, const std::vector<std::string>& roles) {
    std::string out;
    for (const auto& r : roles) {
        const auto it = limits.find(r);
        if (it == limits.end() || !it->second.offline) continue;
        out += (out.empty() ? "" : ", ") + titleOf(r) + " (" + roleOfflineText(it->second) + ")";
    }
    return out;
}

std::map<std::string, int> roleInputMultiples(const std::vector<StoredRoleConfiguration>& saved) {
    std::map<std::string, int> out;
    for (const auto& s : saved)
        if (const int n = roleProviderBudget(s.config).maxLoopInputMultiple; n > 0) out[s.config.role] = n;
    return out;
}

RoleConfigService::RoleConfigService(ws::WorkspaceStore& store, ws::IdGenerator& ids, Clock clock) : store_(&store), ids_(&ids), clock_(std::move(clock)) {}

Result<std::vector<StoredRoleConfiguration>> RoleConfigService::history(std::string_view role) {
    auto r = store_->read();
    if (!r.ok()) return r.error();
    return historyFrom(*r.value(), role);
}

Result<std::optional<StoredRoleConfiguration>> RoleConfigService::current(std::string_view role) {
    auto h = history(role);
    if (!h.ok()) return h.error();
    if (h.value().empty()) return std::optional<StoredRoleConfiguration>{};
    return std::optional<StoredRoleConfiguration>{h.value().back()};
}

Result<std::vector<StoredRoleConfiguration>> RoleConfigService::all() {
    std::vector<StoredRoleConfiguration> out;
    for (const auto& p : builtinRoleProfiles()) {
        auto c = current(p.id);
        if (!c.ok()) return c.error();
        if (c.value()) out.push_back(*c.value());
    }
    return out;
}

Result<StoredRoleConfiguration> RoleConfigService::save(const RoleConfiguration& config, std::uint32_t expectedVersion, const TaskActor& actor,
                                                        bool consentConfirmed, const ai::ProviderProfileRegistry& registry,
                                                        const ai::ConsentPolicy& policy, std::string reason) {
    if (actor.kind != TaskActorKind::User) return fail("orch.roleconfig.actor", "only the person can configure a role");
    if (store_->readOnly()) return fail("ws.store.read_only", "this song is open read-only in this window; role settings cannot be saved");
    if (auto s = checkTransitionReason(reason); !s.ok()) return fail("orch.roleconfig.reason", s.error().message);
    auto tx = store_->write();
    if (!tx.ok()) return tx.error();
    auto& t = *tx.value();
    auto h = historyFrom(t, config.role);
    if (!h.ok()) return h.error();
    const std::uint32_t currentVersion = h.value().empty() ? 0 : h.value().back().version;
    if (currentVersion != expectedVersion)
        return fail("orch.roleconfig.stale", "the role configuration changed since it was shown (now version " + std::to_string(currentVersion) + ")");
    std::optional<StoredRoleConfiguration> cur;
    if (!h.value().empty()) cur = h.value().back();
    const auto pv = previewRoleConfiguration(config, cur, registry, policy);
    if (!pv.ok()) return fail("orch.roleconfig.invalid", pv.problems.front().message + " (" + pv.problems.front().code + ")");
    if (pv.unchanged) return *cur;
    if (pv.consentRequired && !consentConfirmed) return fail("orch.roleconfig.consent", pv.consentStatement);
    StoredRoleConfiguration s;
    s.config = config;
    s.version = currentVersion + 1;
    s.actor = actor.label();
    s.reason = std::move(reason);
    s.consent = RoleConsentRecord{pv.consentRequired, pv.consentRequired && consentConfirmed};
    s.at = clock_ ? clock_() : ws::utcNow();
    Json p = Json::object();
    p["schema"] = Json(kRoleConfigSchema);
    p["version"] = Json(static_cast<std::int64_t>(s.version));
    p["config"] = roleConfigurationToJson(config);
    p["actor"] = Json(s.actor);
    p["reason"] = Json(s.reason);
    Json consent = Json::object();
    consent["required"] = Json(s.consent.required);
    consent["confirmed"] = Json(s.consent.confirmed);
    p["consent"] = consent;
    auto eid = ids_->next<ws::IdKind::Event>();
    if (!eid.ok()) return eid.error();
    auto subject = songSubject(t);
    if (!subject.ok()) return subject.error();
    if (auto st = t.appendEvent(ws::EventRecord{eid.value(), kRoleConfigEvent, subject.value(), p.dump(), s.at}); !st.ok()) return st.error();
    if (auto st = t.commit(); !st.ok()) return st.error();
    return s;
}

std::size_t RoleApplyPlan::changes() const {
    return static_cast<std::size_t>(std::count_if(entries.begin(), entries.end(), [](const RoleApplyEntry& e) { return e.change; }));
}

std::string RoleApplyPlan::text() const {
    std::string s = std::to_string(changes()) + " of " + std::to_string(entries.size()) + " task(s) of " + titleOf(role) + " would change provider.\n";
    for (const auto& e : entries) s += e.key + ": " + (e.change ? "changes " + e.fromProfile + " -> " + e.toProfile : "keeps " + e.fromProfile) + " (" + e.reason + ")\n";
    if (!budgetText.empty()) s += "Budget: " + budgetText + "\n";
    return s;
}

Result<RoleApplyPlan> planRoleApply(ws::WorkspaceService& song, SessionService& sessions, const ws::SessionId& session, const RoleConfiguration& config,
                                    const std::string& budgetLabel) {
    HandoffScope scope{session, config.role, {}};
    HandoffTarget target;
    target.profile = config.providerProfile;
    target.model = config.model;
    auto pv = previewHandoff(song, sessions, scope, target, budgetLabel);
    if (!pv.ok()) return pv.error();
    RoleApplyPlan plan;
    plan.role = config.role;
    plan.consentRequired = pv.value().consentRequired;
    plan.budgetSufficient = pv.value().budget.sufficient;
    plan.budgetText = pv.value().budget.text;
    for (const auto& t : pv.value().tasks) {
        if (t.role != config.role) continue;
        RoleApplyEntry e;
        e.task = t.task;
        e.key = t.key;
        e.state = t.state;
        e.fromProfile = t.currentProfile;
        e.toProfile = config.providerProfile;
        e.change = t.action == HandoffAction::Switch;
        e.reason = t.reason.empty() ? std::string(handoffActionName(t.action)) : t.reason;
        plan.entries.push_back(std::move(e));
    }
    return plan;
}

RoleConfigApplier::RoleConfigApplier(ws::WorkspaceService& song, SessionService& sessions, ws::IdGenerator& ids, Clock clock)
    : song_(&song), sessions_(&sessions), ids_(&ids), clock_(std::move(clock)) {}

Result<RoleApplyPlan> RoleConfigApplier::apply(const ws::SessionId& session, std::string_view role, std::uint32_t expectedVersion, const TaskActor& actor,
                                               bool consentConfirmed, const ai::ProviderProfileRegistry& registry, const ai::ConsentPolicy& policy,
                                               const std::string& budgetLabel) {
    if (actor.kind != TaskActorKind::User) return fail("orch.roleconfig.actor", "only the person can apply a role configuration");
    ws::WorkspaceStore& store = song_->store();
    if (store.readOnly()) return fail("ws.store.read_only", "this song is open read-only in this window; tasks cannot be reassigned");
    RoleConfigService svc(store, *ids_, clock_);
    auto cur = svc.current(role);
    if (!cur.ok()) return cur.error();
    if (!cur.value()) return fail("orch.roleconfig.none", titleOf(role) + " has no configuration in this song");
    const StoredRoleConfiguration stored = *cur.value();
    if (stored.version != expectedVersion)
        return fail("orch.roleconfig.stale", "the role configuration changed since it was shown (now version " + std::to_string(stored.version) + ")");
    const auto pv = previewRoleConfiguration(stored.config, std::nullopt, registry, policy);
    if (!pv.ok()) return fail("orch.roleconfig.invalid", pv.problems.front().message + " (" + pv.problems.front().code + ")");
    auto plan = planRoleApply(*song_, *sessions_, session, stored.config, budgetLabel);
    if (!plan.ok()) return plan.error();
    plan.value().version = stored.version;
    std::size_t switched = 0;
    if (plan.value().changes() > 0) {
        HandoffScope scope{session, stored.config.role, {}};
        HandoffTarget target;
        target.profile = stored.config.providerProfile;
        target.model = stored.config.model;
        auto r = applyHandoff(*song_, *sessions_, scope, target, budgetLabel, consentConfirmed, actor, *ids_);
        if (!r.ok()) return r.error();
        switched = r.value().switched.size();
    }
    // Record the per-task request budget on the role's unfinished tasks on that profile and one applied event.
    auto tx = store.write();
    if (!tx.ok()) return tx.error();
    auto& t = *tx.value();
    auto v = loadSessionFrom(t, session);
    if (!v.ok()) return v.error();
    const ws::UtcTime at = clock_ ? clock_() : ws::utcNow();
    Json tasks = Json::array();
    for (const auto& task : v.value().tasks) {
        if (task.record.role != stored.config.role || !reassignable(task.state)) continue;
        if (task.record.providerProfile != stored.config.providerProfile) continue;
        ws::TaskRecord rec = task.record;
        if (rec.callBudget != stored.config.budget.maxRequests) {
            rec.callBudget = stored.config.budget.maxRequests;
            rec.updatedAt = at;
            if (auto s = t.updateTask(rec); !s.ok()) return s.error();
        }
        tasks.push(Json(task.key));
    }
    Json p = Json::object();
    p["schema"] = Json(kRoleConfigAppliedSchema);
    p["role"] = Json(stored.config.role);
    p["version"] = Json(static_cast<std::int64_t>(stored.version));
    p["switched"] = Json(static_cast<std::int64_t>(switched));
    p["tasks"] = tasks;
    p["callBudget"] = Json(stored.config.budget.maxRequests);
    p["actor"] = Json(actor.label());
    auto eid = ids_->next<ws::IdKind::Event>();
    if (!eid.ok()) return eid.error();
    if (auto s = t.appendEvent(ws::EventRecord{eid.value(), kRoleConfigAppliedEvent, session.str(), p.dump(), at}); !s.ok()) return s.error();
    if (auto s = t.commit(); !s.ok()) return s.error();
    return plan;
}

}  // namespace mg::orch
