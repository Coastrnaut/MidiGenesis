// MG-631: the two-order pairwise judge runs through the MG-482 provider factory chain built for the `pairwise_judge`
// entry point (validation, audit, persistent audit, privacy, budget, persistent budget, consent gate). The adapter is a
// deterministic mock judge installed with the factory's test seam: protocol evidence only, never a real model run, no
// network. Proves: two sends per pair, each durably reserved and audited; disagreement -> tie; no consent -> nothing sent.
#include "mg_test_main.h"
#include <QTemporaryDir>
#include <QtTest>
#include <algorithm>
#include <memory>
#include <vector>

#include "midigenesis/ai/provider.h"
#include "midigenesis/orchestration/pairwise_judge.h"
#include "midigenesis/qt/consent.h"
#include "midigenesis/qt/provider_factory.h"
#include "midigenesis/workspace/provider_audit.h"
#include "midigenesis/workspace/provider_budget.h"
#include "midigenesis/workspace/service.h"

using namespace mg;
using namespace mg::qt;

namespace {

orch::JudgePair samplePair() {
    orch::JudgePair p;
    p.id = "chain-p1";
    p.brief = "A calm study loop (synthetic test pair)";
    p.a = {"cand-1", "gate: pass\nlead: stepwise 0.52, interval entropy 0.71"};
    p.b = {"cand-2", "gate: pass\nlead: stepwise 0.66, interval entropy 0.64"};
    return p;
}

// Counts sends that reach the adapter (the mock judge).
class CountingAdapter final : public ai::ModelProvider {
public:
    explicit CountingAdapter(std::shared_ptr<int> calls) : inner_(orch::makeMockJudge(orch::MockJudgeKind::FirstPosition)), calls_(std::move(calls)) {}
    std::string name() const override { return inner_->name(); }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override { return ai::claudeCapabilities(); }
    ai::StructuredResponse send(const ai::StructuredRequest& req) override {
        ++*calls_;
        auto r = inner_->send(req);
        r.usage.reported = true;
        r.usage.inputTokens = 900;
        r.usage.outputTokens = 200;
        return r;
    }

private:
    std::unique_ptr<ai::ModelProvider> inner_;
    std::shared_ptr<int> calls_;
};

ConsentRequest consentRequest() {
    ConsentRequest req;
    req.providerName = "claude@api.anthropic.com";
    req.destination = "https://api.anthropic.com:443";
    req.model = "mock-model";
    return req;
}

}  // namespace

class PairwiseJudgeChainTest : public QObject {
    Q_OBJECT
private slots:
    void entryPointNameIsStable() {
        QCOMPARE(QString::fromStdString(entryPointName(ProviderEntryPoint::PairwiseJudge)), QString("pairwise_judge"));
    }

    void judgeRunsThroughTheFullChain() {
        QTemporaryDir dir;
        ConsentStore consent(dir.filePath("consent.ini"));
        const ConsentRequest req = consentRequest();
        consent.grant(req, ConsentScope::Session);
        auto store = std::make_shared<ws::MemoryWorkspaceStore>();
        auto song = ws::WorkspaceService::create(*store, "judge-chain");
        QVERIFY(song.ok());
        QVERIFY(ws::ProviderBudgetLedger(*store).openSession("judge-test", ws::BudgetLimitValues{}).ok());

        auto calls = std::make_shared<int>(0);
        std::vector<ChainRecord> records;
        ProviderFactory f;
        f.setAdapterBuilder([calls](const AdapterSpec&) -> std::unique_ptr<ai::ModelProvider> { return std::make_unique<CountingAdapter>(calls); });
        f.setObserver([&records](const ChainRecord& r) { records.push_back(r); });
        ProviderChainOptions o;
        o.entry = ProviderEntryPoint::PairwiseJudge;
        o.claude = ClaudeConfig{};
        o.consentStore = &consent;
        o.consentRequest = req;
        o.persistentBudget = ProviderChainOptions::PersistentBudget{std::make_shared<ws::DirectBudgetPort>(*store), "judge-test", "judge", "prof_claude"};
        o.persistentAudit = ProviderChainOptions::PersistentAudit{std::make_shared<ws::DirectAuditPort>(*store), "judge-test", "judge", "prof_claude"};
        auto chain = f.build(std::move(o));
        QVERIFY2(chain.ok(), chain.ok() ? "" : chain.error().message.c_str());
        const auto& layers = chain.value()->layers();
        for (const auto& l : {"validation", "audit", "persistent_audit", "privacy", "budget", "persistent_budget", "consent_gate", "adapter"})
            QVERIFY2(std::find(layers.begin(), layers.end(), std::string(l)) != layers.end(), l);
        QCOMPARE(records.size(), std::size_t(1));
        QCOMPARE(QString::fromStdString(entryPointName(records[0].entry)), QString("pairwise_judge"));
        QVERIFY(records[0].consentRequired && records[0].consentSource == "gate" && records[0].mockAdapter);

        orch::PairwiseJudge judge(song.value());
        auto d = judge.run(*chain.value(), samplePair(), orch::JudgePolicy{});
        QVERIFY2(d.ok(), d.ok() ? "" : d.error().message.c_str());
        QCOMPARE(*calls, 2);  // both orders, nothing else
        QVERIFY(d.value().outcome == orch::PairOutcome::Tie && d.value().flipped);  // position bias -> tie
        QVERIFY(d.value().who.mock);
        QVERIFY(d.value().usageReported && d.value().inputTokens == 1800 && d.value().outputTokens == 400);
        auto attempts = ws::ProviderBudgetLedger(*store).attempts("judge-test");
        QVERIFY(attempts.ok());
        QCOMPARE(attempts.value().size(), std::size_t(2));  // each request durably reserved
        auto rows = ws::ProviderAuditLog(*store).entries(10);
        QVERIFY(rows.ok());
        QCOMPARE(rows.value().size(), std::size_t(2));  // each exchange audited (hashes only)
        QCOMPARE(chain.value()->audit().records.size(), std::size_t(2));
    }

    void withoutConsentNothingIsSent() {
        QTemporaryDir dir;
        ConsentStore consent(dir.filePath("consent.ini"));  // nothing granted
        auto store = std::make_shared<ws::MemoryWorkspaceStore>();
        auto song = ws::WorkspaceService::create(*store, "judge-no-consent");
        QVERIFY(song.ok());
        auto calls = std::make_shared<int>(0);
        ProviderFactory f;
        f.setAdapterBuilder([calls](const AdapterSpec&) -> std::unique_ptr<ai::ModelProvider> { return std::make_unique<CountingAdapter>(calls); });
        ProviderChainOptions o;
        o.entry = ProviderEntryPoint::PairwiseJudge;
        o.claude = ClaudeConfig{};
        o.consentStore = &consent;
        o.consentRequest = consentRequest();
        auto chain = f.build(std::move(o));
        QVERIFY(chain.ok());
        orch::PairwiseJudge judge(song.value());
        auto d = judge.run(*chain.value(), samplePair(), orch::JudgePolicy{});
        QVERIFY(d.ok());
        QCOMPARE(*calls, 0);
        QVERIFY(d.value().outcome == orch::PairOutcome::ProviderFailed);
        QCOMPARE(QString::fromStdString(d.value().failureKind), QString("consent_required"));
    }
};

MG_QTEST_GUILESS_MAIN(test_pairwise_judge_chain, PairwiseJudgeChainTest)
#include "test_pairwise_judge_chain.moc"
