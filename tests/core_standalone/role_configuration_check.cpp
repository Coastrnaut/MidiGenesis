// Qt-free MG-479 per-role configuration check (mg_core only; every preset including core-only). Registry with a Claude
// profile, a remote compatible profile and a loopback local profile (descriptions only: nothing is contacted). An
// invalid-configuration table is refused with each specific code and stores nothing; the MG-486 consent rule decides
// which saves need the person's confirmation (Claude, remote, loopback under Require) and nothing needing it is stored
// unconfirmed; saves are versioned, person-only, stale-checked, identical saves store nothing; the per-user routing
// table JSON, the other roles and every task are unchanged by saving; the apply plan equals an oracle and apply
// reassigns exactly the planned tasks (through MG-360, person-only) with the request budget recorded; a profile missing
// on this computer blocks apply; read-only refuses; no attempt or song version is created.
#include "mg_test_main.h"
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/orchestration/role_configuration.h"
#include "midigenesis/orchestration/role_tools.h"
#include "midigenesis/orchestration/routing.h"
#include "midigenesis/orchestration/task_assignment.h"
#include "midigenesis/workspace/provider_budget.h"
#include "session_mode_fixture.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::orch;

namespace {
std::size_t events(ws::WorkspaceStore& s) { return s.read().value()->events(100000).value().size(); }
std::uint64_t sequence(ws::WorkspaceStore& s) { return s.read().value()->maxSequence().value(); }
std::string tasksFingerprint(SessionService& sessions, const ws::SessionId& sid) {
    std::string f;
    for (const auto& t : sessions.load(sid).value().tasks)
        f += t.key + "|" + t.record.providerProfile + "|" + std::to_string(t.assignmentVersion) + "|" + std::to_string(t.record.callBudget) + "|" +
             std::string(taskStateName(t.state)) + "\n";
    return f;
}
}  // namespace

