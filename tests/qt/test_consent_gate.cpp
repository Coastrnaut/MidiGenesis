// MG-486 consent gate: denied or revoked consent yields zero requests on every provider path (all factory entry points,
// status checks and model listing), resume never re-authorizes, and the loopback exemption of MG-171 is an explicit,
// persisted policy ("exempt" by default, "require" on request) applied identically by the factory, the adapters, the
// capability flags and model listing. Every destination is a 127.0.0.1 mock server that counts connections; keys are
// fake. Protocol evidence only, never a real model.
#include "mg_test_main.h"
#include <QSettings>
#include <QTemporaryDir>
#include <QFile>
#include <QtTest>
#include <atomic>
#include <memory>
#include <vector>

#include "../support/mock_http_server.h"
#include "midigenesis/ai/budget.h"
#include "midigenesis/ai/consent_policy.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/qt/consent.h"
#include "midigenesis/qt/localserver.h"
#include "midigenesis/qt/provider_factory.h"
#include "midigenesis/qt/providersettings.h"

using namespace mg;
using namespace mg::ai;
using namespace mg::qt;
using mgtest::MockHttpServer;

namespace {

const QByteArray kClaudeOk =
    R"({"type":"message","role":"assistant","model":"claude-test-model","content":[{"type":"text","text":"ok"}],"stop_reason":"end_turn"})";
const QByteArray kChatOk =
    R"({"id":"x","model":"local-model","choices":[{"index":0,"message":{"role":"assistant","content":"ok"},"finish_reason":"stop"}],"usage":{"prompt_tokens":3,"completion_tokens":1}})";

const ProviderEntryPoint kEntries[] = {ProviderEntryPoint::StudioComposeClaude, ProviderEntryPoint::StudioComposeLocal, ProviderEntryPoint::ComposerSession,
                                       ProviderEntryPoint::ProviderStudioCheck, ProviderEntryPoint::ModelsConnectionTest, ProviderEntryPoint::SmokeTool,
                                       ProviderEntryPoint::HybridRunTool,        ProviderEntryPoint::Test};

ClaudeConfig claudeFor(const MockHttpServer& s, ConsentCheck consent) {
    ClaudeConfig c;
    c.baseUrl = QString("http://127.0.0.1:%1").arg(s.port());
    c.model = "claude-test-model";
    c.timeoutMs = 3000;
    c.maxTokens = 64;
    c.network.mode = NetworkMode::LocalOnly;
    c.credential = [] { return std::optional<QString>(QStringLiteral("test-key-fake-0000")); };
    c.consent = std::move(consent);
    return c;
}
LlmEndpointConfig localFor(const MockHttpServer& s, LoopbackConsent policy, ConsentCheck consent = {}) {
    LlmEndpointConfig c;
    c.baseUrl = s.url();
    c.model = "local-model";
    c.timeoutMs = 3000;
    c.maxTokens = 64;
    c.network.mode = NetworkMode::LocalOnly;
    c.consent = std::move(consent);
    c.consentPolicy.loopback = policy;
    return c;
}
ConsentRequest requestFor(const MockHttpServer& s, const QString& model) {
    ConsentRequest r;
    r.providerName = "test-provider";
    r.destination = QString("http://127.0.0.1:%1").arg(s.port());
    r.dataCategories = defaultDataCategories();
    r.model = model;
    r.maxOutputTokensPerRequest = 256;
    return r;
}
StructuredRequest req() {
    StructuredRequest r;
    r.content = mg::ai::SongContent::noSong();
    r.system = "system";
    r.turns = {{"user", "hello", {}, {}}};
    r.maxTokens = 16;
    return r;
}
ConsentCheck no() { return [] { return false; }; }

// Does something while a request waits. No real time passes.
struct WaitingClock : BudgetClock {
    std::int64_t now = 1'000'000;
    int waits = 0;
    std::function<void()> meanwhile;
    std::int64_t nowMs() override { return now; }
    bool sleepMs(std::int64_t ms, const std::atomic<bool>&) override {
        now += ms;
        ++waits;
        if (meanwhile) meanwhile();
        return true;
    }
};

}  // namespace

