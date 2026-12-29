// MG-482 unified provider factory: chain composition, consent sources, failover policy, budget and validation, all
// through mock adapters installed with the factory's test seam (or the real adapters in offline mode, which never
// contact anything). Protocol evidence only, never a real model run. Fake keys contain FAKE; account labels are not
// e-mail addresses.
#include "mg_test_main.h"
#include <QFile>
#include <QTemporaryDir>
#include <QtTest>
#include <algorithm>
#include <memory>
#include <vector>

#include "midigenesis/ai/budget.h"
#include "midigenesis/ai/keyfile.h"
#include "midigenesis/ai/live_call_guard.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/qt/consent.h"
#include "midigenesis/qt/provider_factory.h"
#include "midigenesis/qt/transport_counters.h"
#include "midigenesis/workspace/provider_pause.h"
#include "midigenesis/workspace/retry_policy.h"
#include "midigenesis/workspace/service.h"
#include "../core_standalone/resume_routing_scenario.h"

using namespace mg;
using namespace mg::ai;
using namespace mg::qt;

namespace {

StructuredResponse okResponse(const std::string& text = "ok") {
    StructuredResponse r;
    r.ok = true;
    r.text = text;
    r.stopReason = StopReason::EndTurn;
    r.model = "mock-model";
    r.usage.reported = true;
    r.usage.inputTokens = 3;
    r.usage.outputTokens = 2;
    return r;
}
StructuredResponse failResponse(FailureKind k, int status) {
    StructuredResponse r;
    r.failure = makeFailure(k, "http." + std::to_string(status), "scripted failure", status);
    return r;
}
StructuredRequest simpleRequest() {
    StructuredRequest r;
    r.content = mg::ai::SongContent::noSong();
    r.model = "mock-model";
    r.system = "system";
    r.turns = {{"user", "hello", {}, {}}};
    r.maxTokens = 16;
    return r;
}

// Installs a builder that returns a scripted mock with the given capabilities and records it.
struct MockSeam {
    ProviderCapabilities caps;
    std::vector<StructuredResponse> script{okResponse()};
    ScriptedModelProvider* last = nullptr;
    int built = 0;
    int sent = 0;  // counted here, because a refused chain is gone with its mock
    struct Counting : ScriptedModelProvider {
        Counting(int& sentCount, const ProviderCapabilities& c, const std::vector<StructuredResponse>& s) : ScriptedModelProvider("mock-adapter", c, s), count(sentCount) {}
        StructuredResponse send(const StructuredRequest& r) override {
            ++count;
            return ScriptedModelProvider::send(r);
        }
        int& count;
    };
    void install(ProviderFactory& f) {
        f.setAdapterBuilder([this](const AdapterSpec&) -> std::unique_ptr<ModelProvider> {
            auto p = std::make_unique<Counting>(sent, caps, script);
            last = p.get();
            ++built;
            return p;
        });
    }
};

ProviderCapabilities localCaps() { return localCompatibleCapabilities(false); }

LlmEndpointConfig loopbackConfig() {
    LlmEndpointConfig c;
    c.baseUrl = "http://127.0.0.1:9/v1";
    c.model = "mock-model";
    c.maxTokens = 64;
    return c;  // network mode Offline: a real adapter refuses before any connection
}

}  // namespace

class ProviderFactoryTest : public QObject {
    Q_OBJECT
private slots:
    void entryPointNamesAreStable() {
        QCOMPARE(QString::fromStdString(entryPointName(ProviderEntryPoint::StudioComposeClaude)), QString("studio_compose_claude"));
        QCOMPARE(QString::fromStdString(entryPointName(ProviderEntryPoint::ComposerSession)), QString("composer_session"));
        QCOMPARE(QString::fromStdString(entryPointName(ProviderEntryPoint::ModelsConnectionTest)), QString("models_connection_test"));
    }

    void layerOrderLocal() {
        ProviderFactory f;
        MockSeam seam{localCaps()};
        seam.install(f);
        ProviderChainOptions o;
        o.entry = ProviderEntryPoint::Test;
        o.local = loopbackConfig();
        auto chain = f.build(std::move(o));
        QVERIFY2(chain.ok(), chain.ok() ? "" : chain.error().message.c_str());
        const std::vector<std::string> want{"audit", "validation", "private_gate", "privacy", "budget", "private_check", "adapter"};
        QCOMPARE(chain.value()->layers(), want);
        auto r = chain.value()->send(simpleRequest());
        QVERIFY(r.ok);
        QCOMPARE(seam.last->calls(), 1);
        QCOMPARE(chain.value()->budgetLedger().totals().requestsSent, 1);
        QCOMPARE(chain.value()->audit().records.size(), std::size_t(1));
        QCOMPARE(QString::fromStdString(chain.value()->audit().records.front().model), QString("mock-model"));
        QVERIFY(!chain.value()->audit().transcriptIncluded);
    }

    // MG-2357: the run setup of a chain holds the caps the chain enforces and the temperature its local route sends; the
    // Claude route sends no temperature, so none is recorded.
    void runSetupRecordsTheEnforcedCaps() {
        ProviderFactory f;
        MockSeam seam{localCaps()};
        seam.install(f);
        ProviderChainOptions o;
        o.entry = ProviderEntryPoint::Test;
        o.local = loopbackConfig();
        o.local->temperature = 0.3;
        o.budget = BudgetLimits{};
        o.budget->maxRequests = 7;
        o.budget->maxCost = 0.25;
        QVERIFY(o.prices.set(ModelPrice{"mock-model", 1.0, 1.0, 1.0, 1.0, "USD"}).ok());  // a cost cap needs a price
        auto chain = f.build(std::move(o));
        QVERIFY2(chain.ok(), chain.ok() ? "" : chain.error().message.c_str());
        QVERIFY(!chain.value()->audit().runSetup);
        QVERIFY(chain.value()->send(simpleRequest()).ok);
        const auto& setup = chain.value()->audit().runSetup;
        QVERIFY(setup && setup->budget);
        QCOMPARE(setup->budget->maxRequests, 7);
        QCOMPARE(setup->budget->maxCost, 0.25);
        QVERIFY(setup->temperature && *setup->temperature == 0.3);

        ProviderChainOptions c;
        c.entry = ProviderEntryPoint::Test;
        c.claude = ClaudeConfig{};
        c.claude->baseUrl = QStringLiteral("http://127.0.0.1:9");
        c.claude->consent = [] { return true; };
        auto claude = f.build(std::move(c));
        QVERIFY2(claude.ok(), claude.ok() ? "" : claude.error().message.c_str());
        QVERIFY(claude.value()->send(simpleRequest()).ok);
        QVERIFY(claude.value()->audit().runSetup && !claude.value()->audit().runSetup->temperature);
    }