MG_TEST_MAIN(role_configuration_check) {
    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids;
    auto song = ws::WorkspaceService::create(store, "roles", ids).take();
    auto person = ws::DocumentBridge::attach(song).take();
    CHECK(person.edit(mgtest::modeSong(), "seed").ok());
    SessionService sessions(store, ids, mgtest::StepClock{});
    const auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main").take();
    const std::uint64_t seq0 = sequence(store);

    ai::ProfileCapabilities toolCaps;
    toolCaps.toolUse = true;
    toolCaps.structuredOutput = true;
    ai::ProfileCapabilities remoteCaps = toolCaps;
    remoteCaps.remote = true;
    ai::ProviderProfileRegistry reg;
    auto claude = ai::makeProviderProfile(ai::ProviderKind::Claude, "https://api.anthropic.com", "claude-test-model", remoteCaps, "Claude test profile").take();
    auto remote = ai::makeProviderProfile(ai::ProviderKind::LocalCompatible, "https://music-box.example.org", "remote-model", remoteCaps, "Remote server").take();
    auto local = ai::makeProviderProfile(ai::ProviderKind::LocalCompatible, "http://127.0.0.1:1234", "local-model", toolCaps, "Local server").take();
    ai::ProfileCapabilities noTools;
    auto plain = ai::makeProviderProfile(ai::ProviderKind::LocalCompatible, "http://127.0.0.1:1235", "plain-model", noTools, "Plain local").take();
    for (const auto& p : {claude, remote, local, plain}) CHECK(reg.add(p).ok());
    const ai::ConsentPolicy exempt{};
    ai::ConsentPolicy require;
    require.loopback = ai::LoopbackConsent::Require;

    // Roles used: one that never consults a provider, and bass_specialist (curated tools).
    std::string offlineOnly;
    for (const auto& p : builtinRoleProfiles())
        if (!p.mayUseProvider && offlineOnly.empty()) offlineOnly = p.id;
    CHECK(!offlineOnly.empty());
    CHECK(!roleToolNames("bass_specialist").empty());

    RoleConfigService svc(store, ids, mgtest::StepClock{});
    // Per-user routing table (not part of the song): must not change.
    RoutingTable routing;
    CHECK(routing.setRole("harmony_specialist", RouteTarget::profile(local.id)).ok());
    const std::string routingBefore = routing.toJson().dump();
    const std::string tasksBefore = tasksFingerprint(sessions, sid);

    // Invalid table: each refused with its code, nothing stored.
    struct Bad {
        RoleConfiguration c;
        std::string code;
    };
    auto cfg = [](std::string role, std::string profile, std::string model, int req, int tok, bool tools) {
        return RoleConfiguration{std::move(role), std::move(profile), std::move(model), RoleTaskBudget{req, tok}, RoleSettings{tools}};
    };
    const std::vector<Bad> bad = {
        {cfg("no_such_role", "offline", "", 0, 0, false), "orch.roleconfig.role"},
        {cfg(offlineOnly, local.id, local.model, 1, 0, false), "orch.roleconfig.offline_only"},
        {cfg("bass_specialist", "pp_00000000deadbeef", "x", 1, 0, false), "orch.roleconfig.profile_missing"},
        {cfg("bass_specialist", "not-a-profile", "x", 1, 0, false), "orch.roleconfig.profile_missing"},
        {cfg("bass_specialist", local.id, "another-model", 1, 0, false), "orch.roleconfig.model"},
        {cfg("bass_specialist", local.id, local.model, 21, 0, false), "orch.roleconfig.budget"},
        {cfg("bass_specialist", local.id, local.model, -1, 0, false), "orch.roleconfig.budget"},
        {cfg("bass_specialist", local.id, local.model, 1, 100, false), "orch.roleconfig.budget"},
        {cfg("bass_specialist", local.id, local.model, 1, 40000, false), "orch.roleconfig.budget"},
        {cfg("bass_specialist", "offline", "", 2, 0, false), "orch.roleconfig.budget"},
        {cfg("bass_specialist", "offline", "", 0, 0, true), "orch.roleconfig.tools"},
        {cfg("bass_specialist", plain.id, plain.model, 1, 0, true), "orch.roleconfig.tools"},
    };
    const std::size_t e0 = events(store);
    int refused = 0;
    for (const auto& b : bad) {
        const auto pv = previewRoleConfiguration(b.c, std::nullopt, reg, exempt);
        bool has = false;
        for (const auto& p : pv.problems) has = has || p.code == b.code;
        auto r = svc.save(b.c, 0, TaskActor::user(), true, reg, exempt);
        if (has && !r.ok() && r.error().code == "orch.roleconfig.invalid" && r.error().message.find(b.code) != std::string::npos) ++refused;
        else std::fprintf(stderr, "invalid case %s not refused as expected\n", b.code.c_str());
    }
    std::printf("invalid table: %d of %zu refused with their code\n", refused, bad.size());
    CHECK(refused == static_cast<int>(bad.size()));
    // A role without a curated tool set cannot enable tools.
    for (const auto& p : builtinRoleProfiles())
        if (p.mayUseProvider && roleToolNames(p.id).empty()) {
            const auto pv = previewRoleConfiguration(cfg(p.id, local.id, local.model, 1, 0, true), std::nullopt, reg, exempt);
            CHECK(!pv.ok() && pv.problems.front().code == "orch.roleconfig.tools");
            break;
        }
    CHECK(events(store) == e0);

    // Consent matrix.
    struct ConsentCase {
        const ai::ProviderProfile* p;
        const ai::ConsentPolicy* policy;
        bool required;
    };
    const std::vector<ConsentCase> consent = {{&claude, &exempt, true}, {&remote, &exempt, true}, {&local, &exempt, false}, {&local, &require, true}};
    for (const auto& cc : consent) {
        const auto pv = previewRoleConfiguration(cfg("bass_specialist", cc.p->id, cc.p->model, 2, 1024, true), std::nullopt, reg, *cc.policy);
        CHECK(pv.ok() && pv.consentRequired == cc.required && pv.consentStatement.empty() != cc.required);
    }
    CHECK(!previewRoleConfiguration(defaultRoleConfiguration("bass_specialist"), std::nullopt, reg, exempt).consentRequired);
    // Claude without confirmation: refused, nothing stored.
    CHECK(svc.save(cfg("bass_specialist", claude.id, claude.model, 2, 1024, true), 0, TaskActor::user(), false, reg, exempt).error().code ==
          "orch.roleconfig.consent");
    CHECK(svc.save(cfg("bass_specialist", local.id, local.model, 2, 1024, true), 0, TaskActor::user(), false, reg, require).error().code ==
          "orch.roleconfig.consent");
    CHECK(events(store) == e0);
    // Person only, read-only.
    CHECK(svc.save(cfg("bass_specialist", local.id, local.model, 2, 1024, true), 0, TaskActor::agent("bass_specialist"), true, reg, exempt).error().code ==
          "orch.roleconfig.actor");
    CHECK(svc.save(cfg("bass_specialist", local.id, local.model, 2, 1024, true), 0, TaskActor::systemActor(), true, reg, exempt).error().code ==
          "orch.roleconfig.actor");
    store.setReadOnly(true);
    CHECK(svc.save(cfg("bass_specialist", local.id, local.model, 2, 1024, true), 0, TaskActor::user(), true, reg, exempt).error().code == "ws.store.read_only");
    store.setReadOnly(false);
    CHECK(events(store) == e0);

    // Save v1 (local exempt), preview statements.
    const auto c1 = cfg("bass_specialist", local.id, local.model, 2, 1024, true);
    const auto pv1 = previewRoleConfiguration(c1, std::nullopt, reg, exempt);
    CHECK(pv1.ok() && !pv1.consentRequired && !pv1.unchanged);
    {
        const std::string t = pv1.text();
        CHECK(t.find("Only") != std::string::npos && t.find("other") != std::string::npos && t.find("until you apply") != std::string::npos);
    }
    auto s1 = svc.save(c1, 0, TaskActor::user(), false, reg, exempt, "local model for bass");
    CHECK(s1.ok() && s1.value().version == 1 && s1.value().actor == "user" && !s1.value().consent.required);
    // Identical: nothing stored.
    const std::size_t e1 = events(store);
    auto same = svc.save(c1, 1, TaskActor::user(), false, reg, exempt);
    if (!same.ok()) std::fprintf(stderr, "identical save refused: %s %s\n", same.error().code.c_str(), same.error().message.c_str());
    CHECK(same.ok() && same.value().version == 1 && events(store) == e1);
    CHECK(previewRoleConfiguration(c1, s1.value(), reg, exempt).unchanged);
    // Stale.
    CHECK(svc.save(cfg("bass_specialist", "offline", "", 0, 0, false), 0, TaskActor::user(), false, reg, exempt).error().code == "orch.roleconfig.stale");
    // v2 with Claude and confirmed consent.
    auto s2 = svc.save(cfg("bass_specialist", claude.id, claude.model, 1, 2048, true), 1, TaskActor::user(), true, reg, exempt, "try Claude");
    CHECK(s2.ok() && s2.value().version == 2 && s2.value().consent.required && s2.value().consent.confirmed);
    // Durable: a new service over the same store reads the same history; other roles have nothing.
    {
        RoleConfigService again(store, ids);
        auto h = again.history("bass_specialist").take();
        CHECK(h.size() == 2 && h[0].config == c1 && h[1].config.providerProfile == claude.id && h[1].reason == "try Claude");
        auto cur = again.current("bass_specialist").take();
        CHECK(cur && cur->version == 2);
        CHECK(!again.current("harmony_specialist").take());
        CHECK(again.all().take().size() == 1);
    }
    // No credentials: the stored payload has only profile references.
    for (const auto& e : store.read().value()->events(100000).value()) {
        if (e.kind != kRoleConfigEvent) continue;
        CHECK(e.payload.find("key\"") == std::string::npos && e.payload.find("token\"") == std::string::npos && e.payload.find("https://") == std::string::npos);
    }
    // JSON codec.
    {
        auto back = roleConfigurationFromJson(roleConfigurationToJson(c1));
        CHECK(back.ok() && back.value() == c1);
        Json j = roleConfigurationToJson(c1);
        j["apiKey"] = Json("fake-key");
        CHECK(roleConfigurationFromJson(j).error().code == "orch.roleconfig.json");
        CHECK(roleProviderBudget(c1).maxCalls == 2 && roleProviderBudget(c1).maxOutputTokens == 1024);
        CHECK(roleProviderBudget(defaultRoleConfiguration("bass_specialist")).maxCalls == 0);
    }

    // No surprise: routing table, other roles and tasks unchanged after saving.
    CHECK(routing.toJson().dump() == routingBefore);
    CHECK(tasksFingerprint(sessions, sid) == tasksBefore);

    // Apply plan oracle: bass tasks (3 sections), one running keeps its provider.
    CHECK(mgtest::moveTask(sessions, sid, "bass@s02", TaskState::Ready, TaskActor::systemActor()).ok());
    CHECK(mgtest::moveTask(sessions, sid, "bass@s02", TaskState::Running, TaskActor::systemActor()).ok());
    ws::ProviderBudgetLedger ledger(store, ids);
    ws::BudgetLimitValues limits;
    limits.maxRequests = 10;
    CHECK(ledger.openSession("song-roles", limits).ok());
    auto plan = planRoleApply(song, sessions, sid, s2.value().config, "song-roles").take();
    CHECK(plan.entries.size() == 3 && plan.changes() == 2);
    for (const auto& e : plan.entries) {
        CHECK(e.fromProfile == "offline" && e.toProfile == claude.id);
        CHECK(e.change == (e.key != "bass@s02"));
        CHECK(!e.reason.empty());
    }
    // Apply needs consent again (Claude) and the current version.
    CHECK(RoleConfigApplier(song, sessions, ids).apply(sid, "bass_specialist", 2, TaskActor::user(), false, reg, exempt, "song-roles").error().code ==
          "orch.handoff.consent");
    CHECK(RoleConfigApplier(song, sessions, ids).apply(sid, "bass_specialist", 2, TaskActor::user(), true, reg, exempt, "no-such-budget").error().code ==
          "orch.handoff.budget");
    CHECK(RoleConfigApplier(song, sessions, ids).apply(sid, "bass_specialist", 1, TaskActor::user(), true, reg, exempt, "song-roles").error().code ==
          "orch.roleconfig.stale");
    CHECK(RoleConfigApplier(song, sessions, ids).apply(sid, "harmony_specialist", 0, TaskActor::user(), true, reg, exempt, "song-roles").error().code ==
          "orch.roleconfig.none");
    CHECK(RoleConfigApplier(song, sessions, ids).apply(sid, "bass_specialist", 2, TaskActor::agent("bass_specialist"), true, reg, exempt, "song-roles").error().code ==
          "orch.roleconfig.actor");
    // Missing profile on this computer blocks apply; nothing substituted.
    {
        ai::ProviderProfileRegistry other;
        CHECK(RoleConfigApplier(song, sessions, ids).apply(sid, "bass_specialist", 2, TaskActor::user(), true, other, exempt, "song-roles").error().code ==
              "orch.roleconfig.invalid");
    }
    CHECK(tasksFingerprint(sessions, sid).find(claude.id) == std::string::npos);
    RoleConfigApplier applier(song, sessions, ids, mgtest::StepClock{});
    auto applied = applier.apply(sid, "bass_specialist", 2, TaskActor::user(), true, reg, exempt, "song-roles");
    CHECK(applied.ok() && applied.value().changes() == 2);
    {
        const auto v = sessions.load(sid).take();
        for (const auto& t : v.tasks) {
            if (t.key == "bass@s01" || t.key == "bass@s03")
                CHECK(t.record.providerProfile == claude.id && t.assignmentVersion == 2 && t.record.callBudget == 1);
            else if (t.key == "bass@s02")
                CHECK(t.record.providerProfile == "offline" && t.assignmentVersion == 1);
            else
                CHECK(t.record.providerProfile == "offline" && t.assignmentVersion == 1 && t.record.callBudget == 0);
        }
        bool found = false;
        for (const auto& e : store.read().value()->eventsFor(sid.str()).value()) found = found || e.kind == kRoleConfigAppliedEvent;
        CHECK(found);
    }
    // Applying again changes nothing.
    auto again = applier.apply(sid, "bass_specialist", 2, TaskActor::user(), true, reg, exempt, "song-roles");
    CHECK(again.ok() && again.value().changes() == 0);

    // Read-only apply refused; no attempts; no song versions.
    store.setReadOnly(true);
    CHECK(applier.apply(sid, "bass_specialist", 2, TaskActor::user(), true, reg, exempt, "song-roles").error().code == "ws.store.read_only");
    store.setReadOnly(false);
    CHECK(store.read().value()->attemptsForSession(sid).value().empty());
    CHECK(sequence(store) == seq0);
    CHECK(routing.toJson().dump() == routingBefore);

    std::printf("role_configuration_check: OK\n");
    return 0;
}