class ConsentGateTest : public QObject {
    Q_OBJECT
private slots:
    // US1: every entry point without consent -> consent_required and 0 connections (Claude and remote-class local).
    void everyEntryPointSendsNothingWithoutConsent() {
        for (auto e : kEntries) {
            MockHttpServer srv;
            srv.body = kClaudeOk;
            ProviderFactory f;
            ProviderChainOptions o;
            o.entry = e;
            o.claude = claudeFor(srv, no());
            auto chain = f.build(std::move(o));
            QVERIFY2(chain, entryPointName(e).c_str());
            const auto r = chain.value()->send(req());
            QCOMPARE(int(r.failure.kind), int(FailureKind::ConsentRequired));
            QCOMPARE(srv.connections, 0);
        }
        for (auto e : kEntries) {  // a loopback local server under the "require" policy behaves the same way
            MockHttpServer srv;
            srv.body = kChatOk;
            ProviderFactory f;
            ProviderChainOptions o;
            o.entry = e;
            o.local = localFor(srv, LoopbackConsent::Require, no());
            auto chain = f.build(std::move(o));
            QVERIFY2(chain, entryPointName(e).c_str());
            const auto r = chain.value()->send(req());
            QCOMPARE(int(r.failure.kind), int(FailureKind::ConsentRequired));
            QCOMPARE(srv.connections, 0);
        }
    }

    // US1: the factory refuses to build a chain that would need consent and has no consent source.
    void factoryRefusesMissingConsentSource() {
        MockHttpServer srv;
        ProviderFactory f;
        ProviderChainOptions o;
        o.entry = ProviderEntryPoint::ModelsConnectionTest;
        o.local = localFor(srv, LoopbackConsent::Require);
        auto chain = f.build(std::move(o));
        QVERIFY(!chain);
        QCOMPARE(QString::fromStdString(chain.error().code), QString("factory.consent_missing"));
        // A substituted adapter cannot weaken the policy: its capabilities say "no consent", the policy says "require".
        ProviderFactory g;
        g.setAdapterBuilder([](const AdapterSpec&) -> std::unique_ptr<ModelProvider> {
            return std::make_unique<ScriptedModelProvider>("mock", localCompatibleCapabilities(false), std::vector<StructuredResponse>{});
        });
        ProviderChainOptions p;
        p.local = localFor(srv, LoopbackConsent::Require);
        auto c2 = g.build(std::move(p));
        QVERIFY(!c2);
        QCOMPARE(QString::fromStdString(c2.error().code), QString("factory.consent_missing"));
        QCOMPARE(srv.connections, 0);
    }

    // US1/US3: a consent gate on the store refuses a loopback endpoint under "require" even when the adapter's own
    // capabilities were substituted; the chain record shows the decision.
    void gateForcedByPolicyAndRecorded() {
        MockHttpServer srv;
        srv.body = kChatOk;
        QTemporaryDir d;
        ConsentStore store(d.filePath("c.ini"));
        const auto cr = requestFor(srv, "local-model");
        ProviderFactory f;
        std::vector<ChainRecord> records;
        f.setObserver([&](const ChainRecord& r) { records.push_back(r); });
        int sends = 0;
        f.setAdapterBuilder([&](const AdapterSpec&) -> std::unique_ptr<ModelProvider> {
            StructuredResponse ok;
            ok.ok = true;
            ok.text = "ok";
            auto p = std::make_unique<ScriptedModelProvider>("mock", localCompatibleCapabilities(false), std::vector<StructuredResponse>{ok});
            ++sends;
            return p;
        });
        ProviderChainOptions o;
        o.local = localFor(srv, LoopbackConsent::Require);
        o.consentStore = &store;
        o.consentRequest = cr;
        auto chain = f.build(std::move(o));
        QVERIFY(chain);
        const auto r = chain.value()->send(req());
        QCOMPARE(int(r.failure.kind), int(FailureKind::ConsentRequired));
        auto* mock = dynamic_cast<ScriptedModelProvider*>(&chain.value()->adapter());
        QVERIFY(mock);
        QCOMPARE(mock->calls(), 0);
        QCOMPARE(records.size(), std::size_t(1));
        QVERIFY(records[0].consentRequired);
        QCOMPARE(QString::fromStdString(records[0].consentSource), QString("gate"));
        // Default policy: exempt, no consent source needed, recorded as such.
        ProviderChainOptions e;
        e.local = localFor(srv, LoopbackConsent::Exempt);
        QVERIFY(f.build(std::move(e)));
        QVERIFY(!records.back().consentRequired);
        QCOMPARE(QString::fromStdString(records.back().consentSource), QString("none"));
    }

