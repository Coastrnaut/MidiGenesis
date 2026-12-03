// MG-484 role routing (Qt-free contract in mg_core): per-role provider choice with per-task overrides, precedence,
// offline-only roles, JSON, and a dispatcher that sends only to the chosen profile's provider (mock providers, never a
// real model) with the profile's model, records what was used, and fails safely without substitution.
#include "mg_test_main.h"
#include <QtTest>
#include <map>
#include <memory>

#include "midigenesis/ai/provider.h"
#include "midigenesis/ai/provider_profile.h"
#include "midigenesis/orchestration/role.h"
#include "midigenesis/orchestration/routing.h"

using namespace mg;
using namespace mg::ai;
using namespace mg::orch;

namespace {
ProviderProfile claudeProfile(const std::string& model = "claude-opus-5-5") {
    ProfileCapabilities c;
    c.remote = true;
    return makeProviderProfile(ProviderKind::Claude, "https://api.anthropic.com", model, c).value();
}
ProviderProfile qwenProfile() {
    return makeProviderProfile(ProviderKind::LocalCompatible, "http://127.0.0.1:1234/v1", "qwen/qwen3.8-27b", ProfileCapabilities{}).value();
}
StructuredRequest request() {
    StructuredRequest r;
    r.model = "caller-default-model";
    r.system = "s";
    r.turns = {{"user", "u", {}, {}}};
    r.maxTokens = 16;
    return r;
}
StructuredResponse okFrom(const std::string& model) {
    StructuredResponse r;
    r.ok = true;
    r.text = "ok";
    r.model = model;
    r.stopReason = StopReason::EndTurn;
    return r;
}
QString code(const Error& e) { return QString::fromStdString(e.code); }

// One scripted mock per profile id; availability per profile id.
struct Fixture {
    ProviderProfileRegistry reg;
    ProviderProfile claude = claudeProfile();
    ProviderProfile claude2 = claudeProfile("claude-sonnet-5-5");
    ProviderProfile qwen = qwenProfile();
    std::map<std::string, std::unique_ptr<ScriptedModelProvider>> mocks;
    std::map<std::string, bool> available;
    Fixture() {
        for (const auto* p : {&claude, &claude2, &qwen}) {
            QVERIFY(reg.add(*p).ok());
            auto caps = p->kind == ProviderKind::Claude ? claudeCapabilities() : localCompatibleCapabilities(false);
            mocks[p->id] = std::make_unique<ScriptedModelProvider>("mock-" + p->model, caps,
                                                                   std::vector<StructuredResponse>{okFrom(p->model + "-reported")});
            available[p->id] = true;
        }
    }
    AvailabilityCheck availability() {
        return [this](const ProviderProfile& p) {
            ProfileAvailability a;
            a.available = available[p.id];
            if (!a.available) a.reason = "consent declined for this destination";
            return a;
        };
    }
    ProviderLookup lookup() {
        return [this](const ProviderProfile& p) -> ModelProvider* {
            auto it = mocks.find(p.id);
            return it == mocks.end() ? nullptr : it->second.get();
        };
    }
    int totalCalls() const {
        int n = 0;
        for (const auto& [id, m] : mocks) n += m->calls();
        return n;
    }
};
}  // namespace

class RoleRoutingTest : public QObject {
    Q_OBJECT
private slots:
    void tableValidation() {
        RoutingTable t;
        QCOMPARE(code(t.setRole("no_such_role", RouteTarget::off()).error()), QString("routing.unknown_role"));
        QCOMPARE(code(t.setRole("reviewer", RouteTarget::profile(claudeProfile().id)).error()), QString("routing.role_offline_only"));
        QVERIFY(t.setRole("reviewer", RouteTarget::off()).ok());
        QCOMPARE(code(t.setRole("harmony_specialist", RouteTarget::profile("pp_xyz")).error()), QString("routing.profile_id"));
        QCOMPARE(code(t.setDefault(RouteTarget::profile("not-an-id")).error()), QString("routing.profile_id"));
        QCOMPARE(code(t.setTask("bad task id", RouteTarget::off()).error()), QString("routing.task_id"));
        QCOMPARE(code(t.setTask(std::string(129, 'a'), RouteTarget::off()).error()), QString("routing.task_id"));
        for (int i = 0; i < 1024; ++i) QVERIFY(t.setTask("task." + std::to_string(i), RouteTarget::off()).ok());
        QCOMPARE(code(t.setTask("task.overflow", RouteTarget::off()).error()), QString("routing.too_many"));
        QVERIFY(t.setTask("task.5", RouteTarget::off()).ok());  // replacing an existing override is fine
    }