    void layerOrderClaudeFullChain() {
        QTemporaryDir dir;
        ConsentStore store(dir.filePath("consent.ini"));
        ConsentRequest req;
        req.providerName = "claude@api.anthropic.com";
        req.destination = "https://api.anthropic.com:443";
        req.model = "mock-model";
        store.grant(req, ConsentScope::Session);
        ProviderFactory f;
        MockSeam seam{claudeCapabilities()};
        seam.install(f);
        auto pool = std::make_shared<AccountPool>();
        pool->setAccounts({{"account-a", "sk-ant-api03-FAKEFAKEFAKE-aaaaaaaaaaaaaaaaaaaa-QA11", 1, 2}});
        auto guardCalls = std::make_shared<int>(0);
        ProviderChainOptions o;
        o.entry = ProviderEntryPoint::Test;
        o.claude = ClaudeConfig{};
        o.consentStore = &store;
        o.consentRequest = req;
        o.accounts = pool;
        o.innerGuard = [guardCalls](ModelProvider& inner) -> std::unique_ptr<ModelProvider> {
            ++*guardCalls;
            return std::make_unique<PrivacyFilteredProvider>(inner, PrivacyPolicy{});  // any decorator stands in for a guard
        };
        auto chain = f.build(std::move(o));
        QVERIFY2(chain.ok(), chain.ok() ? "" : chain.error().message.c_str());
        const std::vector<std::string> want{"audit", "validation", "private_gate", "privacy", "budget", "consent_gate", "account_failover", "inner_guard", "private_check", "adapter"};
        QCOMPARE(chain.value()->layers(), want);
        QCOMPARE(*guardCalls, 1);
        QVERIFY(chain.value()->send(simpleRequest()).ok);
        QCOMPARE(seam.last->calls(), 1);
    }

    void observerReceivesOneRecordPerBuild() {
        ProviderFactory f;
        MockSeam seam{localCaps()};
        seam.install(f);
        std::vector<ChainRecord> seen;
        f.setObserver([&seen](const ChainRecord& r) { seen.push_back(r); });
        ProviderChainOptions o;
        o.entry = ProviderEntryPoint::ModelsConnectionTest;
        o.local = loopbackConfig();
        QVERIFY(f.build(o).ok());
        QCOMPARE(seen.size(), std::size_t(1));
        QCOMPARE(seen[0].entry, ProviderEntryPoint::ModelsConnectionTest);
        QCOMPARE(seen[0].kind, ProviderKind::LocalCompatible);
        QVERIFY(seen[0].mockAdapter);
        QCOMPARE(seen[0].layers.back(), std::string("adapter"));
    }

    void refusesBadAdapterConfig() {
        ProviderFactory f;
        ProviderChainOptions none;
        auto a = f.build(none);
        QVERIFY(!a.ok());
        QCOMPARE(QString::fromStdString(a.error().code), QString("factory.adapter_config"));
        ProviderChainOptions both;
        both.claude = ClaudeConfig{};
        both.local = loopbackConfig();
        auto b = f.build(both);
        QVERIFY(!b.ok());
        QCOMPARE(QString::fromStdString(b.error().code), QString("factory.adapter_config"));
    }

    void refusesIncompleteConsentAndLocalAccounts() {
        QTemporaryDir dir;
        ConsentStore store(dir.filePath("consent.ini"));
        ProviderFactory f;
        ProviderChainOptions o;
        o.local = loopbackConfig();
        o.consentStore = &store;  // no request
        auto a = f.build(o);
        QVERIFY(!a.ok());
        QCOMPARE(QString::fromStdString(a.error().code), QString("factory.consent_incomplete"));
        ProviderChainOptions p;
        p.local = loopbackConfig();
        p.accounts = std::make_shared<AccountPool>();
        auto b = f.build(p);
        QVERIFY(!b.ok());
        QCOMPARE(QString::fromStdString(b.error().code), QString("factory.accounts_local"));
    }

    void realClaudeWithoutConsentSourceIsRefused() {
        ProviderFactory f;  // real adapters
        ProviderChainOptions o;
        o.claude = ClaudeConfig{};  // no consent check embedded, no gate
        auto r = f.build(o);
        QVERIFY(!r.ok());
        QCOMPARE(QString::fromStdString(r.error().code), QString("factory.consent_missing"));
    }

    // MG-3774 FR-012: a live provider the factory builds goes through the transport guard: with MG_NO_LIVE_CALLS=1 (CTest
    // sets it) a local endpoint on an unregistered loopback port is refused before any network object.
    void factoryBuiltLiveProviderRefusedUnderTheSwitch() {
        QVERIFY(mg::ai::noLiveCalls());
        ProviderFactory f;
        ProviderChainOptions o;
        o.entry = ProviderEntryPoint::Test;
        LlmEndpointConfig c = loopbackConfig();
        c.baseUrl = "http://127.0.0.1:1234/v1";  // LM Studio's port, never registered as a planted stand-in
        c.network.mode = NetworkMode::LocalOnly;
        o.local = c;
        auto chain = f.build(std::move(o));
        QVERIFY2(chain.ok(), chain.ok() ? "" : chain.error().message.c_str());
        const auto before = transportCounters();
        const auto r = chain.value()->send(simpleRequest());
        QVERIFY(!r.ok);
        QCOMPARE(QString::fromStdString(r.failure.code), QString("provider.live_refused"));
        QVERIFY(r.failure.kind == FailureKind::PolicyRefused);
        QCOMPARE(transportCounters().networkObjects, before.networkObjects);
    }

    void realClaudeWithEmbeddedCheckBuildsAndStaysOffline() {
        ProviderFactory f;
        ProviderChainOptions o;
        ClaudeConfig c;
        c.model = "mock-model";
        c.consent = [] { return true; };
        o.claude = c;
        o.unpricedApproved = true;  // RP-179 C12-R1: about the offline adapter; pricing is covered below
        auto r = f.build(o);
        QVERIFY(r.ok());
        const auto resp = r.value()->send(simpleRequest());
        QVERIFY(!resp.ok);
        QCOMPARE(resp.failure.kind, FailureKind::Offline);  // network mode Offline: refused before any connection
    }