    // US3: MG-171 preserved under the default policy: a loopback chain without any consent source builds and sends.
    void defaultPolicyKeepsLoopbackExemption() {
        MockHttpServer srv;
        srv.body = kChatOk;
        ProviderFactory f;
        ProviderChainOptions o;
        o.entry = ProviderEntryPoint::StudioComposeLocal;
        o.local = localFor(srv, LoopbackConsent::Exempt);
        auto chain = f.build(std::move(o));
        QVERIFY(chain);
        const auto r = chain.value()->send(req());
        QVERIFY2(r.ok, describeFailure(r.failure).c_str());
        QCOMPARE(srv.connections, 1);
        // With "require" and an affirmative embedded check, the same loopback server is contacted.
        ProviderChainOptions p;
        p.local = localFor(srv, LoopbackConsent::Require, [] { return true; });
        auto c2 = f.build(std::move(p));
        QVERIFY(c2);
        QVERIFY(c2.value()->send(req()).ok);
        QCOMPARE(srv.connections, 2);
    }

    // US1: model listing (a status action) follows the same rule; no exemption.
    void modelListingNeedsConsentUnderRequire() {
        MockHttpServer srv;
        srv.body = R"({"data":[{"id":"local-model"}]})";
        std::atomic<bool> cancel{false};
        auto refused = listCompatibleModels(localFor(srv, LoopbackConsent::Require), cancel);
        QVERIFY(!refused.ok);
        QCOMPARE(QString::fromStdString(refused.failure.code), QString("consent.required"));
        QCOMPARE(srv.connections, 0);
        auto denied = listCompatibleModels(localFor(srv, LoopbackConsent::Require, no()), cancel);
        QVERIFY(!denied.ok);
        QCOMPARE(srv.connections, 0);
        auto allowed = listCompatibleModels(localFor(srv, LoopbackConsent::Require, [] { return true; }), cancel);
        QVERIFY2(allowed.ok, describeFailure(allowed.failure).c_str());
        QCOMPARE(srv.connections, 1);
        auto exempt = listCompatibleModels(localFor(srv, LoopbackConsent::Exempt), cancel);  // MG-171 default
        QVERIFY(exempt.ok);
        QCOMPARE(srv.connections, 2);
    }

    // US2: revocation is final for the chain; a later grant does not reopen it.
    void revocationIsFinalEvenAfterRegrant() {
        MockHttpServer srv;
        srv.body = kClaudeOk;
        QTemporaryDir d;
        ConsentStore store(d.filePath("c.ini"));
        const auto cr = requestFor(srv, "claude-test-model");
        store.grant(cr, ConsentScope::Session);
        ProviderFactory f;
        ProviderChainOptions o;
        o.entry = ProviderEntryPoint::ComposerSession;
        o.claude = claudeFor(srv, [] { return true; });
        o.consentStore = &store;
        o.consentRequest = cr;
        auto chain = f.build(std::move(o));
        QVERIFY(chain);
        QVERIFY(chain.value()->send(req()).ok);
        QCOMPARE(srv.connections, 1);
        store.revoke(cr);
        auto r = chain.value()->send(req());
        QCOMPARE(QString::fromStdString(r.failure.code), QString("consent.revoked"));
        store.grant(cr, ConsentScope::Persistent);  // the user allows again, but this chain stays closed
        r = chain.value()->send(req());
        QCOMPARE(QString::fromStdString(r.failure.code), QString("consent.revoked"));
        QCOMPARE(srv.connections, 1);
        // Revoking one destination does not touch another destination's grant.
        ConsentRequest other = cr;
        other.model = "another-model";
        store.grant(other, ConsentScope::Session);
        store.revoke(cr);
        QVERIFY(store.grantFor(other) == ConsentScope::Session);
    }