    void precedenceAndSources() {
        const auto c = claudeProfile();
        const auto q = qwenProfile();
        RoutingTable t;
        QVERIFY(t.setRole("harmony_specialist", RouteTarget::profile(c.id)).ok());
        QVERIFY(t.setTask("chorus.melody", RouteTarget::profile(q.id)).ok());
        auto bass = t.select("bass_specialist", "verse.bass").value();
        QVERIFY(bass.target.offline);
        QCOMPARE(bass.source, RouteSource::Default);
        auto harm = t.select("harmony_specialist", "verse.harmony").value();
        QCOMPARE(harm.target.profileId, c.id);
        QCOMPARE(harm.source, RouteSource::Role);
        auto over = t.select("harmony_specialist", "chorus.melody").value();
        QCOMPARE(over.target.profileId, q.id);
        QCOMPARE(over.source, RouteSource::Task);
        t.clearTask("chorus.melody");
        QCOMPARE(t.select("harmony_specialist", "chorus.melody").value().source, RouteSource::Role);
        t.clearRole("harmony_specialist");
        QCOMPARE(t.select("harmony_specialist", "chorus.melody").value().source, RouteSource::Default);
        QCOMPARE(code(t.select("nobody", "x").error()), QString("routing.unknown_role"));
    }

    void defaultAppliesOnlyToProviderRoles() {
        RoutingTable t;
        QVERIFY(t.setDefault(RouteTarget::profile(claudeProfile().id)).ok());
        QVERIFY(t.setTask("t1", RouteTarget::profile(claudeProfile().id)).ok());  // task ids are role-free
        int providerRoles = 0, offlineRoles = 0;
        for (const auto& r : builtinRoleProfiles()) {
            auto s = t.select(r.id, "other.task").value();
            if (r.mayUseProvider) {
                ++providerRoles;
                QVERIFY(!s.target.offline);
            } else {
                ++offlineRoles;
                QVERIFY2(s.target.offline, r.id.c_str());  // offline-only roles never route to a provider
            }
        }
        QCOMPARE(providerRoles + offlineRoles, 20);
        QVERIFY(offlineRoles >= 1);
        // A task override naming a provider is offline for an offline-only role too.
        QVERIFY(t.select("coordinator", "t1").value().target.offline);
    }

    void jsonRoundTripAndAllOrNothingImport() {
        const auto c = claudeProfile();
        RoutingTable t;
        QVERIFY(t.setRole("melody_specialist", RouteTarget::profile(c.id)).ok());
        QVERIFY(t.setTask("bridge.1", RouteTarget::off()).ok());
        const Json j = t.toJson();
        auto back = RoutingTable::fromJson(j);
        QVERIFY(back.ok());
        QCOMPARE(back.value().select("melody_specialist", "x").value().target.profileId, c.id);
        QCOMPARE(back.value().select("melody_specialist", "bridge.1").value().source, RouteSource::Task);
        Json bad = j;
        bad["roles"].mutObject()["reviewer"] = Json(JsonObject{{"profile", Json(c.id)}});
        QCOMPARE(code(RoutingTable::fromJson(bad).error()), QString("routing.role_offline_only"));
        Json badVersion = j;
        badVersion["version"] = Json(2);
        QVERIFY(!RoutingTable::fromJson(badVersion).ok());
        QVERIFY(j.dump().find("sk-") == std::string::npos);
    }

    void dispatchUsesChosenProfileAndRecordsIt() {
        Fixture f;
        RoutingTable t;
        QVERIFY(t.setRole("harmony_specialist", RouteTarget::profile(f.claude.id)).ok());
        QVERIFY(t.setTask("chorus.harmony", RouteTarget::profile(f.qwen.id)).ok());
        RoutedDispatcher d(t, f.reg, f.availability(), f.lookup());
        auto r = d.dispatch("harmony_specialist", "verse.harmony", request());
        QVERIFY(r.response.ok);
        QCOMPARE(f.mocks[f.claude.id]->calls(), 1);
        QCOMPARE(f.totalCalls(), 1);
        QCOMPARE(QString::fromStdString(f.mocks[f.claude.id]->lastRequest().model), QString("claude-opus-5-5"));
        QCOMPARE(QString::fromStdString(r.record.profileId), QString::fromStdString(f.claude.id));
        QCOMPARE(r.record.kind, ProviderKind::Claude);
        QCOMPARE(QString::fromStdString(r.record.requestedModel), QString("claude-opus-5-5"));
        QCOMPARE(QString::fromStdString(r.record.responseModel), QString("claude-opus-5-5-reported"));
        QCOMPARE(r.record.source, RouteSource::Role);
        QVERIFY(r.record.sent && r.record.ok && r.record.mock);
        auto o = d.dispatch("harmony_specialist", "chorus.harmony", request());
        QVERIFY(o.response.ok);
        QCOMPARE(f.mocks[f.qwen.id]->calls(), 1);
        QCOMPARE(QString::fromStdString(f.mocks[f.qwen.id]->lastRequest().model), QString("qwen/qwen3.8-27b"));
        QCOMPARE(o.record.source, RouteSource::Task);
        QCOMPARE(d.records().size(), std::size_t(2));
        const std::string js = dispatchRecordToJson(o.record).dump();
        QVERIFY(js.find("qwen/qwen3.8-27b") != std::string::npos);
        QVERIFY(js.find("\"u\"") == std::string::npos);  // no prompt text
    }