    // RP-179 C12-R1: the factory marks a real adapter at a non-loopback destination billable; without a price for the
    // model its requests are refused before the adapter with budget.price_missing unless the person's recorded approval
    // (ProviderChainOptions::unpricedApproved) is set. Loopback destinations and mock adapters are not billable.
    void unpricedBillableRefusedUnlessApproved() {
        struct RealFake : ModelProvider {
            int* sends;
            explicit RealFake(int* s) : sends(s) {}
            std::string name() const override { return "real-fake"; }
            bool isMock() const override { return false; }
            ProviderCapabilities capabilities() const override { return localCompatibleCapabilities(false); }
            StructuredResponse send(const StructuredRequest&) override {
                ++*sends;
                return okResponse();
            }
        };
        int sends = 0;
        ProviderFactory f;
        f.setAdapterBuilder([&sends](const AdapterSpec&) -> std::unique_ptr<ModelProvider> { return std::make_unique<RealFake>(&sends); });
        auto claudeOptions = [](bool approved, const QString& baseUrl) {
            ProviderChainOptions o;
            ClaudeConfig c;
            c.model = "mock-model";
            c.consent = [] { return true; };
            if (!baseUrl.isEmpty()) c.baseUrl = baseUrl;
            o.claude = c;
            o.unpricedApproved = approved;
            return o;
        };
        {  // Claude at its default (non-loopback) base URL, no price, no approval: refused, the adapter never called.
            auto chain = f.build(claudeOptions(false, {}));
            QVERIFY(chain.ok());
            const auto r = chain.value()->send(simpleRequest());
            QVERIFY(!r.ok);
            QCOMPARE(QString::fromStdString(r.failure.code), QString("budget.price_missing"));
            QCOMPARE(sends, 0);
            QCOMPARE(chain.value()->budgetLedger().totals().requestsSent, 0);
        }
        {  // The same with the recorded approval: sent once, marked approved-unpriced, cost unknown.
            auto chain = f.build(claudeOptions(true, {}));
            QVERIFY(chain.ok());
            QVERIFY(chain.value()->send(simpleRequest()).ok);
            QCOMPARE(sends, 1);
            QVERIFY(chain.value()->budgetLedger().attempts().back().approvedUnpriced);
            QVERIFY(!chain.value()->budgetLedger().attempts().back().cost.known);
        }
        {  // A complete price for the model admits it without the approval.
            auto o = claudeOptions(false, {});
            ModelPrice p;
            p.model = "mock-model";
            p.inputPerMTok = 3.0;
            p.outputPerMTok = 15.0;
            QVERIFY(o.prices.set(p).ok());
            auto chain = f.build(std::move(o));
            QVERIFY(chain.ok());
            QVERIFY(chain.value()->send(simpleRequest()).ok);
            QCOMPARE(sends, 2);
        }
        {  // A loopback destination is not billable.
            auto chain = f.build(claudeOptions(false, "http://127.0.0.1:9"));
            QVERIFY(chain.ok());
            QVERIFY(chain.value()->send(simpleRequest()).ok);
            QCOMPARE(sends, 3);
            ProviderChainOptions o;
            o.local = loopbackConfig();
            auto local = f.build(o);
            QVERIFY(local.ok());
            QVERIFY(local.value()->send(simpleRequest()).ok);
            QCOMPARE(sends, 4);
        }
    }

    // MG-4969, ruling 454: every paid address must name the model of its answer, from the first answer on. Without the name the
    // worst case is booked. A model on this computer and a mock need not name one.
    void paidAddressMustNameItsModel() {
        struct Unnamed : ModelProvider {
            bool mock;
            explicit Unnamed(bool m) : mock(m) {}
            std::string name() const override { return "real-fake"; }
            bool isMock() const override { return mock; }
            ProviderCapabilities capabilities() const override { return localCompatibleCapabilities(false); }
            StructuredResponse send(const StructuredRequest&) override {
                auto r = okResponse();
                r.model.clear();
                return r;
            }
        };
        const auto costOf = [](const QString& address, bool mock) {
            ProviderFactory f;
            f.setAdapterBuilder([mock](const AdapterSpec&) -> std::unique_ptr<ModelProvider> { return std::make_unique<Unnamed>(mock); });
            ProviderChainOptions o;
            LlmEndpointConfig c = loopbackConfig();
            c.baseUrl = address;
            c.consent = [] { return true; };
            o.local = c;
            ModelPrice p;
            p.model = "mock-model";
            p.inputPerMTok = 3.0;
            p.outputPerMTok = 15.0;
            (void)o.prices.set(p);
            auto chain = f.build(std::move(o));
            if (!chain.ok() || !chain.value()->send(simpleRequest()).ok) return std::string("not sent");
            return chain.value()->budgetLedger().attempts().back().cost.reason;
        };
        QCOMPARE(QString::fromStdString(costOf("https://llm.example.org/v1", false)).left(47), QString("cost unknown: the answer named no model; worst "));
        for (const auto& reason : {costOf("https://llm.example.org/v1", true), costOf("http://127.0.0.1:9/v1", false)})
            QVERIFY2(QString::fromStdString(reason).startsWith("estimate"), reason.c_str());
    }

    void loopbackLocalNeedsNoConsent() {
        ProviderFactory f;  // real OpenAI-compatible adapter, loopback, offline network mode
        ProviderChainOptions o;
        o.local = loopbackConfig();
        auto r = f.build(o);
        QVERIFY2(r.ok(), r.ok() ? "" : r.error().message.c_str());
        QVERIFY(!r.value()->capabilities().requiresConsent);
        QCOMPARE(r.value()->send(simpleRequest()).failure.kind, FailureKind::Offline);
    }

    void remoteMockWithoutGrantNeverReachesAdapter() {
        QTemporaryDir dir;
        ConsentStore store(dir.filePath("consent.ini"));
        ConsentRequest req;
        req.providerName = "mock";
        req.destination = "https://example.invalid:443";
        req.model = "mock-model";
        ProviderFactory f;
        MockSeam seam{claudeCapabilities()};
        seam.install(f);
        ProviderChainOptions o;
        o.claude = ClaudeConfig{};
        o.consentStore = &store;
        o.consentRequest = req;
        auto chain = f.build(o);
        QVERIFY(chain.ok());
        auto r = chain.value()->send(simpleRequest());
        QVERIFY(!r.ok);
        QCOMPARE(r.failure.kind, FailureKind::ConsentRequired);
        QCOMPARE(seam.last->calls(), 0);
    }

    void mockRequiringConsentWithoutSourceIsRefused() {
        ProviderFactory f;
        MockSeam seam{claudeCapabilities()};
        seam.install(f);
        ProviderChainOptions o;
        o.claude = ClaudeConfig{};
        auto r = f.build(o);
        QVERIFY(!r.ok());
        QCOMPARE(QString::fromStdString(r.error().code), QString("factory.consent_missing"));
        QCOMPARE(seam.built, 1);
        QCOMPARE(seam.sent, 0);
    }

