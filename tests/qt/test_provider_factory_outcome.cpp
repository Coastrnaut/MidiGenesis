// MG-590 provider factory outcome observer: every send of a built chain reports its start and outcome (kind, model,
// typed failure) so the studio's connection status follows real exchanges, without a new chain layer and without
// changing what is sent. Mock adapters through the factory's test seam only; never a real provider.
#include "mg_test_main.h"
#include <QtTest>
#include <memory>
#include <tuple>
#include <vector>

#include "midigenesis/ai/provider.h"
#include "midigenesis/ai/resilience.h"
#include "midigenesis/qt/provider_factory.h"
#include "midigenesis/workspace/provider_budget.h"
#include "midigenesis/workspace/store.h"

using namespace mg;
using namespace mg::ai;
using namespace mg::qt;

namespace {
StructuredResponse okResponse() {
    StructuredResponse r;
    r.ok = true;
    r.text = "ok";
    r.stopReason = StopReason::EndTurn;
    r.model = "mock-model";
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
LlmEndpointConfig loopbackConfig() {
    LlmEndpointConfig c;
    c.baseUrl = "http://127.0.0.1:9/v1";
    c.model = "mock-model";
    c.maxTokens = 64;
    return c;
}
void installMock(ProviderFactory& f, std::vector<StructuredResponse> script) {
    f.setAdapterBuilder([script](const AdapterSpec&) -> std::unique_ptr<ModelProvider> {
        return std::make_unique<ScriptedModelProvider>("mock-adapter", localCompatibleCapabilities(false), script);
    });
}
}  // namespace

class ProviderFactoryOutcomeTest : public QObject {
    Q_OBJECT
private slots:
    void startAndOutcomeAreReported() {
        ProviderFactory f;
        installMock(f, {okResponse(), failResponse(FailureKind::RateLimited, 429)});
        std::vector<ChainOutcome> seen;
        f.setOutcomeObserver([&seen](const ChainOutcome& o) { seen.push_back(o); });
        ProviderChainOptions o;
        o.entry = ProviderEntryPoint::StudioComposeLocal;
        o.local = loopbackConfig();
        auto chain = f.build(std::move(o));
        QVERIFY(chain.ok());
        const std::vector<std::string> layers{"audit", "validation", "private_gate", "privacy", "budget", "private_check", "adapter"};
        QCOMPARE(chain.value()->layers(), layers);  // no new layer
        QVERIFY(chain.value()->send(simpleRequest()).ok);
        QCOMPARE(seen.size(), std::size_t(2));
        QVERIFY(!seen[0].finished);
        QCOMPARE(seen[0].kind, ProviderKind::LocalCompatible);
        QCOMPARE(seen[0].entry, ProviderEntryPoint::StudioComposeLocal);
        QCOMPARE(QString::fromStdString(seen[0].model), QString("mock-model"));
        QVERIFY(seen[0].mockAdapter);
        QVERIFY(seen[1].finished && seen[1].ok);
        QCOMPARE(QString::fromStdString(seen[1].model), QString("mock-model"));
        const auto r = chain.value()->send(simpleRequest());
        QVERIFY(!r.ok);
        QCOMPARE(seen.size(), std::size_t(4));
        QVERIFY(seen[3].finished && !seen[3].ok);
        QCOMPARE(seen[3].failure.kind, FailureKind::RateLimited);
        QCOMPARE(seen[3].failure.httpStatus, 429);
    }