    void unavailableFailsSafelyWithoutSubstitution() {
        Fixture f;
        f.available[f.claude.id] = false;  // the chosen profile is unavailable; claude2 and qwen are available
        RoutingTable t;
        QVERIFY(t.setRole("melody_specialist", RouteTarget::profile(f.claude.id)).ok());
        RoutedDispatcher d(t, f.reg, f.availability(), f.lookup());
        auto r = d.dispatch("melody_specialist", "verse.melody", request());
        QVERIFY(!r.response.ok);
        QCOMPARE(QString::fromStdString(r.response.failure.code), QString("routing.profile_unavailable"));
        QVERIFY(QString::fromStdString(r.response.failure.message).contains("consent declined"));
        QVERIFY(!r.response.failure.retryable);
        QCOMPARE(f.totalCalls(), 0);
        QCOMPARE(QString::fromStdString(r.record.profileId), QString::fromStdString(f.claude.id));
        QVERIFY(!r.record.sent);
        QCOMPARE(QString::fromStdString(r.record.failureCode), QString("routing.profile_unavailable"));
    }

    void missingProfileAndMissingProviderFailSafely() {
        Fixture f;
        const auto ghost = claudeProfile("claude-haiku-5-5");  // valid id, not in the registry
        RoutingTable t;
        QVERIFY(t.setRole("bass_specialist", RouteTarget::profile(ghost.id)).ok());
        RoutedDispatcher d(t, f.reg, f.availability(), f.lookup());
        auto r = d.dispatch("bass_specialist", "verse.bass", request());
        QCOMPARE(QString::fromStdString(r.response.failure.code), QString("routing.profile_missing"));
        QVERIFY(QString::fromStdString(r.response.failure.message).contains("Provider studio"));
        QCOMPARE(f.totalCalls(), 0);

        f.mocks.erase(f.qwen.id);  // configured and available, but no provider supplied
        RoutingTable t2;
        QVERIFY(t2.setRole("bass_specialist", RouteTarget::profile(f.qwen.id)).ok());
        RoutedDispatcher d2(t2, f.reg, f.availability(), f.lookup());
        auto r2 = d2.dispatch("bass_specialist", "verse.bass", request());
        QCOMPARE(QString::fromStdString(r2.response.failure.code), QString("routing.provider_missing"));
        QCOMPARE(f.totalCalls(), 0);

        RoutedDispatcher noCheck(t2, f.reg, AvailabilityCheck{}, f.lookup());  // no availability check: fail closed
        QCOMPARE(QString::fromStdString(noCheck.dispatch("bass_specialist", "x", request()).response.failure.code), QString("routing.profile_unavailable"));
    }

    void offlineRouteSendsNothing() {
        Fixture f;
        RoutingTable t;  // default offline
        RoutedDispatcher d(t, f.reg, f.availability(), f.lookup());
        auto r = d.dispatch("rhythm_specialist", "verse.rhythm", request());
        QVERIFY(!r.response.ok);
        QCOMPARE(r.response.failure.kind, FailureKind::Offline);
        QCOMPARE(QString::fromStdString(r.response.failure.code), QString("routing.offline"));
        QVERIFY(r.record.offline);
        QVERIFY(!r.record.sent);
        QCOMPARE(f.totalCalls(), 0);
        auto u = d.dispatch("nobody", "x", request());
        QCOMPARE(QString::fromStdString(u.response.failure.code), QString("routing.unknown_role"));
    }
};

MG_QTEST_GUILESS_MAIN(test_role_routing, RoleRoutingTest)
#include "test_role_routing.moc"