    void invalidRequestNeverReachesAdapter() {
        ProviderFactory f;
        MockSeam seam{localCaps()};
        seam.install(f);
        ProviderChainOptions o;
        o.local = loopbackConfig();
        auto chain = f.build(o);
        QVERIFY(chain.ok());
        StructuredRequest bad = simpleRequest();
        bad.turns.clear();
        auto r = chain.value()->send(bad);
        QCOMPARE(r.failure.kind, FailureKind::InvalidRequest);
        QCOMPARE(seam.last->calls(), 0);
        QCOMPARE(chain.value()->budgetLedger().totals().attempts, 0);
        // MG-4612: validation sits inside the record layers, so the refusal is one failed record with no answer
        QCOMPARE(chain.value()->audit().records.size(), std::size_t{1});
        QCOMPARE(QString::fromStdString(chain.value()->audit().records.front().failureCode), QString::fromStdString(r.failure.code));
        QVERIFY(chain.value()->audit().records.front().responseHash.empty());
    }

    void malformedToolCallsAreRejected() {
        ProviderFactory f;
        MockSeam seam{localCaps()};
        auto r = okResponse();
        r.toolCalls = {ToolCall{"", "bad name!", Json::object()}};
        r.stopReason = StopReason::ToolUse;
        seam.script = {r};
        seam.install(f);
        ProviderChainOptions o;
        o.local = loopbackConfig();
        auto chain = f.build(o);
        QVERIFY(chain.ok());
        auto resp = chain.value()->send(simpleRequest());
        QVERIFY(!resp.ok);
        QCOMPARE(resp.failure.kind, FailureKind::MalformedResponse);
    }

    void validationLayerRejectsMalformedToolCallsItself() {
        // A raw adapter that does no validation of its own: only the chain's validation layer can catch this answer.
        struct RawAdapter : ModelProvider {
            std::string name() const override { return "raw-test-adapter"; }
            bool isMock() const override { return true; }
            ProviderCapabilities capabilities() const override { return localCompatibleCapabilities(false); }
            StructuredResponse send(const StructuredRequest&) override {
                StructuredResponse r = okResponse();
                r.toolCalls = {ToolCall{"", "", Json::object()}};
                return r;
            }
        };
        ProviderFactory f;
        f.setAdapterBuilder([](const AdapterSpec&) -> std::unique_ptr<ModelProvider> { return std::make_unique<RawAdapter>(); });
        ProviderChainOptions o;
        o.local = loopbackConfig();
        auto chain = f.build(o);
        QVERIFY(chain.ok());
        auto resp = chain.value()->send(simpleRequest());
        QVERIFY(!resp.ok);
        QCOMPARE(resp.failure.kind, FailureKind::MalformedResponse);
        QCOMPARE(QString::fromStdString(resp.failure.code), QString("provider.malformed"));
    }

    void budgetExhaustionNeverReachesAdapter() {
        ProviderFactory f;
        MockSeam seam{localCaps()};
        seam.install(f);
        ProviderChainOptions o;
        o.local = loopbackConfig();
        BudgetLimits lim;
        lim.maxRequests = 1;
        lim.maxRateLimitRetries = 0;
        o.budget = lim;
        auto chain = f.build(o);
        QVERIFY(chain.ok());
        QVERIFY(chain.value()->send(simpleRequest()).ok);
        auto second = chain.value()->send(simpleRequest());
        QVERIFY(!second.ok);
        QCOMPARE(second.failure.kind, FailureKind::LimitExceeded);
        QCOMPARE(seam.last->calls(), 1);
    }

    // MG-485: the workspace budget layer reserves durably before the adapter is reached and refuses past the limit.
    void persistentBudgetLayerReservesBeforeAdapter() {
        auto store = std::make_shared<mg::ws::MemoryWorkspaceStore>();
        mg::ws::ProviderBudgetLedger ledger(*store);
        mg::ws::BudgetLimitValues lim;
        lim.maxRequests = 2;
        QVERIFY(ledger.openSession("factory-test", lim).ok());
        ProviderFactory f;
        MockSeam seam{localCaps()};
        seam.script = {okResponse(), okResponse(), okResponse()};
        seam.install(f);
        ProviderChainOptions o;
        o.local = loopbackConfig();
        o.persistentBudget = ProviderChainOptions::PersistentBudget{std::make_shared<mg::ws::DirectBudgetPort>(*store), "factory-test",
                                                                    "melody", "prof_local"};
        auto chain = f.build(std::move(o));
        QVERIFY2(chain.ok(), chain.ok() ? "" : chain.error().message.c_str());
        const std::vector<std::string> want{"audit", "validation", "private_gate", "privacy", "budget", "persistent_budget", "private_check", "adapter"};
        QCOMPARE(chain.value()->layers(), want);
        QVERIFY(chain.value()->send(simpleRequest()).ok);
        QVERIFY(chain.value()->send(simpleRequest()).ok);
        auto third = chain.value()->send(simpleRequest());
        QVERIFY(!third.ok);
        QCOMPARE(QString::fromStdString(third.failure.code), QStringLiteral("budget.persistent_refused"));
        QCOMPARE(seam.last->calls(), 2);  // refused before the adapter
        auto u = ledger.usage("factory-test");
        QVERIFY(u.ok());
        QCOMPARE(u->requests, std::int64_t{2});
        QCOMPARE(u->inputTokens, std::int64_t{6});  // reported usage (3 + 3) replaced the reservations
        ProviderChainOptions bad;
        bad.local = loopbackConfig();
        bad.persistentBudget = ProviderChainOptions::PersistentBudget{};
        auto refused = f.build(std::move(bad));
        QVERIFY(!refused.ok());
        QCOMPARE(QString::fromStdString(refused.error().code), QStringLiteral("factory.persistent_budget"));
    }