    // MG-4365 US1: a second window with a connection that is open. Its consent, "always" or "this session", is withdrawn in
    // another window or on the command line: its next send asks and nothing goes out; after a new yes it sends again.
    void openWindowObeysAWithdrawalMadeElsewhere() {
        for (const ConsentScope scope : {ConsentScope::Persistent, ConsentScope::Session}) {
            for (const bool byCommand : {false, true}) {
                MockHttpServer srv;
                srv.body = kClaudeOk;
                QTemporaryDir d;
                ConsentStore here(d.filePath("c.ini"));
                const auto cr = requestFor(srv, "claude-test-model");
                here.grant(cr, scope);
                ProviderFactory f;
                ProviderChainOptions o;
                o.entry = ProviderEntryPoint::ComposerSession;
                o.claude = claudeFor(srv, consentCheckFor(here, cr));
                o.consentStore = &here;
                o.consentRequest = cr;
                auto chain = f.build(std::move(o));
                QVERIFY(chain);
                QVERIFY(chain.value()->send(req()).ok);
                QCOMPARE(srv.connections, 1);
                const ConsentCheck job = here.standaloneCheck(cr);
                QVERIFY(job());
                if (byCommand) {
                    QVERIFY(ws::ConsentStoreFile(mg::pathFromUtf8(here.storePath().toStdString())).withdraw(ws::Withdrawal::all("cli")).stored.ok());
                } else {
                    ConsentStore there(d.filePath("c.ini"));  // the other window
                    QVERIFY(!there.revoke(cr).notStored);
                }
                const auto r = chain.value()->send(req());
                QCOMPARE(int(r.failure.kind), int(FailureKind::ConsentRequired));
                QVERIFY(here.grantFor(cr) == ConsentScope::None && !job());
                QCOMPARE(srv.connections, 1);
                here.grant(cr, scope);  // the person says yes again
                QVERIFY(chain.value()->send(req()).ok);
                QCOMPARE(srv.connections, 2);
            }
        }
    }
    // MG-4365 US1: the withdrawal comes while a request waits: after the provider's "too many requests", or for its turn within the
    // requests a minute. When the wait is over, nothing leaves.
    void withdrawalWhileARequestWaits_data() {
        QTest::addColumn<bool>("rateLimited");
        QTest::addColumn<QString>("by");  // empty: nobody withdraws, and the request goes out
        for (const bool limited : {true, false})
            for (const char* by : {"", "this window", "another window", "the command line"})
                QTest::addRow("%s, %s", limited ? "too many requests" : "requests a minute", *by ? by : "nobody") << limited << QString(by);
    }
    void withdrawalWhileARequestWaits() {
        QFETCH(bool, rateLimited);
        QFETCH(QString, by);
        QTemporaryDir d;
        ConsentStore here(d.filePath("c.ini"));
        ConsentRequest cr;
        cr.providerName = "mock";
        cr.destination = "https://example.invalid";
        cr.model = "mock-model";
        cr.maxOutputTokensPerRequest = 256;
        here.grant(cr, ConsentScope::Persistent);
        StructuredResponse limited, answer;
        limited.failure = makeFailure(FailureKind::RateLimited, "http.429", "too many requests", 429, 1000);
        answer.ok = true;
        answer.text = "ok";
        answer.stopReason = StopReason::EndTurn;
        ScriptedModelProvider inner("mock", localCompatibleCapabilities(false), {rateLimited ? limited : answer, answer});
        ConsentGatedProvider gate(inner, here, cr, true);
        WaitingClock clock;
        clock.meanwhile = [&] {
            if (by == "this window") QVERIFY(!here.revoke(cr).notStored);
            if (by == "another window") QVERIFY(!ConsentStore(d.filePath("c.ini")).revoke(cr).notStored);
            if (by == "the command line")
                QVERIFY(ws::ConsentStoreFile(mg::pathFromUtf8(here.storePath().toStdString())).withdraw(ws::Withdrawal::all("cli")).stored.ok());
        };
        BudgetLimits limits;
        limits.maxRateLimitRetries = 1;
        if (!rateLimited) limits.requestsPerMinute = 1;
        BudgetedProvider provider(gate, limits, {}, {}, &clock);
        auto r = provider.send(req());
        if (!rateLimited) {
            QVERIFY2(r.ok, describeFailure(r.failure).c_str());
            r = provider.send(req());
        }
        QCOMPARE(clock.waits, 1);
        QCOMPARE(inner.calls(), by.isEmpty() ? 2 : 1);
        QCOMPARE(r.ok, by.isEmpty());
        if (!by.isEmpty()) QCOMPARE(int(r.failure.kind), int(FailureKind::ConsentRequired));
    }
    // MG-4365 US2: the withdrawals can't be read. No consent counts, nothing goes out, and the message says why.
    void unreadableWithdrawalsSendNothingAndSayWhy() {
        MockHttpServer srv;
        srv.body = kClaudeOk;
        QTemporaryDir d;
        ConsentStore store(d.filePath("c.ini"));
        const auto cr = requestFor(srv, "claude-test-model");
        store.grant(cr, ConsentScope::Session);
        const auto record = ws::ConsentWithdrawals::at(mg::pathFromUtf8(store.storePath().toStdString()));
        ws::ConsentWithdrawals::TestSwitches t;
        t.cannotList = true;
        record->setTestSwitches(t);
        ScriptedModelProvider inner("mock", localCompatibleCapabilities(false), std::vector<StructuredResponse>{});
        ConsentGatedProvider gate(inner, store, cr, true);
        const auto r = gate.send(req());
        QCOMPARE(QString::fromStdString(r.failure.code), QString("ws.consent.withdrawals_unreadable"));
        QVERIFY2(r.failure.message.find("no consent counts") != std::string::npos, r.failure.message.c_str());
        QCOMPARE(gate.requestsSent(), 0);
        record->setTestSwitches({});
        QVERIFY(store.grantFor(cr) == ConsentScope::Session);
    }