    // MG-1134 FR-030: an answer whose cost could not be recorded is returned, and the chain and its report name the attempt.
    void unrecordedCostIsReported() {
        class NoSettle : public mg::ws::ProviderBudgetPort {
        public:
            explicit NoSettle(mg::ws::WorkspaceStore& s) : inner_(s) {}
            Result<mg::ws::ProviderAttemptRecord> reserve(const mg::ws::ReservationRequest& r) override { return inner_.reserve(r); }
            Result<mg::ws::ProviderAttemptRecord> markDispatched(const mg::ws::ProviderAttemptId& id) override { return inner_.markDispatched(id); }
            Result<mg::ws::ProviderAttemptRecord> settle(const mg::ws::ProviderAttemptId&, const mg::ws::Settlement&) override {
                return Result<mg::ws::ProviderAttemptRecord>::fail("ws.store.io", "planted settlement failure");
            }

        private:
            mg::ws::DirectBudgetPort inner_;
        };
        auto store = std::make_shared<mg::ws::MemoryWorkspaceStore>();
        mg::ws::ProviderBudgetLedger ledger(*store);
        QVERIFY(ledger.openSession("outcome-test", {}).ok());
        ProviderFactory f;
        installMock(f, {okResponse(), okResponse()});
        std::vector<ChainOutcome> seen;
        f.setOutcomeObserver([&seen](const ChainOutcome& o) { seen.push_back(o); });
        ProviderChainOptions o;
        o.local = loopbackConfig();
        o.persistentBudget = ProviderChainOptions::PersistentBudget{std::make_shared<NoSettle>(*store), "outcome-test", "melody", "prof_local"};
        auto chain = f.build(std::move(o));
        QVERIFY(chain.ok());
        QVERIFY(!chain.value()->unsettledAttempt());
        const auto first = chain.value()->send(simpleRequest());
        QVERIFY(first.ok);
        QCOMPARE(first.text, std::string("ok"));
        QCOMPARE(seen.size(), std::size_t(2));
        QVERIFY(seen[1].ok && seen[1].unsettled && chain.value()->unsettledAttempt());
        QCOMPARE(seen[1].unsettled->code, std::string("ws.store.io"));
        QCOMPARE(seen[1].unsettled->id.str(), chain.value()->unsettledAttempt()->id.str());
        const auto second = chain.value()->send(simpleRequest());
        QVERIFY(!second.ok);
        QCOMPARE(second.failure.code, std::string("budget.persistent_unsettled"));
        QCOMPARE(ledger.attempts("outcome-test")->size(), std::size_t(1));  // the second send reserved and sent nothing
        QCOMPARE(chain.value()->settlePending().error().code, std::string("budget.persistent_unsettled"));
    }

    // MG-2354 FR-006: a failure after which the request may have been charged reaches the caller and the window's status with
    // the sentence that it is held; it is sent once. A rate limit was refused before any work, so it doesn't get the sentence.
    void aHeldFailureSaysSoThroughTheChain() {
        for (const auto& [kind, status, held] : {std::tuple{FailureKind::ServerError, 500, true}, std::tuple{FailureKind::Overloaded, 529, true},
                                                 std::tuple{FailureKind::Timeout, 504, true}, std::tuple{FailureKind::RateLimited, 429, false}}) {
            ProviderFactory f;
            installMock(f, {failResponse(kind, status), okResponse()});
            std::vector<ChainOutcome> seen;
            f.setOutcomeObserver([&seen](const ChainOutcome& o) { seen.push_back(o); });
            ProviderChainOptions o;
            o.entry = ProviderEntryPoint::StudioComposeLocal;
            o.local = loopbackConfig();
            auto chain = f.build(std::move(o));
            QVERIFY(chain.ok());
            const auto r = chain.value()->send(simpleRequest());
            const QByteArray what = QByteArray::number(status) + ": " + r.failure.message.c_str();
            QVERIFY2(!r.ok, what);  // the ok answer that waits in the script isn't fetched by a second send
            QVERIFY2(r.failure.held == held, what);
            const QString sentence = QString::fromUtf8(kHeldSuffix), said = QString::fromStdString(r.failure.message);
            QVERIFY2(said.startsWith("scripted failure") && said.count(sentence) == (held ? 1 : 0), what);
            QCOMPARE(seen.size(), std::size_t(2));
            QVERIFY2(seen[1].finished && !seen[1].ok, what);
            QCOMPARE(seen[1].failure.message, r.failure.message);
        }
    }

    void completeIsReportedToo() {
        ProviderFactory f;
        installMock(f, {okResponse()});
        int calls = 0;
        f.setOutcomeObserver([&calls](const ChainOutcome&) { ++calls; });
        ProviderChainOptions o;
        o.local = loopbackConfig();
        auto chain = f.build(std::move(o));
        QVERIFY(chain.ok());
        chain.value()->stateContent(mg::ai::SongContent::noSong());
        QVERIFY(chain.value()->complete("s", "u").ok);
        QCOMPARE(calls, 2);
    }

    void noObserverNoCallAndLaterObserverOnlyForNewChains() {
        ProviderFactory f;
        installMock(f, {okResponse(), okResponse()});
        ProviderChainOptions o;
        o.local = loopbackConfig();
        auto before = f.build(o);
        QVERIFY(before.ok());
        int calls = 0;
        f.setOutcomeObserver([&calls](const ChainOutcome&) { ++calls; });
        QVERIFY(before.value()->send(simpleRequest()).ok);
        QCOMPARE(calls, 0);  // chains keep the observer they were built with
        auto after = f.build(o);
        QVERIFY(after.ok());
        QVERIFY(after.value()->send(simpleRequest()).ok);
        QCOMPARE(calls, 2);
    }
};

MG_QTEST_GUILESS_MAIN(test_provider_factory_outcome, ProviderFactoryOutcomeTest)
#include "test_provider_factory_outcome.moc"