    // MG-1228: with a call identity log every request that reaches the adapter is recorded before it, with the values of
    // its route; a request an outer layer refuses is not recorded; a failing log stops the send.
    void callIdentityLayerRecordsEachSend() {
        QTemporaryDir dir;
        auto log = std::make_shared<CallIdentityLog>(std::filesystem::path(dir.filePath("calls.jsonl").toStdU16String()));
        ProviderFactory f;
        MockSeam seam{localCaps()};
        seam.script = {okResponse(), okResponse(), okResponse()};
        seam.install(f);
        f.setCallIdentityLog(log);
        ProviderChainOptions o;
        o.local = loopbackConfig();
        o.local->temperature = 0.35;
        BudgetLimits lim;
        lim.maxRequests = 2;
        lim.maxRateLimitRetries = 0;
        o.budget = lim;
        auto chain = f.build(std::move(o));
        QVERIFY2(chain.ok(), chain.ok() ? "" : chain.error().message.c_str());
        const std::vector<std::string> want{"audit", "validation", "private_gate", "privacy", "budget", "private_check", "call_identity", "adapter"};
        QCOMPARE(chain.value()->layers(), want);
        QVERIFY(chain.value()->send(simpleRequest()).ok);
        QVERIFY(chain.value()->send(simpleRequest()).ok);
        QVERIFY(!chain.value()->send(simpleRequest()).ok);  // refused by the budget: never reached the adapter
        auto c = log->readAll();
        QVERIFY(c.ok());
        QCOMPARE(c.value().records.size(), std::size_t(2));
        const auto& r = c.value().records[1];
        QCOMPARE(r.call, std::int64_t{2});
        QCOMPARE(QString::fromStdString(r.model), QString("mock-model"));
        QVERIFY(r.temperature == SamplerField::sent(0.35) && r.topP == SamplerField::sent(0.9) && r.seed == SamplerField::providerDefault());
        QVERIFY(r.maxTokens == SamplerField::sent(16) && !r.weightsSha256.known && !r.weightsSha256.reason.empty());

        // The Claude route: no sampler field is sent, the runtime is not reported; numbering goes on in the same log.
        MockSeam cloud{claudeCapabilities()};
        cloud.install(f);
        ProviderChainOptions oc;
        oc.claude = ClaudeConfig{};
        oc.claude->consent = [] { return true; };
        auto cc = f.build(std::move(oc));
        QVERIFY2(cc.ok(), cc.ok() ? "" : cc.error().message.c_str());
        log->failNextAppend = true;
        auto refused = cc.value()->send(simpleRequest());
        QVERIFY(!refused.ok);
        QCOMPARE(QString::fromStdString(refused.failure.code), QString("identity.write_failed"));
        QCOMPARE(cloud.last->calls(), 0);
        QVERIFY(cc.value()->send(simpleRequest()).ok);
        auto c2 = log->readAll();
        QVERIFY(c2.ok());
        QCOMPARE(c2.value().records.size(), std::size_t(3));
        const auto& q = c2.value().records[2];
        QCOMPARE(q.call, std::int64_t{3});
        QVERIFY(q.temperature == SamplerField::providerDefault() && q.topP == SamplerField::providerDefault());
        QCOMPARE(QString::fromStdString(q.runtimeName.reason), QString::fromLatin1(kCloudRuntimeReason));
    }

    // MG-1228: an address typed with a user name and password. The real adapter refuses it (networking is offline here) only
    // after the record is written, so the record must not hold the address.
    void callIdentityLogHoldsNoTypedCredentials() {
        QTemporaryDir dir;
        auto log = std::make_shared<CallIdentityLog>(std::filesystem::path(dir.filePath("calls.jsonl").toStdU16String()));
        ProviderFactory f;  // no adapter seam: the real adapter, which refuses before any connection
        f.setCallIdentityLog(log);
        ProviderChainOptions o;
        o.local = loopbackConfig();
        o.local->baseUrl = "http://planted-user:planted-pass@127.0.0.1:9/v1";
        auto chain = f.build(std::move(o));
        QVERIFY2(chain.ok(), chain.ok() ? "" : chain.error().message.c_str());
        QVERIFY(!chain.value()->send(simpleRequest()).ok);
        QFile file(dir.filePath("calls.jsonl"));
        QVERIFY(file.open(QIODevice::ReadOnly));
        const QByteArray text = file.readAll();
        QVERIFY(text.contains("\"provider_kind\":\"local-compatible\"") && text.contains("mock-model"));  // the record exists
        QVERIFY2(!text.contains("planted-user") && !text.contains("planted-pass") && !text.contains("127.0.0.1"), text.constData());
        // The provider's name, which audit records and messages show, has no user name or password either.
        QCOMPARE(QString::fromStdString(chain.value()->name()), QString("openai-compatible@127.0.0.1:9"));
    }

    // MG-490: the workspace audit layer records every exchange (with its MG-485 attempt) and never the text.
    void persistentAuditLayerRecordsExchanges() {
        auto store = std::make_shared<mg::ws::MemoryWorkspaceStore>();
        mg::ws::BudgetLimitValues lim;
        lim.maxRequests = 1;
        QVERIFY(mg::ws::ProviderBudgetLedger(*store).openSession("audit-test", lim).ok());
        ProviderFactory f;
        MockSeam seam{localCaps()};
        seam.script = {okResponse("ANSWER-TEXT-XYZ")};
        seam.install(f);
        ProviderChainOptions o;
        o.local = loopbackConfig();
        o.persistentBudget = ProviderChainOptions::PersistentBudget{std::make_shared<mg::ws::DirectBudgetPort>(*store), "audit-test",
                                                                    "melody", "prof_local"};
        o.persistentAudit = ProviderChainOptions::PersistentAudit{std::make_shared<mg::ws::DirectAuditPort>(*store), "audit-test",
                                                                  "melody", "prof_local"};
        auto chain = f.build(std::move(o));
        QVERIFY2(chain.ok(), chain.ok() ? "" : chain.error().message.c_str());
        const std::vector<std::string> want{"audit", "persistent_audit", "validation", "private_gate", "privacy", "budget", "persistent_budget", "private_check", "adapter"};
        QCOMPARE(chain.value()->layers(), want);
        QVERIFY(chain.value()->send(simpleRequest()).ok);
        QVERIFY(!chain.value()->send(simpleRequest()).ok);  // budget refusal is audited too
        QCOMPARE(chain.value()->persistentAudit()->auditFailures(), 0);
        auto rows = mg::ws::ProviderAuditLog(*store).entries(10);
        QVERIFY(rows.ok());
        QCOMPARE(rows.value().size(), std::size_t(2));
        QVERIFY(rows.value()[0].outcome == mg::ws::AuditOutcome::Completed && rows.value()[0].attempt);
        QVERIFY(rows.value()[1].outcome == mg::ws::AuditOutcome::Refused);
        QCOMPARE(QString::fromStdString(rows.value()[0].requestHash), QString::fromStdString(chain.value()->audit().records.front().requestHash));
        QVERIFY(rows.value()[0].responseHash && *rows.value()[0].responseHash == chain.value()->audit().records.front().responseHash);
    }