    // MG-2530: a plain grant does not cover imported material (0 requests, consent.rights_required); a grant that records
    // the person's rights confirmation (session or persistent) does; own material under a plain grant is unchanged.
    void importedMaterialNeedsRightsConfirmedGrant() {
        MockHttpServer srv;
        srv.body = kClaudeOk;
        QTemporaryDir d;
        ConsentStore store(d.filePath("c.ini"));
        ProviderFactory f;
        auto chainFor = [&](const ConsentRequest& cr) {
            ProviderChainOptions o;
            o.entry = ProviderEntryPoint::ComposerSession;
            o.claude = claudeFor(srv, [] { return true; });
            o.consentStore = &store;
            o.consentRequest = cr;
            return f.build(std::move(o));
        };
        const auto own = requestFor(srv, "claude-test-model");
        ConsentRequest imported = own;
        imported.importedOrigin = "smf-import";
        store.grant(own, ConsentScope::Persistent);  // a plain grant, given for the person's own songs
        {
            auto chain = chainFor(imported);
            QVERIFY(chain);
            auto r = chain.value()->send(req());
            QVERIFY(!r.ok);
            QVERIFY(r.failure.kind == FailureKind::ConsentRequired);
            QCOMPARE(QString::fromStdString(r.failure.code), QString("consent.rights_required"));
            QVERIFY(QString::fromStdString(r.failure.message).contains("nothing was sent"));
            QCOMPARE(srv.connections, 0);
        }
        {
            auto chain = chainFor(own);
            QVERIFY(chain);
            QVERIFY(chain.value()->send(req()).ok);  // own material: MG-486 unchanged
            QCOMPARE(srv.connections, 1);
        }
        // The person confirms rights while granting: the persistent grant records the statement and covers the import.
        ConsentRequest confirmed = imported;
        confirmed.rightsConfirmed = true;
        store.grant(confirmed, ConsentScope::Persistent);
        QVERIFY(store.grantFor(imported) == ConsentScope::Persistent);
        {
            auto chain = chainFor(imported);
            QVERIFY(chain);
            QVERIFY(chain.value()->send(req()).ok);
            QCOMPARE(srv.connections, 2);
        }
        // A plain re-grant replaces it whole; a session grant with the confirmation covers it in memory only.
        store.grant(own, ConsentScope::Persistent);
        QVERIFY(store.grantFor(imported) == ConsentScope::None);
        store.revoke(own);
        store.grant(confirmed, ConsentScope::Session);
        QVERIFY(store.grantFor(imported) == ConsentScope::Session);
        ConsentStore reopened(d.filePath("c.ini"));
        QVERIFY(reopened.grantFor(imported) == ConsentScope::None);
        QCOMPARE(srv.connections, 2);
    }