    void defaultBudgetNeverRetriesRateLimits() {
        ProviderFactory f;
        MockSeam seam{localCaps()};
        auto limited = failResponse(FailureKind::RateLimited, 429);
        limited.failure.retryable = true;
        limited.failure.retryAfterMs = 1;
        seam.script = {limited};
        seam.install(f);
        ProviderChainOptions o;
        o.local = loopbackConfig();
        auto chain = f.build(o);
        QVERIFY(chain.ok());
        QCOMPARE(chain.value()->send(simpleRequest()).failure.kind, FailureKind::RateLimited);
        QCOMPARE(seam.last->calls(), 1);  // no automatic retry: the request count of every entry point is unchanged
    }

    // MG-494 (b): exactly one retry owner. The pipeline's in-memory loop multiplies calls when enabled; a chain owned by
    // the durable MG-372 policy makes one call per send and refuses to be built with in-pipeline retries.
    void durablePolicyOwnsRetries() {
        auto limited = failResponse(FailureKind::RateLimited, 429);
        limited.failure.retryable = true;
        limited.failure.retryAfterMs = 1;
        BudgetLimits retrying;
        retrying.maxRateLimitRetries = 2;
        {
            ProviderFactory f;
            MockSeam seam{localCaps()};
            seam.script = {limited};
            seam.install(f);
            ProviderChainOptions o;
            o.local = loopbackConfig();
            o.budget = retrying;
            auto chain = f.build(o);
            QVERIFY(chain.ok());
            QVERIFY(chain.value()->retryOwner() == RetryOwner::Pipeline);
            QVERIFY(!chain.value()->send(simpleRequest()).ok);
            QCOMPARE(seam.last->calls(), 3);  // what a doubled retry would multiply
        }
        ProviderFactory f;
        MockSeam seam{localCaps()};
        seam.script = {limited};
        seam.install(f);
        std::vector<ChainRecord> records;
        f.setObserver([&](const ChainRecord& r) { records.push_back(r); });
        ProviderChainOptions nested;
        nested.local = loopbackConfig();
        nested.budget = retrying;
        nested.retryOwner = RetryOwner::DurablePolicy;
        auto refused = f.build(nested);
        QVERIFY(!refused.ok());
        QCOMPARE(QString::fromStdString(refused.error().code), QStringLiteral("factory.retry_owner"));
        QCOMPARE(seam.built, 0);
        ProviderChainOptions o;
        o.local = loopbackConfig();
        o.retryOwner = RetryOwner::DurablePolicy;
        auto chain = f.build(o);
        QVERIFY(chain.ok());
        QCOMPARE(records.size(), std::size_t(1));
        QCOMPARE(QString::fromStdString(records.front().retryOwner), QStringLiteral("durable_policy"));
        QVERIFY(!chain.value()->send(simpleRequest()).ok);
        QCOMPARE(seam.last->calls(), 1);
        QCOMPARE(QString::fromStdString(chain.value()->adoptReservation(mg::ws::ProviderAttemptId{}).error().code),
                 QStringLiteral("factory.no_persistent_budget"));
    }

    // MG-4822: a chain whose retries belong to the durable policy also keeps the hold after a rate limit: it repeats nothing by
    // itself, and the next request is held back.
    void durableChainWithTheHoldRepeatsNothing() {
        const auto limited = [](int waitMs) {
            StructuredResponse r;
            r.failure = makeFailure(FailureKind::RateLimited, "http.429", "slow down", 429, waitMs);
            return r;
        };
        const auto build = [](ProviderFactory& f) {
            ProviderChainOptions o;
            o.local = loopbackConfig();
            o.retryOwner = RetryOwner::DurablePolicy;
            o.holdNextAfterRateLimit = true;
            return f.build(o);
        };
        {
            ProviderFactory f;
            MockSeam seam{localCaps()};
            seam.script = {limited(1), okResponse()};
            seam.install(f);
            auto chain = build(f);
            QVERIFY(chain.ok());
            QVERIFY(!chain.value()->send(simpleRequest()).ok);  // a wait of 1 ms: a loop that repeats would have done so
            QCOMPARE(seam.last->calls(), 1);
            QVERIFY(chain.value()->send(simpleRequest()).ok);  // the caller's own next request
            QCOMPARE(seam.last->calls(), 2);
        }
        ProviderFactory f;
        MockSeam seam{localCaps()};
        seam.script = {limited(90'000), okResponse()};
        seam.install(f);
        auto chain = build(f);
        QVERIFY(chain.ok());
        QVERIFY(!chain.value()->send(simpleRequest()).ok);
        const auto next = chain.value()->send(simpleRequest());
        QCOMPARE(QString::fromStdString(next.failure.code), QString::fromUtf8(kRateLimitWaitCode));
        QCOMPARE(seam.last->calls(), 1);
    }

    // MG-494 (a) + (b): an MG-372 retry chain through a factory chain with a workspace budget. Every attempt's ledger
    // reservation is made first, linked by its journal intent and adopted by the chain's persistent budget layer, so the
    // journal view, the ledger view and the single accounted total agree, with one adapter call per journal attempt.
    void factoryChainChargesRetryChainOnce() {
        auto store = std::make_shared<mg::ws::MemoryWorkspaceStore>();
        resume_routing::Ids ids;
        const std::string setupFailure = resume_routing::setup(*store, ids);
        QVERIFY2(setupFailure.empty(), setupFailure.c_str());
        ProviderFactory f;
        MockSeam seam{localCaps()};
        StructuredResponse unsent;  // a host-name lookup failure: proven unsent, the only automatic retry (owner rule)
        unsent.failure = makeFailure(FailureKind::PolicyRefused, "net.dns_failed", "scripted failure");
        seam.script = {unsent, okResponse()};
        seam.install(f);
        auto port = std::make_shared<mg::ws::DirectBudgetPort>(*store);
        ProviderChainOptions o;
        o.local = loopbackConfig();
        o.retryOwner = RetryOwner::DurablePolicy;
        o.prices = resume_routing::prices();
        o.persistentBudget = ProviderChainOptions::PersistentBudget{port, resume_routing::kLabel, "melody", "pp_00112233aabbccdd"};
        auto chain = f.build(std::move(o));
        QVERIFY2(chain.ok(), chain.ok() ? "" : chain.error().message.c_str());
        mg::ws::RequestJournal journal(*store);
        mg::ws::RetryPolicy policy(journal);
        const auto req = simpleRequest();
        auto reservation = chain.value()->reservationFor(req);
        QVERIFY(reservation.ok());
        mg::ws::RetryRunOptions ro;
        ro.ledger = mg::ws::RetryRunOptions::LedgerLink{port.get(), reservation.value(),
                                                        [&](const mg::ws::ProviderAttemptId& id) { return chain.value()->adoptReservation(id); }};
        mg::ws::IntentInput first;
        first.task = ids.task;
        first.requestDigest = std::string(64, 'e');
        auto run = mg::ws::runWithRetryPolicy(policy, *chain.value(), req, first, ro);
        QVERIFY2(run.ok(), run.ok() ? "" : run.error().message.c_str());
        QVERIFY(run.value().succeeded);
        QCOMPARE(run.value().attempts.size(), std::size_t(2));
        QCOMPARE(seam.last->calls(), 2);  // one adapter call per journal attempt: retries are not doubled
        mg::ws::ProviderBudgetLedger ledger(*store);
        auto rows = ledger.attempts(resume_routing::kLabel);
        QVERIFY(rows.ok());
        QCOMPARE(rows.value().size(), std::size_t(2));
        auto j = journal.budgetUsage(ids.session);
        auto l = ledger.usage(resume_routing::kLabel);
        auto total = journal.accountedMicros(ids.session, resume_routing::kLabel);
        QVERIFY(j.ok() && l.ok() && total.ok());
        QVERIFY(l.value().knownCostMicros > 0);
        QCOMPARE(j.value().countedMicros, l.value().knownCostMicros);
        QCOMPARE(total.value(), l.value().knownCostMicros);
    }

    void failoverOnlyOnUnusableKeys_data() {
        QTest::addColumn<int>("kind");
        QTest::addColumn<int>("status");
        QTest::addColumn<bool>("switches");
        QTest::newRow("401") << int(FailureKind::Authentication) << 401 << true;
        QTest::newRow("403") << int(FailureKind::Permission) << 403 << true;
        QTest::newRow("429") << int(FailureKind::RateLimited) << 429 << false;
        QTest::newRow("400 spend limit") << int(FailureKind::SpendLimit) << 400 << false;
        QTest::newRow("529") << int(FailureKind::Overloaded) << 529 << false;
    }
    void failoverOnlyOnUnusableKeys() {
        QFETCH(int, kind);
        QFETCH(int, status);
        QFETCH(bool, switches);
        QTemporaryDir dir;
        ConsentStore store(dir.filePath("consent.ini"));
        ConsentRequest req;
        req.providerName = "mock";
        req.destination = "https://example.invalid:443";
        req.model = "mock-model";
        store.grant(req, ConsentScope::Session);
        ProviderFactory f;
        MockSeam seam{claudeCapabilities()};
        seam.script = {failResponse(static_cast<FailureKind>(kind), status), okResponse()};
        seam.install(f);
        auto pool = std::make_shared<AccountPool>();
        pool->setAccounts({{"account-a", "sk-ant-api03-FAKEFAKEFAKE-aaaaaaaaaaaaaaaaaaaa-QA11", 1, 2},
                           {"account-b", "sk-ant-api03-FAKEFAKEFAKE-bbbbbbbbbbbbbbbbbbbb-QB22", 4, 5}});
        pool->selectIndex(0);
        std::vector<AccountNotice> notices;
        ProviderChainOptions o;
        o.claude = ClaudeConfig{};
        o.consentStore = &store;
        o.consentRequest = req;
        o.accounts = pool;
        o.accountNotices = [&notices](const AccountNotice& n) { notices.push_back(n); };
        auto chain = f.build(o);
        QVERIFY(chain.ok());
        auto r = chain.value()->send(simpleRequest());
        QCOMPARE(r.ok, switches);
        QCOMPARE(pool->activeIndex(), switches ? 1 : 0);
        QCOMPARE(seam.last->calls(), switches ? 2 : 1);
        if (switches) {
            QVERIFY(!notices.empty());
            QCOMPARE(notices.front().kind, AccountNoticeKind::Switched);
        }
    }

    // MG-493: rate limit, overload and spend limit pause the work through the full chain: one adapter call, no account
    // switch, no other provider, a pending pause in the workspace with the MG-485 attempt; 401 still fails over.
    void failoverPolicyPausesLimits_data() {
        QTest::addColumn<int>("kind");
        QTest::addColumn<int>("status");
        QTest::addColumn<bool>("pauses");
        QTest::newRow("rate limit 429") << int(FailureKind::RateLimited) << 429 << true;
        QTest::newRow("overloaded 529") << int(FailureKind::Overloaded) << 529 << true;
        QTest::newRow("spend limit 402") << int(FailureKind::SpendLimit) << 402 << true;
        QTest::newRow("authentication 401") << int(FailureKind::Authentication) << 401 << false;
    }
    void failoverPolicyPausesLimits() {
        QFETCH(int, kind);
        QFETCH(int, status);
        QFETCH(bool, pauses);
        QTemporaryDir dir;
        ConsentStore consent(dir.filePath("consent.ini"));
        ConsentRequest req;
        req.providerName = "mock";
        req.destination = "https://example.invalid:443";
        req.model = "mock-model";
        consent.grant(req, ConsentScope::Session);
        auto ws = std::make_shared<mg::ws::MemoryWorkspaceStore>();
        QVERIFY(mg::ws::WorkspaceService::create(*ws, "failover").ok());
        QVERIFY(mg::ws::ProviderBudgetLedger(*ws).openSession("failover-test", mg::ws::BudgetLimitValues{}).ok());
        ProviderFactory f;
        MockSeam seam{claudeCapabilities()};
        auto first = failResponse(static_cast<FailureKind>(kind), status);
        first.failure.retryable = true;
        first.failure.retryAfterMs = 1;
        seam.script = {first, okResponse()};
        seam.install(f);
        auto pool = std::make_shared<AccountPool>();
        pool->setAccounts({{"account-a", "sk-ant-api03-FAKEFAKEFAKE-aaaaaaaaaaaaaaaaaaaa-QA11", 1, 2},
                           {"account-b", "sk-ant-api03-FAKEFAKEFAKE-bbbbbbbbbbbbbbbbbbbb-QB22", 4, 5}});
        pool->selectIndex(0);
        ProviderChainOptions o;
        o.claude = ClaudeConfig{};
        o.consentStore = &consent;
        o.consentRequest = req;
        o.accounts = pool;
        BudgetLimits retrying;
        retrying.maxRateLimitRetries = 2;  // even with retries configured, a pause is never retried automatically
        o.budget = retrying;
        o.persistentBudget = ProviderChainOptions::PersistentBudget{std::make_shared<mg::ws::DirectBudgetPort>(*ws), "failover-test",
                                                                    "melody", "prof_claude"};
        o.failoverPolicy = ProviderChainOptions::FailoverPolicy{std::make_shared<mg::ws::DirectPausePort>(*ws)};
        auto chain = f.build(std::move(o));
        QVERIFY2(chain.ok(), chain.ok() ? "" : chain.error().message.c_str());
        const auto& layers = chain.value()->layers();
        const auto budgetAt = std::find(layers.begin(), layers.end(), "budget");
        QVERIFY(budgetAt != layers.end() && *(budgetAt + 1) == "failover_policy" && *(budgetAt + 2) == "persistent_budget");
        auto r = chain.value()->send(simpleRequest());
        auto pending = mg::ws::ProviderPauseLog(*ws).pending();
        QVERIFY(pending.ok());
        if (pauses) {
            QVERIFY(!r.ok);
            QVERIFY(!r.failure.retryable);
            QCOMPARE(seam.last->calls(), 1);       // no automatic retry, no other provider
            QCOMPARE(pool->activeIndex(), 0);      // no account switch to evade the limit
            QCOMPARE(pending.value().size(), std::size_t(1));
        } else {
            QVERIFY(r.ok);                          // existing key-file failover: the second account answered
            QCOMPARE(pool->activeIndex(), 1);
            QCOMPARE(seam.last->calls(), 2);
            QVERIFY(pending.value().empty());
        }
    }

    void completeMatchesCompatibleSemantics() {
        ProviderFactory f;
        MockSeam seam{localCaps()};
        seam.install(f);
        ProviderChainOptions o;
        o.local = loopbackConfig();
        auto chain = f.build(o);
        QVERIFY(chain.ok());
        QVERIFY(!chain.value()->complete("sys", "user text").ok);  // MG-4338: what the text holds of a song isn't said
        QCOMPARE(seam.last->calls(), 0);
        chain.value()->stateContent(mg::ai::SongContent::noSong());
        auto r = chain.value()->complete("sys", "user text");
        QVERIFY(r.ok);
        QCOMPARE(QString::fromStdString(seam.last->lastRequest().model), QString("mock-model"));
        QCOMPARE(seam.last->lastRequest().maxTokens, 64);
        QCOMPARE(QString::fromStdString(seam.last->lastRequest().system), QString("sys"));
        // A failure reports the configured model, as OpenAiCompatibleProvider::complete does.
        MockSeam failing{localCaps()};
        failing.script = {failResponse(FailureKind::ServerError, 500)};
        failing.install(f);
        auto chain2 = f.build(o);
        QVERIFY(chain2.ok());
        chain2.value()->stateContent(mg::ai::SongContent::noSong());
        auto r2 = chain2.value()->complete("sys", "user");
        QVERIFY(!r2.ok);
        QCOMPARE(QString::fromStdString(r2.model), QString("mock-model"));
        QVERIFY(!r2.error.empty());
    }

    void suppliedAuditIsUsed() {
        ProviderFactory f;
        MockSeam seam{localCaps()};
        seam.install(f);
        SessionAudit audit;
        ProviderChainOptions o;
        o.local = loopbackConfig();
        o.audit = &audit;
        o.auditTranscript = true;
        auto chain = f.build(o);
        QVERIFY(chain.ok());
        QVERIFY(chain.value()->send(simpleRequest()).ok);
        QCOMPARE(audit.records.size(), std::size_t(1));
        QVERIFY(audit.records.front().transcript.has_value());
        QVERIFY(&chain.value()->audit() == &audit);
    }

    // MG-482 SC-003: a consent that is taken back stops the next request of a chain that was built, and had sent, with it.
    void revokedConsentStopsTheNextRequest() {
        QTemporaryDir dir;
        ConsentStore store(dir.filePath("consent.ini"));
        ConsentRequest req;
        req.providerName = "mock";
        req.destination = "https://example.invalid:443";
        req.model = "mock-model";
        store.grant(req, ConsentScope::Session);
        ProviderFactory f;
        MockSeam seam{claudeCapabilities()};
        seam.script = {okResponse(), okResponse()};
        seam.install(f);
        ProviderChainOptions o;
        o.claude = ClaudeConfig{};
        o.consentStore = &store;
        o.consentRequest = req;
        auto chain = f.build(o);
        QVERIFY(chain.ok());
        QVERIFY(chain.value()->send(simpleRequest()).ok);
        QCOMPARE(seam.last->calls(), 1);
        store.revoke(req);
        const auto r = chain.value()->send(simpleRequest());
        QVERIFY(!r.ok);
        QCOMPARE(r.failure.kind, FailureKind::ConsentRequired);
        QCOMPARE(seam.last->calls(), 1);
    }

    // MG-1693 FR-002, FR-003: the record of a request holds the context length that the settings of its own route hold; a local
    // route without one, and the Claude route, say why there is none.
    void contextLengthOfEachRoute() {
        QTemporaryDir dir;
        auto log = std::make_shared<CallIdentityLog>(std::filesystem::path(dir.filePath("calls.jsonl").toStdU16String()));
        ProviderFactory f;
        MockSeam local{localCaps()};
        local.install(f);
        f.setCallIdentityLog(log);
        for (const int tokens : {8192, 0}) {
            ProviderChainOptions o;
            o.local = loopbackConfig();
            o.local->contextTokens = tokens;
            auto chain = f.build(std::move(o));
            QVERIFY2(chain.ok(), chain.ok() ? "" : chain.error().message.c_str());
            QVERIFY(chain.value()->send(simpleRequest()).ok);
        }
        MockSeam cloud{claudeCapabilities()};
        cloud.install(f);
        ProviderChainOptions oc;
        oc.claude = ClaudeConfig{};
        oc.claude->consent = [] { return true; };
        auto cc = f.build(std::move(oc));
        QVERIFY2(cc.ok(), cc.ok() ? "" : cc.error().message.c_str());
        QVERIFY(cc.value()->send(simpleRequest()).ok);
        const auto all = log->readAll();
        QVERIFY(all.ok());
        QCOMPARE(all.value().records.size(), std::size_t(3));
        const auto length = [&all](std::size_t i) { return all.value().records[i].contextLength; };
        QVERIFY(length(0).known && length(0).value == "8192" && length(0).source == "settings");
        QVERIFY(!length(1).known && length(1).value.empty());
        QCOMPARE(QString::fromStdString(length(1).reason), QString::fromLatin1(kContextNotReportedReason));
        QVERIFY(!length(2).known);
        QCOMPARE(QString::fromStdString(length(2).reason), QString::fromLatin1(kCloudRuntimeReason));
    }
};

MG_QTEST_GUILESS_MAIN(test_provider_factory, ProviderFactoryTest)
#include "test_provider_factory.moc"