    // US2: a restart (new store on the same settings) drops session grants; nothing is sent until the user grants again.
    void resumeNeverReauthorizes() {
        MockHttpServer srv;
        srv.body = kClaudeOk;
        QTemporaryDir d;
        const QString file = d.filePath("c.ini");
        const auto cr = requestFor(srv, "claude-test-model");
        {
            ConsentStore before(file);
            before.grant(cr, ConsentScope::Session);
            QVERIFY(before.grantFor(cr) == ConsentScope::Session);
        }
        ConsentStore after(file);
        QVERIFY(after.grantFor(cr) == ConsentScope::None);
        ProviderFactory f;
        ProviderChainOptions o;
        o.entry = ProviderEntryPoint::ComposerSession;
        o.claude = claudeFor(srv, consentCheckFor(after, cr));
        o.consentStore = &after;
        o.consentRequest = cr;
        auto chain = f.build(std::move(o));
        QVERIFY(chain);
        QCOMPARE(int(chain.value()->send(req()).failure.kind), int(FailureKind::ConsentRequired));
        QCOMPARE(srv.connections, 0);
        // A revoked persistent grant stays absent after reopening.
        after.grant(cr, ConsentScope::Persistent);
        after.revoke(cr);
        ConsentStore reopened(file);
        QVERIFY(reopened.grantFor(cr) == ConsentScope::None);
        QCOMPARE(srv.connections, 0);
    }

    // US3: the policy is persisted with the provider settings; unknown values fail closed; the capability flags agree.
    void policyPersistsAndCapabilitiesAgree() {
        QTemporaryDir d;
        {
            QSettings s(d.filePath("p.ini"), QSettings::IniFormat);
            ProviderSettings ps;
            ps.provider = ProviderChoice::LocalCompatible;
            ps.localEndpoint = "http://127.0.0.1:1234/v1";
            ps.localModel = "local-model";
            QCOMPARE(int(ps.loopbackConsent), int(LoopbackConsent::Exempt));
            QVERIFY(!capabilitiesFor(ps).requiresConsent);
            ps.loopbackConsent = LoopbackConsent::Require;
            QVERIFY(capabilitiesFor(ps).requiresConsent);
            NetworkSettings net;
            net.mode = NetworkMode::LocalOnly;
            QCOMPARE(int(localConfigFrom(ps, net, {}).consentPolicy.loopback), int(LoopbackConsent::Require));
            saveProviderSettings(s, ps);
            s.sync();
            QCOMPARE(s.value("providers/consent/loopback").toString(), QString("require"));
        }
        {
            QSettings s(d.filePath("p.ini"), QSettings::IniFormat);
            QCOMPARE(int(loadProviderSettings(s).loopbackConsent), int(LoopbackConsent::Require));
            s.setValue("providers/consent/loopback", "exempt");
            QCOMPARE(int(loadProviderSettings(s).loopbackConsent), int(LoopbackConsent::Exempt));
            s.setValue("providers/consent/loopback", "maybe");  // damaged: fail closed
            QCOMPARE(int(loadProviderSettings(s).loopbackConsent), int(LoopbackConsent::Require));
            s.remove("providers/consent/loopback");  // absent: the MG-171 default
            QCOMPARE(int(loadProviderSettings(s).loopbackConsent), int(LoopbackConsent::Exempt));
        }
        // The adapter's own capabilities follow the policy too.
        LlmEndpointConfig c;
        c.baseUrl = "http://127.0.0.1:1234/v1";
        c.consentPolicy.loopback = LoopbackConsent::Require;
        QVERIFY(ProviderFactory().build([&] {
                    ProviderChainOptions o;
                    o.local = c;
                    o.local->consent = [] { return true; };
                    return o;
                }())
                    .value()
                    ->capabilities()
                    .requiresConsent);
    }
};

MG_QTEST_GUILESS_MAIN(test_consent_gate, ConsentGateTest)
#include "test_consent_gate.moc"
